// ============================================================
//  daily_report.cpp - CSV logging and daily report sending
// ============================================================
#include "daily_report.h"
#include <LittleFS.h>
#include <Preferences.h>
#include <time.h>
#include "config.h"
#include "wifi_telegram.h"

// Returns true only when the clock has been set by NTP
static bool getClock(struct tm& t) {
  return getLocalTime(&t, 2000) && (t.tm_year + 1900) >= 2024;
}

// "/log_2026-12-14.csv" for the given date
static void todayPath(char* out, size_t size, const struct tm& t) {
  char day[11];
  strftime(day, sizeof day, "%Y-%m-%d", &t);
  snprintf(out, size, "/log_%s.csv", day);
}

// ---------- Setup ----------
void reportBegin() {
  if (!LittleFS.begin(true)) {   // true = format on first use
    Serial.println("LittleFS mount failed");
  }
}

// ---------- Logging ----------
void reportAppend(const LogRow& r) {
  struct tm t;
  if (!getClock(t)) return;      // no valid time yet, skip

  char path[32];
  todayPath(path, sizeof path, t);
  bool isNew = !LittleFS.exists(path);

  File f = LittleFS.open(path, FILE_APPEND);
  if (!f) return;

  if (isNew) {
    f.println("Time,Volts,Hz,Amps,Real_W,VA,PF,Energy_kWh,Temp_C,Humidity_pct,Pressure_hPa,Relay");
  }

  char ts[20];
  strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", &t);
  f.printf("%s,%.1f,%.2f,%.2f,%.1f,%.1f,%.2f,%.3f,%.1f,%.1f,%.1f,%s\n",
           ts, r.volts, r.hz, r.amps, r.realW, r.va, r.pf, r.kWh,
           r.tempC, r.humPct, r.pressHpa, r.relayOn ? "ON" : "OFF");
  f.close();
}

// ---------- "Already sent today?" memory ----------
static bool alreadySentFor(const char* day) {
  Preferences p;
  p.begin("report", true);
  String last = p.getString("sent", "");
  p.end();
  return last == day;
}

static void markSent(const char* day) {
  Preferences p;
  p.begin("report", false);
  p.putString("sent", day);
  p.end();
}

// ---------- Automatic daily send (23:50 to 23:59) ----------
void reportCheckDailySend() {
  static unsigned long lastTry = 0;

  struct tm t;
  if (!getClock(t)) return;
  if (t.tm_hour != REPORT_HOUR || t.tm_min < REPORT_MINUTE) return;   // outside window
  if (!networkConnected()) return;

  // Retry at most once a minute inside the window
  if (lastTry != 0 && millis() - lastTry < 60000UL) return;
  lastTry = millis();

  char day[11];
  strftime(day, sizeof day, "%Y-%m-%d", &t);
  if (alreadySentFor(day)) return;

  char path[32];
  todayPath(path, sizeof path, t);
  if (!LittleFS.exists(path)) return;   // nothing logged today

  String caption = String("Daily report ") + day;
  if (telegramSendFileToAll(path, caption)) {
    markSent(day);
    Serial.println("Daily report sent");
  } else {
    Serial.println("Daily report failed, will retry");
  }
}

// ---------- /report command ----------
bool reportSendTodayTo(const String& chatId) {
  struct tm t;
  if (!getClock(t)) return false;

  char path[32];
  todayPath(path, sizeof path, t);
  if (!LittleFS.exists(path)) return false;

  return telegramSendFile(chatId, path, "Report for today");
}
