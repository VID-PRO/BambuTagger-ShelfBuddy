<p align="center">
  <img src="Logo/klein.png" alt="BambuTagger" width="220">
</p>

<h1 align="center">BambuTagger-ShelfBuddy</h1>

<p align="center">
  <strong>WT32-SC01 Plus Hochformat-Display für die Regalbelegung von Bambuddy-Lagerorten</strong><br>
  Ein Display pro Regal mit konfigurierbarem Startregal · nach links/rechts wischen für andere Regale · Farbfelder der Spulen pro Lagerort · RC522 RFID-Tag-Markierung &amp; automatische Zuweisung zum ersten freien Platz · WLED-Lagerort-Feedback über Bambuddy · WLAN-, Bambuddy- &amp; Display-Einstellungen auf dem Touchscreen · GitHub-OTA · WLAN-Einrichtungs-AP
</p>

<p align="center">
  <a href="https://www.bambutagger.de"><img alt="BambuTagger" src="https://img.shields.io/badge/BambuTagger-Project-00C64D?style=flat-square"></a>
  <img alt="Platform" src="https://img.shields.io/badge/Platform-ESP32--S3-2D2D2D?style=flat-square">
  <img alt="Framework" src="https://img.shields.io/badge/Framework-Arduino-00979D?style=flat-square">
  <img alt="Display" src="https://img.shields.io/badge/Display-LVGL%209.5-61DAFB?style=flat-square">
  <a href="https://github.com/VID-PRO/BambuTagger-ShelfBuddy/releases"><img alt="Release" src="https://img.shields.io/github/v/release/VID-PRO/BambuTagger-ShelfBuddy?style=flat-square"></a>
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/License-AGPL--3.0-blue?style=flat-square"></a>
  <a href="https://ko-fi.com/bambutagger"><img alt="Ko-fi" src="https://img.shields.io/badge/Ko--fi-Support-FF5E5B?style=flat-square&logo=ko-fi&logoColor=white"></a>
</p>

[English](README.md) | **Deutsch**

<p align="center">
  <a href="docs/screenshots/mockup.png"><img src="docs/screenshots/mockup.png" alt="BambuTagger-ShelfBuddy Mockup: 3D-gedrucktes Hochformat-Gehäuse mit Regalansicht" width="760"></a><br>
  <sub><b>Mockup</b> — 3D-gedrucktes ShelfBuddy-Gehäuse mit Regal-Display.</sub>
</p>


> [!NOTE]
> Unabhängiges Community-Projekt — nicht mit Bambu Lab oder Bambuddy verbunden und werden von diesen nicht unterstützt. Nur in einem vertrauenswürdigen LAN betreiben.

---

## Funktionen

| Kategorie | Details |
| --- | --- |
| **Regal-Display** | **Ein Display pro Regal**: Der Regalname (übergeordneter Bambuddy-Lagerort, z. B. `Billy-01`) wird als Startregal konfiguriert. Jeder untergeordnete Lagerort wird zu einer Kachel mit dem bzw. den Farbfeldern der zugewiesenen Spule(n). Leere Lagerorte zeigen einen hohlen Platzhalterkreis. Ist das konfigurierte Regal voll, wird automatisch das nächste Regal mit freien Plätzen gewählt. |
| **Navigation** | Nach **links/rechts** wischen, um zwischen allen Regalen zu wechseln (mit Umlauf); Seitenanzeige `1 / N` in der Kopfzeile. Das konfigurierte Regal wird zuerst ausgewählt. |
| **Kopfzeile** | Eingebettetes BambuTagger-Logo, Regalname, Seitenanzeige, Belegt/Gesamt-Zähler sowie kleine Statussymbole für **WLAN** und **Bambuddy** (grün = verbunden, bernstein = Verbindung wird wiederhergestellt/veraltet, rot = getrennt). |
| **Einstellungen** | Auf der Regalansicht nach **unten** wischen, um die Einstellungen zu öffnen. WLAN-SSID/Passwort, Bambuddy-URL und API-Schlüssel über die Bildschirmtastatur konfigurieren, das Startregal aus der Bambuddy-Regalliste wählen und das Hervorhebung-Timeout einstellen (1–3600 s, Standard 10 s). Die Werte werden im NVS gespeichert und nach dem automatischen Neustart angewendet. Nach oben wischen oder **Zurück** schließt die Einstellungen. |
| **Screensaver** | Nach Inaktivität dimmt das Backlight auf 20 % (Standard 5 min) und schaltet danach ganz ab (Standard 10 min). Beide Zeiten sind in der Web-Oberfläche unter **Einstellungen → Anzeige** sowie direkt auf dem Touchscreen unter **Einstellungen** (Felder `Dim (min, 0=off)` / `Sleep (min, 0=off)`) konfigurierbar (Minuten, `0` = nie); ein Tipp auf das Display weckt es und wird geschluckt. RFID-Scans und laufende OTA-Updates halten das Display wach. |
| **RFID-Scan** | RC522-Leser am 8-poligen E/A-Anschluss (SPI). Ein Spulen-Tag scannen: ShelfBuddy sucht die Spule in Bambuddy (`GET /api/v1/inventory/spools/by-tag?tag_uid=…`). Hat die Spule einen Lagerort, wechselt das Display zu deren Regalseite und hebt die Lagerort-Kachel für die konfigurierte Zeit (Standard 10 s) mit einem Akzentrahmen hervor. Hat die Spule noch keinen Lagerort, weist ShelfBuddy sie automatisch dem ersten freien Lagerort des konfigurierten Regals zu (`PATCH /api/v1/inventory/spools/{id}` mit `{"location_id": N}`); ist dieses Regal voll, wird das nächste Regal mit freien Plätzen verwendet und angezeigt. Die zugewiesene Kachel wird hervorgehoben. Hat kein Regal einen freien Platz (oder schlägt die Zuweisung fehl), können freie Kacheln weiterhin manuell angetippt werden. |
| **WLED-Feedback** | Beim Tag-Scan nutzt ShelfBuddy die WLED-Konfiguration des Lagerorts in Bambuddy über `POST /api/v1/inventory/wled-search/highlight`: Eine Spule mit Lagerort beleuchtet diesen Lagerort; eine Spule ohne Lagerort beleuchtet **alle leeren Lagerorte** des entsprechenden Regals (des konfigurierten Regals bzw. des nächsten Regals mit freien Plätzen, falls es voll ist). Die Hervorhebung wird nach dem konfigurierten Hervorhebung-Timeout gelöscht. Erfordert in Bambuddy konfigurierte WLED-Bereiche an den Lagerorten und aktivierte WLED-Spulensuche. |
| **Ton** | Ein kurzer zweitöniger Bestätigungston wird über den integrierten I2S-Lautsprecherverstärker abgespielt, wenn ein RFID-Scan eine Spule in Bambuddy findet. Die Lautstärke (0–100, Standard 60; 0 = aus) wird über einen Schieberegler in den Touchscreen-Einstellungen und in der Web-Oberfläche (mit der Schaltfläche **Ton testen**) eingestellt. |
| **Datenquelle** | Interne Inventar-API von Bambuddy: `GET /api/v1/inventory/locations` und `GET /api/v1/inventory/spools`, abgefragt alle 15 s in einer Hintergrundaufgabe. Der API-Schlüssel wird als `X-API-Key` gesendet. |
| **Druckerzuweisung** | Spulen, die noch einen Lagerort haben, aber aktuell einem Druckerfach zugewiesen sind (AMS oder externe Spule, über `GET /api/v1/inventory/assignments`), werden mit einem kleinen Druckersymbol auf ihrem Farbfeld in der Web-Oberfläche, in der Web-Display-Vorschau und auf dem Touchscreen-Display markiert. |
| **Netzwerk** | WLAN-Station mit DHCP-Hostname `bambutagger-shelfbuddy`; mDNS `bambutagger-shelfbuddy.local`; ArduinoOTA mit Passwort aus `secrets.h`. Ist kein WLAN konfiguriert oder verbindet sich die Station nicht innerhalb von 15 s, öffnet sich ein Fallback-Einrichtungs-Access-Point **`BambuTagger-ShelfBuddy`** (WPA2-Passwort **`987654321`**) unter `http://192.168.4.1/` und schließt sich wieder, sobald sich die Station verbindet. |
| **GitHub-OTA** | Prüft das neueste GitHub-Release (`VID-PRO/BambuTagger-ShelfBuddy`), lädt `firmware.bin` herunter, prüft dessen SHA-256 gegen `firmware.json`, schreibt es in den inaktiven OTA-Slot und startet neu. Verfügbar in der Web-Oberfläche (System → Firmware-Update) und auf dem Touchscreen (Einstellungen → **Update** → GitHub-OTA-Dialog mit Version, Status und Fortschrittsbalken). Wird ein Update über die Web-Oberfläche gestartet, öffnet sich der OTA-Fortschritt automatisch auch auf dem Touchscreen. |
| **Web-Oberfläche** | Eingebettete responsive Web-Oberfläche unter `http://bambutagger-shelfbuddy.local/` mit Übersicht, Regalen, Einstellungen, Systemseite (inklusive GitHub-OTA) und einer Live-Display-Vorschau. |
| **Hardware-Unterstützung** | WT32-SC01 Plus: ST7796S 320×480 8-Bit-8080-Parallel-Display, FT6336U-Touch, Hintergrundbeleuchtungs-PWM, 2 MB Quad-PSRAM; RC522-RFID-Leser. |

---

## Screenshots

<table>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/web-overview.png"><img src="docs/screenshots/web-overview.png" alt="ShelfBuddy-Weboberfläche – Übersicht mit Status, Zählern, Regalvorschau und Display-Vorschau" width="380"></a><br>
      <sub><b>Web-UI – Übersicht</b> – Status, Kennzahlen und Live-Vorschau</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/web-shelves.png"><img src="docs/screenshots/web-shelves.png" alt="ShelfBuddy-Weboberfläche – Regale-Seite mit Regal-Tabs und Kacheln der Lagerorte" width="380"></a><br>
      <sub><b>Regale</b> – Lagerorte im Raster nach Zeile/Spalte mit Spulen-Farbkreisen</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/web-settings.png"><img src="docs/screenshots/web-settings.png" alt="ShelfBuddy-Weboberfläche – Einstellungen-Seite für WLAN und Bambuddy-Verbindung" width="380"></a><br>
      <sub><b>Einstellungen</b> – WLAN-Scan, Bambuddy-Verbindung, Regal-Auswahl und Highlight-Timeout</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/web-system.png"><img src="docs/screenshots/web-system.png" alt="ShelfBuddy-Weboberfläche – Systemseite mit Geräteinformationen und Neustart" width="380"></a><br>
      <sub><b>System</b> – Geräteinformationen, Speicher, Neustart und GitHub-OTA</sub>
    </td>
  </tr>
  <tr>
    <td align="center" colspan="2">
      <a href="docs/screenshots/display-shelf.png"><img src="docs/screenshots/display-shelf.png" alt="ShelfBuddy 320x480 Display-Regalansicht" width="220"></a><br>
      <sub><b>Display</b> – 320×480 Portrait-Ansicht mit Raster, Farbkreisen und Status-Icons</sub>
    </td>
  </tr>
</table>

Die Web-UI-Screenshots stammen aus der echten Weboberfläche auf dem WT32-SC01 Plus; die Display-Ansicht zeigt die 320×480-Vorschau aus der Web-UI.

---

## Hardware

| Komponente | Hinweise |
| --- | --- |
| **WT32-SC01 Plus** | ESP32-S3, 16 MB Flash, 2 MB Quad-PSRAM, 3,5″ 320×480 ST7796S, FT6336U kapazitiver Touch, MAX98357 Lautsprecherverstärker (ungenutzt), natives USB-C |
| **RC522-RFID-Leser** | 3,3-V-SPI-Modul für 13,56-MHz-ISO-14443A-Tags, angeschlossen am 8-poligen E/A-Anschluss |
| **Lautsprecher** | Optionaler kleiner 4–8-Ω-Lautsprecher am integrierten 2-poligen JST-Lautsprecheranschluss (interner I2S-Verstärker auf GPIO35/36/37) für den Scan-Bestätigungston |
| **USB-C-Kabel** | Erstes Flashen und Stromversorgung. Spätere Updates funktionieren über WLAN per GitHub-OTA (Web-Oberfläche / Display) oder ArduinoOTA. |

Eine Waage oder ein Etikettendrucker ist nicht erforderlich; der Lautsprecher ist optional (Geräuschloser Betrieb ist in Ordnung).

### Pinbelegung (integriert)

| Funktion | GPIO |
| --- | --- |
| Display 8080 WR / RS(DC) / RST | GPIO47 / GPIO0 / GPIO4 |
| Display D0–D7 | GPIO9, GPIO46, GPIO3, GPIO8, GPIO18, GPIO17, GPIO16, GPIO15 |
| Hintergrundbeleuchtung PWM | GPIO45 |
| Touch I2C SDA / SCL / INT | GPIO6 / GPIO5 / GPIO7 (FT6336U unter `0x38`) |
| Klimasensor I2C SDA / SCL | GPIO43 / GPIO44 (DEBUG-Header Pin 3 / 4; separater `Wire1`-Bus) |
| Lautsprecher I2S LRCLK / BCLK / DOUT | GPIO35 / GPIO36 / GPIO37 (integrierter Klasse-D-Verstärker) |

### RC522-Verkabelung (8-poliger E/A-Anschluss)

| RC522-Pin | 8-poliger E/A-Pin | WT32-SC01 Plus GPIO | Hinweise |
| --- | --- | --- | --- |
| VCC (3,3 V) | – | 3,3 V (z. B. DEBUG Pin 2) | **Nicht Pin 1 (+5 V) verwenden**, es sei denn, Ihr RC522-Modul besitzt einen eigenen 5-V-Eingang / 3,3-V-Regler |
| GND | 2 (`-`) | GND | |
| SDA / NSS (CS) | 3 | GPIO10 | Chip-Select |
| MOSI | 4 | GPIO11 | SPI-Datenausgang |
| MISO | 5 | GPIO12 | SPI-Dateneingang |
| SCK | 6 | GPIO13 | SPI-Takt |
| RST | 7 | GPIO14 | Reset (wird von der Firmware angesteuert) |
| IRQ | – | – | Wird nicht verwendet; Pin 8 / GPIO21 kann unverbunden bleiben |

Die SPI-Pins sind in `include/config.h` definiert (`PIN_RFID_*`). Der Leser wird alle 150 ms abgefragt; die Firmware enthält einen kleinen RC522-Treiber im Projekt, sodass keine externe RFID-Bibliothek benötigt wird.

### Temperatur-/Feuchtigkeitssensor (I2C) und Home Assistant

Ein Temperatur-/Feuchtigkeitssensor ist optional. ShelfBuddy nutzt den **DEBUG-Header** mit einem separaten I2C-Bus (`Wire1`, 100 kHz), damit der Touch-Controller-Bus nicht gestört wird:

| Sensor-Pin | DEBUG-Header | WT32-SC01 Plus |
| --- | --- | --- |
| VCC (3,3 V) | Pin 2 (`+3.3V`) | 3,3 V |
| SDA | Pin 4 (`ESP_RXD`) | GPIO44 |
| SCL | Pin 3 (`ESP_TXD`) | GPIO43 |
| GND | Pin 7 (`GND`) | GND |

Verwenden Sie ein **3,3-V**-Sensormodul mit I2C-Pull-ups (die meisten Breakout-Boards haben sie; bei einem nackten Sensor 4,7 kΩ gegen 3,3 V ergänzen). Kein 5 V verwenden. Unterstützte Sensoren werden beim Start automatisch erkannt und alle 5 s abgefragt:

| Sensor | I2C-Adresse |
| --- | --- |
| SHT31 / SHT35 | `0x44` oder `0x45` |
| SHT40 / SHT41 / SHT45 | `0x44` oder `0x45` |
| SHT21 / Si7021 | `0x40` |
| AHT20 / AHT21 | `0x38` |
| BME280 | `0x76` oder `0x77` |

Konfigurieren Sie den **MQTT-Broker** in der Web-Oberfläche unter **Einstellungen → MQTT Discovery** (Broker-Host, Port, optionaler Benutzername/Passwort, Discovery-Präfix, Standard `homeassistant`). Lassen Sie den Host leer, um MQTT zu deaktivieren. Nach **Speichern & Neustart** verbindet sich ShelfBuddy mit dem Broker und veröffentlicht dauerhafte (retained) Home-Assistant-MQTT-Discovery-Konfigurationen und State-Topics:

- Discovery: `homeassistant/sensor/shelfbuddy_<mac6>/temperature/config` und `.../humidity/config`
- State: `shelfbuddy/<mac6>/temperature`, `shelfbuddy/<mac6>/humidity`
- Verfügbarkeit/LWT: `shelfbuddy/<mac6>/availability` (`online` / `offline`)

Home Assistant erstellt dann zwei Entitäten, typischerweise `sensor.shelfbuddy_<mac6>_temperature` und `sensor.shelfbuddy_<mac6>_humidity`, mit den Geräteklassen `temperature` / `humidity` und den Einheiten `°C` / `%`. Aktivieren Sie in Bambuddy **Settings → Network → Home Assistant** (HA-URL + langlebiger Token) und fügen Sie die beiden Entitäten unter **Home Assistant Sensors (Storage Locations)** für den gewünschten Lagerort hinzu. Bambuddy fragt Home Assistant ab und zeigt die Messwerte sowie optionale Warnungen auf der Lagerort-Karte an. Die Systemseite der ShelfBuddy-Weboberfläche zeigt den erkannten Sensor, die Messwerte und den MQTT-Status; die Einstellungsseite des Touchscreens bleibt unverändert, MQTT wird über die Web-Oberfläche konfiguriert. Auf dem Regal-Display zeigt die Kopfzeile die aktuelle Temperatur und einen größeren Luftfeuchtigkeitswert (z. B. `23.4°C` und `45%`) auf der rechten Seite der Regal-Zusammenfassungszeile an, sobald ein Sensor angeschlossen ist und gültige Werte liefert; ohne Sensor bleibt beides ausgeblendet. Die Web-UI zeigt Temperatur und Luftfeuchtigkeit außerdem direkt an den Regal-Karten auf der Übersichts- und Regal-Seite, auf der Übersichts-Karte, in der Live-Statusleiste und in der Display-Vorschau. Auf der Regal-Seite werden die Klima-Chips nur angezeigt, solange das eigene konfigurierte Regal des Geräts ausgewählt ist; bei anderen Regalen werden sie ausgeblendet. Unter **Einstellungen → Klima-Schwellwerte** lassen sich getrennte Schwellwerte für Achtung (gelb) und Warnung (rot) für Temperatur und Luftfeuchtigkeit konfigurieren; Werte werden auf dem Display und in der Web-UI entsprechend eingefärbt, sobald sie die Schwellwerte erreichen. MQTT nutzt einfaches TCP (Standardport 1883, kein TLS).

---

## Schnellstart

### 1. Secrets konfigurieren

Kopieren Sie `include/secrets.example.h` nach `include/secrets.h` (von Git ignoriert) und tragen Sie ein:

```cpp
#define WIFI_SSID        "your-wifi"
#define WIFI_PASSWORD    "your-wifi-password"
#define BAMBUDDY_URL     "http://192.168.1.50:8000"
#define BAMBUDDY_API_KEY "your-bambuddy-api-key"
#define OTA_PASSWORD     "shelfbuddy"
```

Dies sind nur die anfänglichen Standardwerte; WLAN, Bambuddy, Regalname und Hervorhebung-Timeout können später auf dem Gerät unter **Einstellungen** oder in der Web-Oberfläche geändert werden.

### 2. Bauen und flashen

```bash
pio run -t upload
```

Direkt mit der PlatformIO-CLI-venv: `~/.platformio/penv/Scripts/pio.exe run -t upload`. Wählen Sie den USB-C-Port, wenn mehr als ein Board angeschlossen ist (`--upload-port COM10`).

Alternativ ein veröffentlichtes Release-Factory-Image per USB flashen:

```bash
python -m esptool --chip esp32s3 write_flash 0x0 BambuTagger-ShelfBuddy.bin
```

Oder **GitHub-OTA** direkt aus der Web-Oberfläche (System → Firmware-Update) oder auf dem Touchscreen (Einstellungen → Update) nutzen, nachdem das Gerät läuft.

### 3. Fallback-Einrichtungs-Access-Point

Ist kein WLAN konfiguriert oder das konfigurierte Netzwerk innerhalb von 15 Sekunden nicht erreichbar, öffnet ShelfBuddy einen WPA2-Access-Point:

| Einstellung | Wert |
| --- | --- |
| SSID | `BambuTagger-ShelfBuddy` |
| Passwort | `987654321` |
| Web-Oberfläche | `http://192.168.4.1/` |

Mit diesem AP verbinden, die Web-Oberfläche öffnen und WLAN, Bambuddy-URL/API-Schlüssel, Regalname und Hervorhebung-Timeout konfigurieren. Nach **Speichern & Neustart** verbindet sich das Gerät mit dem konfigurierten WLAN und schließt den Einrichtungs-AP. AP-SSID, Passwort und Timeout sind in `include/config.h` definiert (`SHELFBUDDY_AP_*`).

### 4. Display verwenden

- ShelfBuddy ruft die Lagerorte und Spulen nach dem WLAN-Verbinden von Bambuddy ab.
- GitHub-OTA: auf dem Touchscreen **Einstellungen → Update** öffnen (oder Web-Oberfläche → **System → Firmware-Update**), **Check GitHub** antippen und bei verfügbarem Update **Install vX** wählen. Das Gerät prüft die SHA-256-Prüfsumme und startet automatisch neu.
- Nach unten wischen, um **Einstellungen** zu öffnen, **Regalname** antippen und das Startregal aus der Bambuddy-Regalliste (oder `(first shelf)`) wählen, dann **Speichern & Neustart**.
- Nach links/rechts wischen, um zwischen Regalen zu wechseln.
- Das RFID-Tag einer Spule an den RC522 halten: Bei erfolgreichem Scan (Spule gefunden) ertönt ein Bestätigungston, die Lagerort-Kachel wird hervorgehoben, das Display springt zu diesem Regal und WLED beleuchtet den Lagerort über die in Bambuddy am Lagerort gespeicherte WLED-Konfiguration. Hat die Spule keinen Lagerort, werden alle leeren Lagerorte des entsprechenden Regals per WLED beleuchtet und die Spule wird automatisch dem ersten freien Platz des konfigurierten Regals zugewiesen (bzw. dem nächsten Regal mit freien Plätzen, falls es voll ist).
- Lautstärke für den Scan-Ton: Schieberegler **Einstellungen → Lautstärke** auf dem Touchscreen oder Web-Oberfläche → Einstellungen → Anzeige → Lautstärke (mit **Ton testen**).
- Nach unten wischen, um **Einstellungen** zu öffnen, ein Feld antippen zum Eingeben, dann **Speichern & Neustart**.
- Nach dem Neustart ist das Gerät unter `bambutagger-shelfbuddy.local` erreichbar (DHCP-Hostname `bambutagger-shelfbuddy`).
- Ist kein WLAN konfiguriert oder kann keine Verbindung hergestellt werden, dem Fallback-AP **`BambuTagger-ShelfBuddy`** (Passwort **`987654321`**) beitreten und `http://192.168.4.1/` öffnen, um WLAN und Bambuddy zu konfigurieren.
- Web-Oberfläche: `http://bambutagger-shelfbuddy.local/` in einem Browser öffnen.
- OTA-Updates: `pio run -t upload --upload-port bambutagger-shelfbuddy.local`.

---

## Display & Bedienung

| Geste / Bereich | Aktion |
| --- | --- |
| Nach links wischen | Nächstes Regal |
| Nach rechts wischen | Vorheriges Regal |
| Nach unten wischen (Regalansicht) | Einstellungen öffnen |
| Nach oben wischen oder **Zurück** (Einstellungen) | Einstellungen schließen |
| Einstellungsfeld antippen | Bildschirmtastatur für WLAN-SSID, WLAN-Passwort, Bambuddy-URL, Bambuddy-API-Schlüssel oder Hervorhebung-Timeout (Sekunden, 1–3600) öffnen; **Regalname** öffnet eine auswählbare, von Bambuddy geladene Regalliste; **Lautstärke** ist ein horizontaler Schieberegler (0–100 %) |
| Regal in der Liste antippen | Startregal auswählen (oder `(first shelf)` für automatische Auswahl); wird mit **Speichern & Neustart** angewendet |
| **Speichern & Neustart** | Einstellungen prüfen, im NVS speichern, Gerät neu starten |
| **Update** (Kopfzeile der Einstellungen) | GitHub-OTA-Dialog öffnen: zeigt installierte/neueste Version, Status und Fortschritt; **Check GitHub** ruft das neueste Release-Manifest ab, **Install vX** lädt `firmware.bin` herunter, flasht es mit SHA-256-Prüfung und startet danach automatisch neu |
| Web-Oberfläche → System → Firmware-Update | Gleiche GitHub-OTA-Prüfung/-Aktualisierung mit Live-Prozentanzeige und Status |
| Web-Oberfläche → Einstellungen → Lautstärke | Lautstärkeregler (0–100 %) und Testton mit **Ton testen** |
| Web-Oberfläche → Einstellungen → Anzeige | Hervorhebung-Timeout sowie **Dimmen nach** (Minuten, Standard 5, `0` = nie) und **Schlafen nach** (Minuten, Standard 10, `0` = nie) für den Screensaver |
| Display im Dim-/Schlafmodus antippen | Weckt das Display (volle Helligkeit) und startet den Inaktivitäts-Timer neu; der Weck-Tipp wird nicht an die Oberfläche weitergegeben |
| Spulen-Tag scannen (RC522) | Spule in Bambuddy nachschlagen; zu ihrem Regal wechseln und ihre Lagerort-Kachel hervorheben (Akzentrahmen, wird nach dem konfigurierten Timeout gelöscht). Hat die Spule keinen Lagerort, wird sie automatisch dem ersten freien Platz im konfigurierten Regal zugewiesen; ist dieses Regal voll, wird das nächste Regal mit freien Plätzen verwendet und angezeigt |
| Freie Kachel nach fehlgeschlagener/keiner automatischen Zuweisung antippen | Spule in Bambuddy manuell diesem Lagerort zuweisen (Hervorhebung wird nach dem konfigurierten Timeout gelöscht) |

Die Kopfzeile zeigt links das BambuTagger-Logo und rechts zwei kleine Statussymbole: WLAN und Bambuddy-Backend. Die Fußzeile zeigt den aktuellen Zähler belegt/gesamt und einen kurzen Gestenhinweis; solange eine gescannte Spule aktiv ist, zeigt sie stattdessen das Spulenlabel beginnend mit der Marke (Marke, Material, Farbe) und den Lagerort-/Zuweisungshinweis.

---

## Funktionsweise

```
 Bambuddy  ◄── HTTP GET /api/v1/inventory/locations + /api/v1/inventory/spools
    │      ◄── GET /api/v1/inventory/spools/by-tag?tag_uid=…      (RFID-Scan)
    │      ◄── PATCH /api/v1/inventory/spools/{id} {"location_id":N} (zuweisen)
    │      ◄── POST /api/v1/inventory/wled-search/highlight       (WLED über Lagerort-Konfiguration)
    │
    ▼  (Hintergrundaufgabe, alle 15 s + Befehls-Warteschlange)
  ShelfBuddy (ESP32-S3)
    ├── Einstellungen (NVS: WLAN-SSID/Passwort, Bambuddy-URL/API-Schlüssel, Regalname, Hervorhebung-Timeout, Lautstärke)
    ├── WLAN-Station + Fallback-Einrichtungs-AP (BambuTagger-ShelfBuddy / 987654321)
    ├── Regalmodell: Wurzeln = Regale, Blatt-Lagerorte = Kacheln, Spulen gruppiert nach location_id
    ├── Startregal aus der Bambuddy-Regalliste konfiguriert; Wischen links/rechts durchläuft alle Regale
    ├── RC522 RFID am 8-poligen E/A-Anschluss (SPI2/FSPI) + I2S-Scan-Bestätigungston
    ├── Web-Oberfläche + JSON-API (Port 80, /api/ota/…)
    ├── GitHub-OTA (Manifest + SHA-256, Web-Oberfläche und Touchscreen)
    └── LVGL-9.5-Oberfläche auf LovyanGFX ST7796S (320×480 Hochformat)
```

- Übergeordnete Lagerorte (kein Elternteil oder Elternteil nicht vorhanden) werden zu Regalen; Wischen links/rechts durchläuft alle Regale.
- **Regalname** wird aus den übergeordneten Regalen gewählt, die Bambuddy liefert (Touchscreen-Liste / Web-Auswahlmenü; `(first shelf)` = automatisch). Er wählt das Startregal; das Wischen zu jedem Regal bleibt verfügbar. Hat das Startregal keinen freien Platz, wird automatisch das nächste Regal mit freien Plätzen gewählt.
- Blatt-Lagerorte (ohne Kinder) werden zu Kacheln; Lagerorte mit direkt zugewiesenen Spulen werden ebenfalls angezeigt (ein Regal mit eigenen Spulen erhält also eine zusätzliche Kachel).
- Kacheln werden in einem Raster anhand von Lagerortnamen wie `Row 1 Col 1`, `R1 C1`, `R1C1`, `Row1, Col1`, `1/1` platziert (Groß-/Kleinschreibung irrelevant, auch mit `-`/`_`/`:`-Trennern; fällt auf ein fortlaufendes Raster zurück, wenn keine Zeile/Spalte-Namen vorhanden sind).
- Spulen, die direkt dem übergeordneten Regal ohne exakten Zeile/Spalte-Lagerort zugewiesen sind, werden in einer eigenen vollbreiten Zeile über dem Raster angezeigt (mit Materialbeschriftungen); andere untergeordnete Lagerorte bleiben im Raster.
- Die Kopfzeile zeigt die Regalanzahl zusammen mit den auf dem Regal vorhandenen Materialtypen; während eines Scans zeigt sie Marke, Material und Farbe der gescannten Spule.
- Jedes Spulen-Farbfeld visualisiert den verbleibenden Füllstand (Füllung von unten; die Web-Oberfläche zeigt zusätzlich den Prozentwert) und seinen Materialtyp.
- Lagerorte mit mehreren Spulen zeigen bis zu 8 Farbfelder in einer Kachel.
- Jede Spule zeigt ihren Materialtyp (`PLA`, `PETG`, `TPU`, ...) unter dem Farbfeld in der Web-Oberfläche / Display-Vorschau und unter dem Farbfeld auf dem Touchscreen bei Einzelspulen-Kacheln.
- RFID-Tag-Suche und Lagerort-Zuweisung laufen in der Hintergrund-API-Aufgabe über eine Befehls-Warteschlange; die LVGL-Schleife wird nie durch HTTP-Anfragen blockiert. Gescannte Spulen ohne Lagerort werden automatisch dem ersten freien Platz (unter Beachtung von `max_spools`) des konfigurierten Regals zugewiesen, bzw. des nächsten Regals mit freien Plätzen, wenn das konfigurierte Regal voll ist; das Display springt dann zu diesem Regal und hebt die Kachel hervor.
- Die Oberfläche wird nur neu aufgebaut, wenn sich Daten, Verbindungszustand oder RFID-Scan-Zustand ändern; LVGL-Puffer liegen im internen DMA-RAM, JSON-Parsing nutzt PSRAM.

---

## Projektstruktur

```text
platformio.ini          PlatformIO-Umgebung, LovyanGFX/LVGL/ArduinoJson, PSRAM-Konfiguration
partitions.csv          16-MB-Flash-Layout (zwei OTA-App-Slots)
include/config.h        Standardwerte, Hostname, Einrichtungs-AP-SSID/Passwort/Timeout, Versions-Fallback
include/lv_conf.h       LVGL-9.5-Konfiguration
include/secrets.example.h  Vorlage für die von Git ignorierte secrets.h
src/main.cpp            Startreihenfolge, mDNS, ArduinoOTA, Hauptschleife
src/wifi_portal.cpp/.h  WLAN-Station-Verbindung + Fallback-Einrichtungs-AP
src/display.cpp/.h      LovyanGFX WT32-SC01-Plus-Panel + Touch + LVGL-Integration, Backlight-Helligkeit
src/screensaver.cpp/.h  Screensaver (Dimmen 20 %, Schlafen, Aufwecken per Touch, Aktivitäts-Reset)
src/api.cpp/.h          Bambuddy-Abfrageaufgabe, Tag-Suche/Lagerort-Zuweisung, WLED-Hervorhebung, Regalmodell
src/rfid.cpp/.h         Minimaler RC522-SPI-Treiber (UID lesen, Abfrage)
src/audio.cpp/.h        I2S-Lautsprecherton für erfolgreiche Scans (asynchrone Aufgabe)
src/settings.cpp/.h     NVS-gestützte WLAN-/Bambuddy-/Display-/Audio-Einstellungen
src/ota.cpp/.h          GitHub-Release-OTA (Manifest, SHA-256, asynchroner Download/Flash)
src/ui.cpp/.h           Regalseiten, Rasterlayout, RFID-Hervorhebung/-Zuweisung, Einstellungen, Regalauswahl, OTA-Dialog
src/web_server.cpp/.h   HTTP-Server und JSON-API (/api/status, /api/shelves, /api/settings, /api/ota/…)
src/web_assets.cpp/.h   Eingebettete Web-Oberfläche (generiert aus web/index.html)
web/index.html          Quellcode der Web-Oberfläche (eingebettet über scripts/embed_web.py)
scripts/embed_web.py    Bettet web/index.html + Logos/Icons in src/web_assets.cpp/.h ein
scripts/export_readme_pdf.py  Rendert README.md/README-de.md nach BambuTagger-ShelfBuddy-en.pdf/-de.pdf (Headless-Chrome/Edge)
scripts/version.py      PlatformIO-Extraskript: injiziert die Version aus dem Release-Tag
scripts/make_manifest.py Erstellt dist/firmware.json für GitHub-OTA
.github/workflows/release.yml  Baut und hängt Firmware-Assets an GitHub-Releases
src/logo_small.c/.h     Eingebettetes BambuTagger-Kopfzeilen-Logo
src/lvgl_custom_malloc.c  LVGL-Speicherzuweiser mit internen DMA-/PSRAM-Hilfsfunktionen
docs/screenshots/       In dieser README verwendete Screenshots
```

---

## GitHub-Release & OTA

Erstellen und veröffentlichen Sie ein GitHub-Release mit einem semantischen Tag (z. B. `v1.0.0`). Der Workflow [`.github/workflows/release.yml`](.github/workflows/release.yml) baut die Firmware mit der Version aus dem Tag (über `scripts/version.py`) und hängt Folgendes an:

| Datei | Zweck |
| --- | --- |
| `BambuTagger-ShelfBuddy.bin` | Factory-Image (Bootloader + Partitionen + boot_app0 + App), mit esptool bei `0x0` flashen |
| `firmware.bin` | Nur-App-Image für OTA-Updates (wird in den inaktiven OTA-Slot geschrieben) |
| `firmware.json` | OTA-Manifest: Version, Größe, SHA-256, Chip/Board |
| `SHA256SUMS.txt` | Prüfsummen aller Release-Dateien |

Der Workflow kann auch manuell über **Actions → Release Firmware → Run workflow** gestartet werden; die Dateien sind dann als Workflow-Artefakt verfügbar. Das GitHub-OTA des Geräts prüft `/releases/latest/download/firmware.json` und `/releases/latest/download/firmware.bin`, verifiziert die SHA-256 aus dem Manifest und startet nach erfolgreicher Installation neu. Lokale Entwicklungs-Builds melden die Version `<tag>-dev` aus dem nächstgelegenen Git-Tag (z. B. `1.0.1-dev`).

---

## Hinweise

- Es wird die interne Inventar-API von Bambuddy verwendet (`/api/v1/inventory/...`). Läuft Ihr Bambuddy im Spoolman-Modus, unterscheiden sich die Spulen-Endpunkte; passen Sie `src/api.cpp` an.
- RC522-Versorgungsspannung: Pin 1 des 8-poligen E/A-Anschlusses ist **+5 V**. Ein Standard-RC522-Modul ist ein 3,3-V-Gerät — speisen Sie es mit 3,3 V (DEBUG-Anschluss Pin 2 oder ein 3,3-V-Pad), es sei denn, Ihr Modul unterstützt ausdrücklich 5-V-Eingang mit integriertem Regler. Alle SPI- und RST-Leitungen arbeiten mit 3,3-V-Pegel.
- Das WLED-Feedback nutzt die pro Lagerort in Bambuddy konfigurierte WLED-URL, das Segment, die erste LED und die LED-Anzahl (`wled_config`); ShelfBuddy spricht nicht direkt mit WLED. Bei Spulen ohne Lagerort werden alle freien Lagerorte des Zielregals an den Highlight-Endpunkt von Bambuddy gesendet und wieder gelöscht, wenn die Display-Hervorhebung abläuft.
- Hat eine gescannte Spule keinen Lagerort in Bambuddy, weist ShelfBuddy sie automatisch dem ersten freien Lagerort des konfigurierten Regals zu (`PATCH /api/v1/inventory/spools/{id}` mit `{"location_id": N}`), bzw. dem nächsten Regal mit freien Plätzen, wenn das konfigurierte Regal voll ist, aktualisiert dann das Regal und zeigt das zugewiesene Regal an. Hat kein Regal einen freien Platz oder schlägt die Anfrage fehl, werden freie Lagerorte mit einem `+` markiert und können manuell angetippt werden. Gescannte Tags werden über ihre 4- oder 7-Byte-UID (Hex in Großbuchstaben) per `by-tag` nachgeschlagen. Das Startregal (`shelf_name`, wählbar aus der Bambuddy-Regalliste) und das Hervorhebung-Timeout (`timeout_s`) werden im NVS gespeichert und können in den Touchscreen-Einstellungen oder der Web-Oberfläche geändert werden.
- Die Screensaver-Zeiten werden ebenfalls im NVS gespeichert (`dim_min` / `sleep_min`, Minuten, `0` = nie; Standard 5/10). Beim Dimmen läuft das Backlight auf 20 %, beim Schlafen auf 0 %; die Werte werden nach **Speichern & Neustart** übernommen und lassen sich in den Touchscreen-Einstellungen oder der Web-Oberfläche ändern. RFID-Scans und laufende GitHub-OTA-Updates setzen den Timer zurück.
- Wirken die Displayfarben invertiert, `cfg.invert` in `src/display.cpp` umschalten. Ist das Bild oder der Touch bei Ihrer Board-Revision gedreht/gespiegelt, `LCD_ROTATION` in `include/config.h` oder die `offset_rotation`-Felder in `src/display.cpp` anpassen.
- Der Hostname ist standardmäßig `bambutagger-shelfbuddy` (`SHELFBUDDY_HOSTNAME` in `include/config.h`).
- Fallback-Einrichtungs-AP: SSID `BambuTagger-ShelfBuddy`, Passwort `987654321`, Web-Oberfläche unter `http://192.168.4.1/`. Er öffnet sich sofort, wenn keine WLAN-SSID konfiguriert ist, andernfalls nach 15 Sekunden ohne Stationsverbindung, und schließt sich, sobald sich die Station verbindet.

---

<p align="center">
  <sub><a href="https://www.bambutagger.de">bambutagger.de</a> · <a href="https://ko-fi.com/bambutagger">Support on Ko-fi</a></sub>
</p>
