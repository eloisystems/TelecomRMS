// ============================================================
//  wifi_telegram.cpp - WiFi and Telegram implementation
// ============================================================
#include "wifi_telegram.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include "secrets.h"
#include <LittleFS.h>
#include <time.h>
#include "config.h"

static WiFiClientSecure secured_client;
static UniversalTelegramBot bot(BOT_TOKEN, secured_client);

static unsigned long lastBotCheck = 0;
static const unsigned long BOT_CHECK_INTERVAL = 2000;
static const unsigned long WIFI_CONNECT_TIMEOUT_MS = 20000;

String networkIP() {
  if (!networkConnected()) return "not connected";
  return WiFi.localIP().toString();
}

// ---------- WiFi ----------
void networkBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Connected, IP: ");
    Serial.println(WiFi.localIP());
    configTime(GMT_OFFSET_SEC, DST_OFFSET_SEC, "pool.ntp.org", "time.google.com");
    secured_client.setInsecure();   // hobby-grade TLS shortcut for Telegram
    telegramNotify("Appliance monitor is online.");
  } else {
    Serial.println("WiFi not connected yet; will keep retrying.");
  }
}

bool networkConnected() {
  return WiFi.status() == WL_CONNECTED;
}

// ---------- Send ----------
/*void telegramNotify(const String& text) {
  if (!networkConnected()) return;
  bot.sendMessage(AUTHORIZED_CHAT_ID, text, "");
}
*/

void telegramNotify(const String& text) {
  if (!networkConnected()) return;
  for (int i = 0; i < MAX_AUTHORIZED_USERS; i++) {
    if (AUTHORIZED_CHAT_IDS[i].length() > 0) {
      bot.sendMessage(AUTHORIZED_CHAT_IDS[i], text, "");
    }
  }
}

// True if the chat ID is in the authorized list
static bool isAuthorized(const String& chat_id) {
  if (chat_id.length() == 0) return false;
  for (int i = 0; i < MAX_AUTHORIZED_USERS; i++) {
    if (AUTHORIZED_CHAT_IDS[i].length() > 0 &&
        chat_id == AUTHORIZED_CHAT_IDS[i]) {
      return true;
    }
  }
  return false;
}

// ---------- Commands ----------
static void handleMessages(int count, const BotCallbacks& cb) {
  for (int i = 0; i < count; i++) {
    String chat_id = bot.messages[i].chat_id;
    String text    = bot.messages[i].text;
    bool authorized = isAuthorized(chat_id);

    if (text == "/status") {
      bot.sendMessage(chat_id, cb.statusText(), "");

    } else if (text == "/energy") {
      bot.sendMessage(chat_id, cb.energyText(), "");

    } else if (text == "/on" || text == "/off") {
      if (!authorized) {
        bot.sendMessage(chat_id, "Not authorized to control the relay.", "");
        continue;
      }
      bool state = cb.setRelay(text == "/on");
      bot.sendMessage(chat_id, state ? "Relay turned ON" : "Relay turned OFF", "");

    } else if (text == "/resetenergy") {
      if (!authorized) {
        bot.sendMessage(chat_id, "Not authorized.", "");
        continue;
      }
      cb.resetEnergy();
      bot.sendMessage(chat_id, "Energy counter reset to 0", "");

    } else if (text == "/report") {
      if (!authorized) {
        bot.sendMessage(chat_id, "Not authorized.", "");
        continue;
      }
      if (!cb.sendReport(chat_id)) {
      bot.sendMessage(chat_id, "No report for today yet, or the send failed.", "");
      }

    } else if (text == "/start") {
      bot.sendMessage(chat_id,
        "Commands: /status, /energy, /on, /off, /resetenergy", "");
    }
  }
}

// Uploads a file to one chat using Telegram's sendDocument (multipart upload)
bool telegramSendFile(const String& chatId, const char* path, const String& caption) {
  if (!networkConnected()) return false;
  File f = LittleFS.open(path, "r");
  if (!f) return false;

  String name = String(path);
  if (name.startsWith("/")) name = name.substring(1);

  const String boundary = "ESP32Boundary7MA4YWxkTrZu0gW";
  String head =
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n" + chatId + "\r\n"
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"caption\"\r\n\r\n" + caption + "\r\n"
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"document\"; filename=\"" + name + "\"\r\n"
    "Content-Type: text/csv\r\n\r\n";
  String tail = "\r\n--" + boundary + "--\r\n";
  size_t length = head.length() + f.size() + tail.length();

  WiFiClientSecure client;
  client.setInsecure();
  if (!client.connect("api.telegram.org", 443)) {
    f.close();
    return false;
  }

  client.print("POST /bot" + String(BOT_TOKEN) + "/sendDocument HTTP/1.1\r\n");
  client.print("Host: api.telegram.org\r\n");
  client.print("Content-Type: multipart/form-data; boundary=" + boundary + "\r\n");
  client.print("Content-Length: " + String(length) + "\r\n");
  client.print("Connection: close\r\n\r\n");
  client.print(head);

  uint8_t buf[512];
  while (f.available()) {
    size_t n = f.read(buf, sizeof(buf));
    client.write(buf, n);
  }
  client.print(tail);
  f.close();

  String statusLine = client.readStringUntil('\n');
  client.stop();
  return statusLine.indexOf(" 200 ") >= 0;
}

// Sends the file to every authorized chat ID
bool telegramSendFileToAll(const char* path, const String& caption) {
  int sent = 0;
  bool allOk = true;
  for (int i = 0; i < MAX_AUTHORIZED_USERS; i++) {
    if (AUTHORIZED_CHAT_IDS[i].length() == 0) continue;
    sent++;
    if (!telegramSendFile(AUTHORIZED_CHAT_IDS[i], path, caption)) allOk = false;
  }
  return sent > 0 && allOk;
}

void telegramPoll(const BotCallbacks& cb) {
  if (!networkConnected()) return;
  if (millis() - lastBotCheck < BOT_CHECK_INTERVAL) return;

  int count = bot.getUpdates(bot.last_message_received + 1);
  while (count) {
    handleMessages(count, cb);
    count = bot.getUpdates(bot.last_message_received + 1);
  }
  lastBotCheck = millis();
}
