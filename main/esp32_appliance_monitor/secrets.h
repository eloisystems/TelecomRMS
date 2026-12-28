#pragma once
// ============================================================
//  secrets.h - PRIVATE. Do not share or upload this file.
// ============================================================

const char* WIFI_SSID     = "4G-MIFI-DD2D";
const char* WIFI_PASSWORD = "444....";
const char* BOT_TOKEN     = "89565497:.....";

// Only this chat can run /on, /off and /resetenergy.
// Get your ID by messaging @userinfobot on Telegram.
const int MAX_AUTHORIZED_USERS = 10;
const String AUTHORIZED_CHAT_IDS[MAX_AUTHORIZED_USERS] = {
  "591234567890",     // @User 1 (you)
  "62345678908"     // @ User 2
  // "...",        // user 3 to 10
};
