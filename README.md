# Remote Management System (ESP32-D)

Remote monitoring and control for a mains appliance. An ESP32 measures voltage, current, power, frequency, temperature, humidity and pressure, switches the appliance through a relay, and reports through Telegram and an optional website. It keeps running on a battery during grid or generator outages.

## Features

- **Electrical readings:** voltage (V), frequency (Hz), current (A), real power (W), apparent power (VA), power factor and energy (kWh, saved to flash).
- **Environment:** temperature and humidity (AHT10/AHT20), pressure (BMP280).
- **Remote control:** `/on`, `/off` and `/status` through a Telegram bot, limited to authorized chat IDs.
- **Daily CSV log:** one row every 5 minutes, sent automatically between 23:50 and 23:59 and on demand with `/report`.
- **Battery backup:** the ESP32 and voltage sensor run from an 18650 cell, so outages are detected and reported.

## Hardware

| Part | Purpose | ESP32 pin |
|---|---|---|
| ZMPT101B | Mains voltage and frequency (parallel tap, L and N) | GPIO34 |
| ACS712-30A | Appliance current (in series with Live) | GPIO35 (via 10k/20k divider and 0.1µF) |
| Relay module | Switches the appliance Live | GPIO26 (IN1) |
| BMP280 | Pressure | I2C, GPIO21 (SDA), GPIO22 (SCL) |
| AHT10/AHT20 | Temperature and humidity | I2C, same bus |
| ESP32-D (38-pin) | Controller, WiFi and Telegram | |

## Power

- **ZMPT101B, BMP280 and AHT:** from the ESP32's **3V3** pin.
- **ACS712 and relay logic:** from **VIN (5V)**.
- **Relay coil:** from a separate 5V supply, with the **JD-VCC jumper removed**.
- **All grounds common.**

## Project layout

```
esp32_appliance_monitor/
├── esp32_appliance_monitor.ino   main sketch: setup, loop, energy, relay
├── config.h                      pins, calibration constants, Reading struct
├── adc_calibration.h/.cpp        V, A, W, VA, PF, Hz measurement
├── wifi_telegram.h/.cpp          WiFi and Telegram bot
├── daily_report.h/.cpp           CSV logging and daily report
└── secrets.h                     credentials (not committed, see below)
```

## Setup

### 1. Install the software

- Arduino IDE 2.x
- ESP32 board package by Espressif (board: **ESP32 Dev Module**)
- Libraries from Library Manager:
  - Universal Telegram Bot (Brian Lough)
  - ArduinoJson
  - Adafruit BMP280 Library
  - Adafruit AHTX0
  - Adafruit Unified Sensor

Use **Tools → Partition Scheme → Default 4MB with spiffs** (the daily log uses LittleFS).

### 2. Create `secrets.h`

Create `secrets.h` in the project folder. **Do not commit it.**

```cpp
#pragma once
const char* WIFI_SSID     = "your-wifi-name";
const char* WIFI_PASSWORD = "your-wifi-password";
const char* BOT_TOKEN     = "123456:your-bot-token";
const int   MAX_AUTHORIZED_USERS = 10;
const String AUTHORIZED_CHAT_IDS[MAX_AUTHORIZED_USERS] = {
  "123456789",
};
```

Get a bot token from **@BotFather**. Get chat IDs from **@userinfobot**. Each user must send `/start` to the bot before it can message them.

### 3. Calibrate

- **Voltage:** set `ZMPT_CALIBRATION_FACTOR` in `config.h` to `multimeter_voltage / average Raw RMS`. Current value: `0.5525`. Recalibrate after any change to the ZMPT101B pot.
- **Current:** `ACS712_SENSITIVITY` is `0.066` V/A for the 30A variant. Check the module's variant if you change it.

### 4. Flash and check

Open Serial Monitor at **115200** baud. Expect the BMP280 and AHT lines, then one reading line every 5 seconds.

## Telegram commands

| Command | Action | Who |
|---|---|---|
| `/status` | Full readings, IP address and environment | Anyone |
| `/energy` | Total kWh | Anyone |
| `/on`, `/off` | Switch the relay | Authorized |
| `/resetenergy` | Zero the energy counter | Authorized |
| `/report` | Send today's CSV | Authorized |

**Daily report:** automatic at 23:50 to 23:59 (UTC+1).

## Configuration

Key values in `config.h`:

| Constant | Default | Meaning |
|---|---|---|
| `MAINS_PRESENT_V` | `120.0` | Below this, all readings are zero |
| `I_DEADBAND` | `0.15` | Currents below this (A) show as zero |
| `LOG_INTERVAL_MS` | `300000` | CSV row interval (5 min) |
| `REPORT_HOUR` / `REPORT_MINUTE` | `23` / `50` | Start of the daily send window |
| `GMT_OFFSET_SEC` | `3600` | Time zone offset (WAT) |

## Safety

- **Mains voltage is lethal.** Disconnect mains before wiring or adjusting the ZMPT101B or ACS712. Keep the mains side inside an insulated enclosure.
- **Test the relay without an appliance first**, and check the wiring with a multimeter before connecting mains.
- **Use proper fusing and insulated terminals** on the mains side.

## Troubleshooting

- **Voltage reads non-zero with nothing connected:** check `MAINS_PRESENT_V`, and that the ZMPT101B is powered from 3V3.
- **Current reads a steady offset:** check the ACS712 gets a clean 5V, and that the divider junction sits near 1.67V with no current.
- **Power reads negative under load:** swap the ACS712's IP+ and IP- wires.
- **Environment shows "not responding":** check I2C wiring on GPIO21 and GPIO22, and that both modules are on 3V3.
- **Telegram doesn't reply:** check the bot token, and that your chat ID is in `AUTHORIZED_CHAT_IDS`.

## Licence

To be added.
