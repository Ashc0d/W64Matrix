#include "clock_sync.h"

#include <WiFi.h>
#include <stdlib.h>
#include <time.h>

static const unsigned long WIFI_CONNECT_TIMEOUT_MS = 15000UL;
static const unsigned long WIFI_RETRY_INTERVAL_MS = 30000UL;
static const unsigned long NTP_SYNC_INTERVAL_MS = 3600000UL;
static const unsigned long NTP_WAIT_TIMEOUT_MS = 15000UL;
static const time_t TIME_IS_SET_THRESHOLD = 8 * 3600 * 2;
static const char *TIMEZONE = "IST-5:30";

static const char *g_ssid = nullptr;
static const char *g_password = nullptr;
static const char *g_ntpServer1 = "pool.ntp.org";
static const char *g_ntpServer2 = "time.nist.gov";

static bool g_started = false;
static ClockSyncStatus g_status = CLOCK_SYNC_IDLE;
static unsigned long g_wifiAttemptStartedMs = 0;
static unsigned long g_ntpAttemptStartedMs = 0;
static unsigned long g_lastRetryMs = 0;
static unsigned long g_lastSuccessfulSyncMs = 0;

static const char *wifiStatusName(uint8_t status) {
  switch (status) {
    case WL_NO_SHIELD: return "NO_SHIELD";
    case WL_IDLE_STATUS: return "IDLE";
    case WL_NO_SSID_AVAIL: return "NO_SSID_AVAIL";
    case WL_SCAN_COMPLETED: return "SCAN_COMPLETED";
    case WL_CONNECTED: return "CONNECTED";
    case WL_CONNECT_FAILED: return "CONNECT_FAILED";
    case WL_CONNECTION_LOST: return "CONNECTION_LOST";
    case WL_DISCONNECTED: return "DISCONNECTED";
    default: return "UNKNOWN";
  }
}

static bool isWiFiConnected() {
  return WiFi.status() == WL_CONNECTED;
}

static void startWiFiConnect() {
  if (!g_ssid || !g_password) {
    Serial.println("[clock] WiFi credentials not set");
    g_status = CLOCK_SYNC_WIFI_FAILED;
    g_lastRetryMs = millis();
    return;
  }

  g_wifiAttemptStartedMs = millis();
  g_status = CLOCK_SYNC_WIFI_CONNECTING;
  Serial.print("[clock] WiFi connect attempt to SSID: ");
  Serial.println(g_ssid);
  Serial.print("[clock] WiFi status before connect: ");
  Serial.println(wifiStatusName(WiFi.status()));

  WiFi.begin(g_ssid, g_password);
}

static void startNtpSync() {
  g_ntpAttemptStartedMs = millis();
  g_status = CLOCK_SYNC_NTP_WAITING;
  Serial.print("[clock] Starting NTP sync with ");
  Serial.print(g_ntpServer1);
  Serial.print(" / ");
  Serial.println(g_ntpServer2);
  NTP.begin(g_ntpServer1, g_ntpServer2);
}

static void markSynced() {
  g_lastSuccessfulSyncMs = millis();
  g_status = CLOCK_SYNC_SYNCED;

  time_t now = time(nullptr);
  struct tm timeInfo;
  localtime_r(&now, &timeInfo);

  Serial.print("[clock] Clock synced to ");
  Serial.print(timeInfo.tm_year + 1900);
  Serial.print("-");
  Serial.print(timeInfo.tm_mon + 1);
  Serial.print("-");
  Serial.print(timeInfo.tm_mday);
  Serial.print(" ");
  Serial.print(timeInfo.tm_hour);
  Serial.print(":");
  if (timeInfo.tm_min < 10) {
    Serial.print("0");
  }
  Serial.print(timeInfo.tm_min);
  Serial.print(":");
  if (timeInfo.tm_sec < 10) {
    Serial.print("0");
  }
  Serial.println(timeInfo.tm_sec);
}

bool clockSyncBegin(const char *ssid, const char *password, const char *ntpServer1, const char *ntpServer2) {
  g_ssid = ssid;
  g_password = password;
  g_ntpServer1 = ntpServer1;
  g_ntpServer2 = ntpServer2;
  g_started = true;

  setenv("TZ", TIMEZONE, 1);
  tzset();

  Serial.print("[clock] TZ set to ");
  Serial.println(TIMEZONE);

  WiFi.mode(WIFI_STA);
  startWiFiConnect();
  return clockSyncIsTimeSet();
}

void clockSyncLoop() {
  if (!g_started) {
    return;
  }

  unsigned long now = millis();

  if (g_status == CLOCK_SYNC_WIFI_CONNECTING) {
    if (isWiFiConnected()) {
      Serial.print("[clock] WiFi connected, IP=");
      Serial.println(WiFi.localIP());
      startNtpSync();
      return;
    }

    if ((now - g_wifiAttemptStartedMs) >= WIFI_CONNECT_TIMEOUT_MS) {
      Serial.print("[clock] WiFi connect timed out, status=");
      Serial.println(wifiStatusName(WiFi.status()));
      g_status = CLOCK_SYNC_WIFI_FAILED;
      g_lastRetryMs = now;
    }
    return;
  }

  if (g_status == CLOCK_SYNC_NTP_WAITING) {
    if (NTP.waitSet(1) && clockSyncIsTimeSet()) {
      markSynced();
      return;
    }

    if ((now - g_ntpAttemptStartedMs) >= NTP_WAIT_TIMEOUT_MS) {
      Serial.println("[clock] NTP wait timed out");
      g_status = CLOCK_SYNC_NTP_FAILED;
      g_lastRetryMs = now;
    }
    return;
  }

  if (g_status == CLOCK_SYNC_WIFI_FAILED || g_status == CLOCK_SYNC_NTP_FAILED) {
    if ((now - g_lastRetryMs) >= WIFI_RETRY_INTERVAL_MS) {
      Serial.println("[clock] Retrying clock sync");
      if (isWiFiConnected()) {
        startNtpSync();
      } else {
        startWiFiConnect();
      }
    }
    return;
  }

  if (g_status == CLOCK_SYNC_SYNCED && (now - g_lastSuccessfulSyncMs) >= NTP_SYNC_INTERVAL_MS) {
    Serial.println("[clock] Hourly resync due");
    if (isWiFiConnected()) {
      startNtpSync();
    } else {
      startWiFiConnect();
    }
  }
}

bool clockSyncIsTimeSet() {
  return time(nullptr) >= TIME_IS_SET_THRESHOLD;
}

bool clockSyncFormatTime(char *out, size_t outSize) {
  if (!out || outSize < 6) {
    return false;
  }

  if (!clockSyncIsTimeSet()) {
    out[0] = '-';
    out[1] = '-';
    out[2] = ':';
    out[3] = '-';
    out[4] = '-';
    out[5] = '\0';
    return false;
  }

  time_t now = time(nullptr);
  struct tm timeInfo;
  localtime_r(&now, &timeInfo);

  snprintf(out, outSize, "%02d:%02d", timeInfo.tm_hour, timeInfo.tm_min);
  return true;
}

ClockSyncStatus clockSyncStatus() {
  return g_status;
}

const char *clockSyncStatusText() {
  switch (g_status) {
    case CLOCK_SYNC_IDLE: return "BOOT";
    case CLOCK_SYNC_WIFI_CONNECTING: return "WIFI";
    case CLOCK_SYNC_WIFI_FAILED: return "WIFI ERR";
    case CLOCK_SYNC_NTP_WAITING: return "NTP";
    case CLOCK_SYNC_NTP_FAILED: return "NTP ERR";
    case CLOCK_SYNC_SYNCED: return "TIME OK";
    default: return "UNKNOWN";
  }
}
