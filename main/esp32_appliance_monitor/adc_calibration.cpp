// ============================================================
//  adc_calibration.cpp - ADC measurements with zero-reading gates
//
//  Each window captures voltage and current in the same loop, removes
//  each signal's DC offset (its mean), then computes RMS and real power
//  from the AC part only. Readings are forced to zero when no mains is
//  present or the current is below the noise deadband.
// ============================================================
#include "adc_calibration.h"

static int voltageBuf[SAMPLES];
static int currentBuf[SAMPLES];

// ---------- Setup ----------
void adcInit() {
  analogReadResolution(12);
}

// ---------- Capture V and I samples together ----------
static void captureBoth() {
  for (int i = 0; i < SAMPLES; i++) {
    voltageBuf[i] = analogRead(VOLTAGE_PIN);
    currentBuf[i] = analogRead(CURRENT_PIN);
    delayMicroseconds(150);
  }
}

// ---------- Frequency (zero crossings with hysteresis) ----------
// Uses its own longer window, timestamps each upward crossing and
// averages the period over several cycles.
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

  if (edges < 2) return 0;   // no usable waveform
  float periodUs = (float)(lastEdgeUs - firstEdgeUs) / (edges - 1);
  return 1000000.0 / periodUs;
}

// ---------- Public: one complete measurement ----------
Reading takeReading() {
  Reading r = {0, 0, 0, 0, 0, 0};

  captureBoth();

  // Mean of each window = DC offset (ZMPT bias, ACS712 offset). Remove it.
  double vMean = 0, iMean = 0;
  for (int i = 0; i < SAMPLES; i++) {
    vMean += voltageBuf[i];
    iMean += currentBuf[i];
  }
  vMean /= SAMPLES;
  iMean /= SAMPLES;

  // RMS and real power of the AC part only
  double vSq = 0, iSq = 0, pSum = 0;
  for (int i = 0; i < SAMPLES; i++) {
    double dv = voltageBuf[i] - vMean;
    double di = currentBuf[i] - iMean;
    vSq += dv * dv;
    iSq += di * di;
    pSum += dv * di;
  }

  // ADC counts -> volts at the ACS712 output -> amps
  float countToSensorV = (ADC_VREF / 4095.0) / DIVIDER_RATIO;

  float volts = sqrt(vSq / SAMPLES) * ZMPT_CALIBRATION_FACTOR;

  // Gate 1: no mains means everything is zero
  if (volts < MAINS_PRESENT_V) {
    return r;
  }

  float amps  = sqrt(iSq / SAMPLES) * countToSensorV / ACS712_SENSITIVITY;
  float watts = (pSum / SAMPLES) * ZMPT_CALIBRATION_FACTOR
                * countToSensorV / ACS712_SENSITIVITY;

  r.volts = volts;

  // Gate 2: tiny current noise is zero
  if (amps < I_DEADBAND) {
    r.amps  = 0;
    r.realW = 0;
  } else {
    r.amps  = amps;
    r.realW = watts;
  }

  r.va = r.volts * r.amps;
  r.pf = (r.va > 0.5) ? min(r.realW / r.va, 1.0f) : 0;
  r.hz = measureFrequency();
  return r;
}