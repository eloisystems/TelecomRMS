// ============================================================
//  adc_calibration.cpp - implementation of ADC measurements
// ============================================================
#include "adc_calibration.h"

// ---------- Setup ----------
void adcInit() {
  analogReadResolution(12);
}

// ---------- Voltage RMS (ZMPT101B) ----------
static float readVoltageRMS() {
  double sumSquares = 0;
  for (int i = 0; i < SAMPLES; i++) {
    int centered = analogRead(VOLTAGE_PIN) - ADC_MIDPOINT;
    sumSquares += (double)centered * centered;
    delayMicroseconds(150);
  }
  return sqrt(sumSquares / SAMPLES) * ZMPT_CALIBRATION_FACTOR;
}

// ---------- Current RMS (ACS712 through divider) ----------
static float readCurrentRMS() {
  double sumSquares = 0;
  for (int i = 0; i < SAMPLES; i++) {
    float vSensor = analogRead(CURRENT_PIN) * (ADC_VREF / 4095.0) / DIVIDER_RATIO;
    float vCentered = vSensor - ACS712_VCC_MIDPOINT;
    sumSquares += (double)vCentered * vCentered;
    delayMicroseconds(150);
  }
  return sqrt(sumSquares / SAMPLES) / ACS712_SENSITIVITY;
}

// ---------- Real power (interleaved V and I samples) ----------
static float readRealPower() {
  double sumProducts = 0;
  for (int i = 0; i < SAMPLES; i++) {
    int rawV = analogRead(VOLTAGE_PIN);
    int rawI = analogRead(CURRENT_PIN);

    float vInst = (rawV - ADC_MIDPOINT) * ZMPT_CALIBRATION_FACTOR;
    float vSensorI = rawI * (ADC_VREF / 4095.0) / DIVIDER_RATIO;
    float iInst = (vSensorI - ACS712_VCC_MIDPOINT) / ACS712_SENSITIVITY;

    sumProducts += (double)vInst * iInst;
    delayMicroseconds(150);
  }
  return sumProducts / SAMPLES;
}

// ---------- Frequency (zero crossings with hysteresis) ----------
static float measureFrequency() {
  bool armed = false;
  int edges = 0;
  unsigned long firstEdgeUs = 0, lastEdgeUs = 0;
  unsigned long start = micros();

  while (micros() - start < HZ_TIMEOUT_US) {
    int centered = analogRead(VOLTAGE_PIN) - ADC_MIDPOINT;
    if (centered < -HZ_HYSTERESIS) {
      armed = true;
    } else if (armed && centered > HZ_HYSTERESIS) {
      unsigned long now = micros();
      if (edges == 0) firstEdgeUs = now;
      lastEdgeUs = now;
      edges++;
      armed = false;
      if (edges >= HZ_EDGES_NEEDED) break;
    }
  }

  if (edges < 2) return 0;   // no usable waveform (grid down)
  float periodUs = (float)(lastEdgeUs - firstEdgeUs) / (edges - 1);
  return 1000000.0 / periodUs;
}

// ---------- Public: one full measurement ----------
Reading takeReading() {
  Reading r = {0, 0, 0, 0, 0, 0};

  r.volts = readVoltageRMS();
  if (r.volts < MAINS_PRESENT_V) {
    return r;   // grid down: nothing else to measure
  }

  r.amps  = readCurrentRMS();
  r.realW = readRealPower();
  r.va    = r.volts * r.amps;
  r.pf    = (r.va > 0.5) ? min(r.realW / r.va, 1.0f) : 0;
  r.hz    = measureFrequency();
  return r;
}
