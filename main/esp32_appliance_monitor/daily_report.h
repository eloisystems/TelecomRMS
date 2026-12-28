#pragma once
// ============================================================
//  daily_report.h - CSV logging and daily Excel-ready reports
//  Each day gets its own CSV file. Excel opens it directly.
// ============================================================
#include <Arduino.h>

struct LogRow {
  float volts;
  float hz;
  float amps;
  float realW;
  float va;
  float pf;
  float kWh;
  float tempC;
  float humPct;
  float pressHpa;
  bool  relayOn;
};

void reportBegin();                             // mount file system (setup)
void reportAppend(const LogRow& row);           // add one row to today's file
void reportCheckDailySend();                    // call from loop(); sends 23:50-23:59
bool reportSendTodayTo(const String& chatId);   // used by the /report command
