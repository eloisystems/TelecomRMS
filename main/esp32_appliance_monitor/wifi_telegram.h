#pragma once
// ============================================================
//  wifi_telegram.h - WiFi connection and Telegram bot
//  This module knows nothing about sensors. The main sketch
//  passes in callbacks that produce the text and do the actions.
// ============================================================
#include <Arduino.h>

struct BotCallbacks {
  String (*statusText)();       // full text for /status
  String (*energyText)();       // text for /energy
  bool   (*setRelay)(bool on);  // turns relay on/off, returns new state
  void   (*resetEnergy)();      // zeroes the energy counter
  bool   (*sendReport)(const String& chatId);   // to send daily reports
};

String networkIP();   // returns the ESP32's current IP address as text
void networkBegin();                         // connect WiFi (call in setup)
bool networkConnected();                     // true when WiFi is up
void telegramNotify(const String& text);     // send to the authorized chat
void telegramPoll(const BotCallbacks& cb);   // call often from loop()
bool telegramSendFile(const String& chatId, const char* path, const String& caption);
bool telegramSendFileToAll(const char* path, const String& caption);
