// ============================================================
//  esp32_appliance_monitor.ino - main sketch
//
//  Modules in this folder:
//    config.h            pins, calibration, Reading struct
//    adc_calibration.*   V, A, W, VA, PF, Hz from ZMPT101B + ACS712
//    wifi_telegram.*     WiFi and Telegram bot
//    daily_report.*      5-minute CSV log and 23:50 daily report
//    secrets.h           WiFi and bot credentials (private)
//
//  Sensors:
//    BMP280 (0x77)  -> pressure
//    AHT10/AHT20 (0x38) -> temperature and humidity
//
//  Libraries needed: Universal Telegram Bot, ArduinoJson,
//  Adafruit BMP280 Library, Adafruit AHTX0, Adafruit Unified Sensor.
// ============================================================
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_AHTX0.h>
#include <Preferences.h>

#include "config.h"
#include "adc_calibration.h"
#include "wifi_telegram.h"
#include "daily_report.h"

// ---------- Environmental sensors ----------
Adafruit_BMP280 bmp;     // pressure
Adafruit_AHTX0  aht;     // temperature and humidity
bool bmpOK = false;
bool ahtOK = false;

struct Env {
  float tempC;
  float humPct;
  float pressHpa;
  bool  valid;
};

void envBegin() {
  bmpOK = bmp.begin(0x77) || bmp.begin(0x76);
  ahtOK = aht.begin();

  if (bmpOK) {
    bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                    Adafruit_BMP280::SAMPLING_X2,
                    Adafruit_BMP280::SAMPLING_X16,
                    Adafruit_BMP280::FILTER_X16,
                    Adafruit_BMP280::STANDBY_MS_500);
  }

  Serial.println(bmpOK ? "BMP280 OK (pressure)" : "BMP280 NOT found");
  Serial.println(ahtOK ? "AHT OK (temp/humidity)" : "AHT NOT found");
}

Env readEnvironment() {
  Env e = {0, 0, 0, false};
  if (!ahtOK || !bmpOK) return e;

  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);

  e.tempC    = temp.temperature;
  e.humPct   = humidity.relative_humidity;
  e.pressHpa = bmp.readPressure() / 100.0F;   // Pa -> hPa
  e.valid    = true;
  return e;
}

// ---------- Local state ----------
Preferences prefs;

bool relayState = false;
float energyWh = 0;                       // persisted total
unsigned long lastEnergyMs = 0;
unsigned long lastEnergySave = 0;
const float MIN_POWER_W = 2.0;            // ignore noise when adding energy
const unsigned long ENERGY_SAVE_INTERVAL = 600000UL;   // 10 minutes
const unsigned long PRINT_INTERVAL = 5000;
unsigned long lastPrint = 0;
unsigned long lastLog = 0;

// ---------- Relay ----------
bool setRelayState(bool on) {
  digitalWrite(RELAY_PIN, on ? LOW : HIGH);   // active-LOW board
  relayState = on;
  return relayState;
}

// ---------- Energy ----------
void updateEnergy(float powerW) {
  unsigned long now = millis();
  if (lastEnergyMs != 0 && powerW > MIN_POWER_W) {
    energyWh += powerW * ((now - lastEnergyMs) / 3600000.0);
  }
  lastEnergyMs = now;
}

void saveEnergy(bool force) {
  if (force || millis() - lastEnergySave > ENERGY_SAVE_INTERVAL) {
    prefs.putFloat("wh", energyWh);
    lastEnergySave = millis();
  }
}

// One electrical reading, plus energy bookkeeping
Reading measureAndRecord() {
  Reading r = takeReading();
  updateEnergy(r.realW);
  saveEnergy(false);
  return r;
}

// ---------- Text for Telegram ----------
String statusText() {
  Reading r = measureAndRecord();
  Env e = readEnvironment();

  String msg = "Appliance Monitor Status\n\n";
  msg += "IP address: " + networkIP() + "\n";
  msg += "Relay: " + String(relayState ? "ON" : "OFF") + "\n";
  msg += "Voltage: " + String(r.volts, 1) + " V\n";
  msg += "Frequency: " + String(r.hz, 2) + " Hz\n";
  msg += "Current: " + String(r.amps, 2) + " A\n";
  msg += "Real Power: " + String(r.realW, 1) + " W\n";
  msg += "Apparent Power: " + String(r.va, 1) + " VA\n";
  msg += "Power Factor: " + String(r.pf, 2) + "\n";
  msg += "Energy: " + String(energyWh / 1000.0, 3) + " kWh\n\n";

  if (e.valid) {
    msg += "Temp: " + String(e.tempC, 1) + " C\n";
    msg += "Humidity: " + String(e.humPct, 1) + " %\n";
    msg += "Pressure: " + String(e.pressHpa, 1) + " hPa";
  } else {
    msg += "Environment sensors not responding";
  }
  return msg;
}

String energyText() {
  return "Energy used: " + String(energyWh / 1000.0, 3) + " kWh";
}

void resetEnergyCounter() {
  energyWh = 0;
  saveEnergy(true);
}

bool sendReportCb(const String& chatId) {
  return reportSendTodayTo(chatId);
}

// Callbacks handed to the Telegram module
BotCallbacks botCallbacks = {
  statusText,
  energyText,
  setRelayState,
  resetEnergyCounter,
  sendReportCb
};

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  delay(2000);                 // lets Serial Monitor connect
  Serial.println("\n=== Appliance monitor starting ===");

  pinMode(RELAY_PIN, OUTPUT);
  setRelayState(false);

  adcInit();

  prefs.begin("energy", false);
  energyWh = prefs.getFloat("wh", 0.0);
  Serial.print("Loaded energy total: ");
  Serial.print(energyWh / 1000.0, 3);
  Serial.println(" kWh");

  Wire.begin(21, 22);
  envBegin();

  reportBegin();
  networkBegin();
}

// ---------- Loop ----------
void loop() {
  telegramPoll(botCallbacks);
  reportCheckDailySend();

  if (millis() - lastPrint > PRINT_INTERVAL) {
    Reading r = measureAndRecord();
    Env e = readEnvironment();

    Serial.print("V: ");    Serial.print(r.volts, 1);
    Serial.print("  Hz: ");  Serial.print(r.hz, 2);
    Serial.print("  I: ");   Serial.print(r.amps, 2);
    Serial.print("  P: ");   Serial.print(r.realW, 1);
    Serial.print("  PF: ");  Serial.print(r.pf, 2);
    Serial.print("  kWh: "); Serial.print(energyWh / 1000.0, 3);
    Serial.print("  Relay: "); Serial.print(relayState ? "ON" : "OFF");
    if (e.valid) {
      Serial.print("  T: ");   Serial.print(e.tempC, 1);
      Serial.print("C  RH: "); Serial.print(e.humPct, 1);
      Serial.print("%  P: ");  Serial.print(e.pressHpa, 1);
      Serial.println(" hPa");
    } else {
      Serial.println("  (env sensors missing)");
    }

    if (millis() - lastLog > LOG_INTERVAL_MS) {
      LogRow row = {
        r.volts, r.hz, r.amps, r.realW, r.va, r.pf,
        energyWh / 1000.0,
        e.tempC, e.humPct, e.pressHpa,
        relayState
      };
      reportAppend(row);
      lastLog = millis();
    }

    lastPrint = millis();
  }
}