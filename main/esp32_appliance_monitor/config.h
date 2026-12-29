#pragma once
// ============================================================
//  config.h - pins, calibration and shared data types
//  Edit calibration values here only.
// ============================================================

// ---------- Pins ----------
const int VOLTAGE_PIN = 34;   // ZMPT101B OUT PIN
const int CURRENT_PIN = 35;   // ACS712 OUT PIN via 10k/20k divider
const int RELAY_PIN   = 26;   // relay IN1 PIN (active-LOW)

// ---------- ADC (Analog to Digital Conversion) ----------
const int   SAMPLES      = 600;   // samples per RMS window (~5 mains cycles)
const int   ADC_MIDPOINT = 2048;  // 12-bit midpoint
const float ADC_VREF     = 3.3;

// ---------- Voltage calibration ----------
// From: 249.0 V multimeter / 450.7 Raw RMS
// AFTER THE CALIBRATION FROM THE VOLTAGE SENSOR, FILL IN THE VALUES BELOW
const float ZMPT_CALIBRATION_FACTOR = 0.5525;

// ---------- Current calibration ----------
const float ACS712_SENSITIVITY  = 0.066;  // V per A (30A variant)
const float ACS712_VCC_MIDPOINT = 2.5;    // zero-current voltage at 5V supply
const float DIVIDER_RATIO = 20000.0 / (10000.0 + 20000.0);

// ---------- Frequency ----------
const float         HZ_HYSTERESIS    = 30.0;     // ADC counts
const int           HZ_EDGES_NEEDED  = 11;       // 10 periods averaged
const unsigned long HZ_TIMEOUT_US    = 600000UL; // give up after 600 ms

// ---------- Mains presence ----------
//const float MAINS_PRESENT_V = 49.5;   // below this, grid is treated as down
const float MAINS_PRESENT_V = 120.0;
const float I_DEADBAND      = 0.15;

// ---------- One complete measurement ----------
struct Reading {
  float volts;   // V
  float amps;    // A
  float realW;   // W
  float va;      // VA
  float pf;      // power factor
  float hz;      // Hz
};

// ---------- Time and daily report ----------
const long GMT_OFFSET_SEC = 3600;               // Nigeria (WAT, UTC+1)
const int  DST_OFFSET_SEC = 0;
const unsigned long LOG_INTERVAL_MS = 300000UL; // one CSV row every 5 minutes
const int  REPORT_HOUR   = 23;                  // report window: 23:50 to 23:59
const int  REPORT_MINUTE = 50;