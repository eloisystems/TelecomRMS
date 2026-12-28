#pragma once
// ============================================================
//  adc_calibration.h - all sensor measurement lives here
//  Public API: adcInit() once in setup, takeReading() anytime.
// ============================================================
#include <Arduino.h>
#include "config.h"

void adcInit();

// Takes one complete measurement (about 0.7 s).
// Returns zeros for V, A, W, VA, PF and Hz when no mains is present.
Reading takeReading();
