#include "rfid.h"
#include "api.h"
#include "config.h"

#include <Arduino.h>
#include <SPI.h>

#include <cstdio>
#include <cstring>
#include <string>

namespace {

// Minimal MFRC522 / RC522 SPI driver (ISO 14443A UID read only).
// Kept in-tree so the build does not depend on an external RFID library and
// avoids the library's Serial/HardwareSerial conflict with USB-CDC builds.
constexpr uint8_t REG_COMMAND = 0x01;
constexpr uint8_t REG_COM_IEN = 0x02;
constexpr uint8_t REG_COM_IRQ = 0x04;
constexpr uint8_t REG_ERROR = 0x06;
constexpr uint8_t REG_STATUS2 = 0x08;
constexpr uint8_t REG_FIFO_DATA = 0x09;
constexpr uint8_t REG_FIFO_LEVEL = 0x0A;
constexpr uint8_t REG_CONTROL = 0x0C;
constexpr uint8_t REG_BIT_FRAMING = 0x0D;
constexpr uint8_t REG_MODE = 0x11;
constexpr uint8_t REG_TX_CONTROL = 0x14;
constexpr uint8_t REG_TX_ASK = 0x15;
constexpr uint8_t REG_T_MODE = 0x2A;
constexpr uint8_t REG_T_PRESCALER = 0x2B;
constexpr uint8_t REG_T_RELOAD_L = 0x2D;
constexpr uint8_t REG_T_RELOAD_H = 0x2C;
constexpr uint8_t REG_VERSION = 0x37;

constexpr uint8_t CMD_IDLE = 0x00;
constexpr uint8_t CMD_TRANSCEIVE = 0x0C;
constexpr uint8_t CMD_RESET_PHASE = 0x0F;

constexpr uint8_t PICC_REQA = 0x26;
constexpr uint8_t PICC_ANTICOLL_CL1 = 0x93;
constexpr uint8_t PICC_ANTICOLL_CL2 = 0x95;
constexpr uint8_t PICC_ANTICOLL_CL3 = 0x97;
constexpr uint8_t PICC_HALT = 0x50;

SPIClass s_spi(FSPI);
SPISettings s_spi_settings(1000000, MSBFIRST, SPI_MODE0);

bool s_initialized = false;
uint32_t s_last_init_try = 0;
uint32_t s_last_poll = 0;
uint32_t s_last_seen = 0;
bool s_have_last_uid = false;
std::string s_last_uid;

void csLow() { digitalWrite(PIN_RFID_CS, LOW); }
void csHigh() { digitalWrite(PIN_RFID_CS, HIGH); }

void writeReg(uint8_t reg, uint8_t value) {
  s_spi.beginTransaction(s_spi_settings);
  csLow();
  s_spi.transfer(static_cast<uint8_t>((reg << 1) & 0x7E));
  s_spi.transfer(value);
  csHigh();
  s_spi.endTransaction();
}

uint8_t readReg(uint8_t reg) {
  s_spi.beginTransaction(s_spi_settings);
  csLow();
  s_spi.transfer(static_cast<uint8_t>(((reg << 1) & 0x7E) | 0x80));
  const uint8_t value = s_spi.transfer(0);
  csHigh();
  s_spi.endTransaction();
  return value;
}

void setBitMask(uint8_t reg, uint8_t mask) { writeReg(reg, readReg(reg) | mask); }
void clearBitMask(uint8_t reg, uint8_t mask) { writeReg(reg, readReg(reg) & ~mask); }

uint8_t versionReg() { return readReg(REG_VERSION); }

bool initReader() {
  pinMode(PIN_RFID_CS, OUTPUT);
  csHigh();
  pinMode(PIN_RFID_RST, OUTPUT);
  digitalWrite(PIN_RFID_RST, LOW);
  delay(5);
  digitalWrite(PIN_RFID_RST, HIGH);
  delay(10);

  writeReg(REG_COMMAND, CMD_RESET_PHASE);
  delay(5);
  writeReg(REG_T_MODE, 0x8D);
  writeReg(REG_T_PRESCALER, 0x3E);
  writeReg(REG_T_RELOAD_L, 30);
  writeReg(REG_T_RELOAD_H, 0);
  writeReg(REG_TX_ASK, 0x40);
  writeReg(REG_MODE, 0x3D);
  delay(5);
  writeReg(REG_COMMAND, CMD_IDLE);

  // Antenna on.
  const uint8_t tx = readReg(REG_TX_CONTROL);
  if ((tx & 0x03) != 0x03) writeReg(REG_TX_CONTROL, tx | 0x03);
  delay(5);

  const uint8_t version = versionReg();
  const bool ok = version != 0x00 && version != 0xFF;
  Serial.printf("[rfid] MFRC522 version 0x%02X (%s)\n", version, ok ? "OK" : "not found");
  return ok;
}

// ISO 14443A CRC_A (preset 0x6363, no final XOR).
uint16_t crcA(const uint8_t *data, size_t len) {
  uint16_t crc = 0x6363;
  for (size_t i = 0; i < len; i++) {
    uint8_t ch = data[i] ^ static_cast<uint8_t>(crc & 0xFF);
    ch ^= static_cast<uint8_t>(ch << 4);
    crc = static_cast<uint16_t>((crc >> 8) ^ (static_cast<uint16_t>(ch) << 8) ^
                                (static_cast<uint16_t>(ch) << 3) ^
                                (static_cast<uint16_t>(ch) >> 4));
  }
  return crc;
}

// Send one frame and receive the answer. tx_last_bits = 7 for REQA, else 0.
bool transceive(const uint8_t *send, uint8_t send_len, uint8_t *back, uint8_t &back_len,
                uint8_t tx_last_bits = 0) {
  back_len = 0;
  writeReg(REG_COMMAND, CMD_IDLE);
  writeReg(REG_COM_IEN, 0x80);
  writeReg(REG_COM_IRQ, 0x7F);
  writeReg(REG_FIFO_LEVEL, 0x80);  // flush FIFO
  writeReg(REG_BIT_FRAMING, tx_last_bits & 0x07);
  for (uint8_t i = 0; i < send_len; i++) writeReg(REG_FIFO_DATA, send[i]);
  writeReg(REG_COMMAND, CMD_TRANSCEIVE);
  setBitMask(REG_BIT_FRAMING, 0x80);  // start send

  uint8_t irq = 0;
  for (uint16_t guard = 0; guard < 1200; guard++) {
    irq = readReg(REG_COM_IRQ);
    if (irq & 0x30) break;  // IdleIRq or RxIRq
    if (irq & 0x01) break;  // TimerIRq
    delayMicroseconds(50);
  }
  clearBitMask(REG_BIT_FRAMING, 0x80);
  if (!(irq & 0x30)) {
    writeReg(REG_COMMAND, CMD_IDLE);
    return false;
  }
  if (readReg(REG_ERROR) & 0x13) {  // BufferOvfl | ParityErr | ProtocolErr
    writeReg(REG_COMMAND, CMD_IDLE);
    return false;
  }

  const uint8_t fifo = readReg(REG_FIFO_LEVEL);
  if (fifo == 0 || fifo > 32) return false;
  for (uint8_t i = 0; i < fifo; i++) back[i] = readReg(REG_FIFO_DATA);
  back_len = fifo;
  return true;
}

bool selectCascade(uint8_t sel, const uint8_t *cl, uint8_t &sak) {
  uint8_t frame[9];
  frame[0] = sel;
  frame[1] = 0x70;
  memcpy(frame + 2, cl, 4);
  frame[6] = static_cast<uint8_t>(cl[0] ^ cl[1] ^ cl[2] ^ cl[3]);
  const uint16_t crc = crcA(frame, 7);
  frame[7] = static_cast<uint8_t>(crc & 0xFF);
  frame[8] = static_cast<uint8_t>(crc >> 8);
  uint8_t back[8];
  uint8_t len = 0;
  if (!transceive(frame, 9, back, len)) return false;
  if (len < 1) return false;
  sak = back[0];
  return true;
}

bool anticollision(uint8_t sel, uint8_t *cl) {
  uint8_t cmd[2] = {sel, 0x20};
  uint8_t back[8];
  uint8_t len = 0;
  if (!transceive(cmd, 2, back, len)) return false;
  if (len < 5) return false;
  if (static_cast<uint8_t>(back[0] ^ back[1] ^ back[2] ^ back[3]) != back[4]) return false;
  memcpy(cl, back, 4);
  return true;
}

void haltCard() {
  uint8_t frame[4] = {PICC_HALT, 0x00};
  const uint16_t crc = crcA(frame, 2);
  frame[2] = static_cast<uint8_t>(crc & 0xFF);
  frame[3] = static_cast<uint8_t>(crc >> 8);
  uint8_t back[4];
  uint8_t len = 0;
  transceive(frame, 4, back, len);
  clearBitMask(REG_STATUS2, 0x08);  // stop crypto
  writeReg(REG_COMMAND, CMD_IDLE);
}

bool readUid(uint8_t *uid, uint8_t &uid_len) {
  const uint8_t req = PICC_REQA;
  uint8_t atqa[4];
  uint8_t atqa_len = 0;
  if (!transceive(&req, 1, atqa, atqa_len, 7)) return false;
  if (atqa_len < 2) return false;

  static const uint8_t SEL[3] = {PICC_ANTICOLL_CL1, PICC_ANTICOLL_CL2,
                                 PICC_ANTICOLL_CL3};
  uid_len = 0;
  for (int level = 0; level < 3; level++) {
    uint8_t cl[4];
    if (!anticollision(SEL[level], cl)) return false;
    uint8_t sak = 0;
    if (!selectCascade(SEL[level], cl, sak)) return false;
    if (sak & 0x04) {
      // Cascade bit set: CL contains CT + 3 UID bytes, next level follows.
      if (cl[0] != 0x88 || uid_len + 3 > 10) return false;
      memcpy(uid + uid_len, cl + 1, 3);
      uid_len = static_cast<uint8_t>(uid_len + 3);
      continue;
    }
    if (uid_len + 4 > 10) return false;
    memcpy(uid + uid_len, cl, 4);
    uid_len = static_cast<uint8_t>(uid_len + 4);
    haltCard();
    return true;
  }
  return false;
}

std::string uidToString(const uint8_t *uid, uint8_t len) {
  char buf[24];
  size_t pos = 0;
  for (uint8_t i = 0; i < len && i < 10 && pos + 2 < sizeof(buf); i++) {
    snprintf(buf + pos, sizeof(buf) - pos, "%02X", uid[i]);
    pos += 2;
  }
  return std::string(buf, pos);
}

}  // namespace

void rfidBegin() {
  pinMode(PIN_RFID_CS, OUTPUT);
  csHigh();
  pinMode(PIN_RFID_RST, OUTPUT);
  digitalWrite(PIN_RFID_RST, HIGH);
  s_spi.begin(PIN_RFID_SCK, PIN_RFID_MISO, PIN_RFID_MOSI, PIN_RFID_CS);
  s_last_init_try = millis();
  s_initialized = initReader();
}

void rfidLoop() {
  const uint32_t now = millis();
  if (!s_initialized) {
    if (now - s_last_init_try >= 3000) {
      s_last_init_try = now;
      s_initialized = initReader();
    }
    return;
  }
  if (now - s_last_poll < RFID_POLL_INTERVAL_MS) return;
  s_last_poll = now;

  uint8_t uid_bytes[10];
  uint8_t uid_len = 0;
  if (!readUid(uid_bytes, uid_len)) {
    // Allow the same tag to be scanned again after it was removed.
    if (s_have_last_uid && now - s_last_seen > 1200) {
      s_have_last_uid = false;
      s_last_uid.clear();
    }
    return;
  }

  const std::string uid = uidToString(uid_bytes, uid_len);
  s_last_seen = now;
  if (uid.empty()) return;
  if (!s_have_last_uid || uid != s_last_uid) {
    s_have_last_uid = true;
    s_last_uid = uid;
    Serial.printf("[rfid] tag %s\n", uid.c_str());
    shelfApiScanTag(uid);
  }
}
