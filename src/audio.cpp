#include "audio.h"
#include "config.h"
#include "settings.h"

#include <Arduino.h>
#include <driver/i2s.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <math.h>

namespace {

constexpr int kSampleRate = 16000;
constexpr float kPi = 3.14159265358979323846f;
constexpr float kMaxAmplitude = 18000.0f;

bool s_i2s_ok = false;
TaskHandle_t s_audio_task = nullptr;

void writeFrames(const int16_t *frames, size_t frame_count) {
  const uint8_t *ptr = reinterpret_cast<const uint8_t *>(frames);
  size_t remaining = frame_count * 2 * sizeof(int16_t);  // stereo L/R
  while (remaining > 0) {
    size_t written = 0;
    const esp_err_t err =
        i2s_write(I2S_NUM_0, ptr, remaining, &written, pdMS_TO_TICKS(200));
    if (err != ESP_OK || written == 0) break;
    ptr += written;
    remaining -= written;
  }
}

void playSilence(uint32_t ms) {
  int16_t buf[256] = {0};  // 128 stereo frames
  const size_t total_frames = (kSampleRate * ms) / 1000;
  size_t done = 0;
  while (done < total_frames) {
    const size_t chunk = (total_frames - done) < 128 ? (total_frames - done) : 128;
    writeFrames(buf, chunk);
    done += chunk;
  }
}

void playTone(float freq, uint32_t ms, float amplitude) {
  int16_t buf[256];  // 128 stereo frames
  const size_t total_frames = (kSampleRate * ms) / 1000;
  const float duration = ms / 1000.0f;
  const float attack = 0.006f;
  const float release = 0.018f;
  float phase = 0.0f;
  size_t done = 0;
  while (done < total_frames) {
    const size_t chunk = (total_frames - done) < 128 ? (total_frames - done) : 128;
    for (size_t i = 0; i < chunk; i++) {
      const float t = static_cast<float>(done + i) / kSampleRate;
      float env = 1.0f;
      if (t < attack) env = t / attack;
      if (duration - t < release) env = (duration - t) / release;
      if (env < 0.0f) env = 0.0f;
      const float sample = sinf(phase) * amplitude * env;
      const int16_t value =
          static_cast<int16_t>(sample + (sample >= 0.0f ? 0.5f : -0.5f));
      buf[i * 2] = value;
      buf[i * 2 + 1] = value;
      phase += 2.0f * kPi * freq / kSampleRate;
      if (phase > 2.0f * kPi) phase -= 2.0f * kPi;
    }
    writeFrames(buf, chunk);
    done += chunk;
  }
}

void audioTask(void *param) {
  (void) param;
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    if (!s_i2s_ok) continue;
    const ShelfSettings cfg = settingsGet();
    int volume = cfg.volume;
    if (volume <= 0) continue;
    if (volume > SHELF_VOLUME_MAX) volume = SHELF_VOLUME_MAX;
    const float amplitude = kMaxAmplitude * static_cast<float>(volume) / SHELF_VOLUME_MAX;
    playTone(880.0f, 90, amplitude);
    playSilence(15);
    playTone(1318.5f, 130, amplitude);
    playSilence(20);
  }
}

}  // namespace

void audioBegin() {
  i2s_config_t cfg = {};
  cfg.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX);
  cfg.sample_rate = kSampleRate;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format =
      static_cast<i2s_comm_format_t>(I2S_COMM_FORMAT_I2S | I2S_COMM_FORMAT_I2S_MSB);
  cfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  cfg.dma_buf_count = 4;
  cfg.dma_buf_len = 256;
  cfg.use_apll = false;
  cfg.tx_desc_auto_clear = true;
  cfg.fixed_mclk = 0;

  esp_err_t err = i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr);
  if (err != ESP_OK) {
    Serial.printf("[audio] i2s_driver_install failed: %d\n", (int) err);
    return;
  }

  i2s_pin_config_t pins = {};
  pins.mck_io_num = I2S_PIN_NO_CHANGE;
  pins.bck_io_num = PIN_SPEAKER_BCLK;
  pins.ws_io_num = PIN_SPEAKER_LRCLK;
  pins.data_out_num = PIN_SPEAKER_DOUT;
  pins.data_in_num = I2S_PIN_NO_CHANGE;
  err = i2s_set_pin(I2S_NUM_0, &pins);
  if (err != ESP_OK) {
    Serial.printf("[audio] i2s_set_pin failed: %d\n", (int) err);
    i2s_driver_uninstall(I2S_NUM_0);
    return;
  }
  i2s_zero_dma_buffer(I2S_NUM_0);
  s_i2s_ok = true;

  const BaseType_t created =
      xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 1, &s_audio_task, 0);
  if (created != pdPASS) {
    Serial.println("[audio] could not create audio task");
    s_audio_task = nullptr;
    s_i2s_ok = false;
    return;
  }
  Serial.printf("[audio] I2S speaker ready (LRCLK=%d BCLK=%d DOUT=%d)\n",
                PIN_SPEAKER_LRCLK, PIN_SPEAKER_BCLK, PIN_SPEAKER_DOUT);
}

void audioPlaySuccess() {
  if (!s_i2s_ok || s_audio_task == nullptr) return;
  xTaskNotifyGive(s_audio_task);
}
