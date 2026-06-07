#ifndef CLOCK_SYNC_H
#define CLOCK_SYNC_H

#include <Arduino.h>

enum ClockSyncStatus {
  CLOCK_SYNC_IDLE,
  CLOCK_SYNC_WIFI_CONNECTING,
  CLOCK_SYNC_WIFI_FAILED,
  CLOCK_SYNC_NTP_WAITING,
  CLOCK_SYNC_NTP_FAILED,
  CLOCK_SYNC_SYNCED
};

bool clockSyncBegin(const char *ssid, const char *password, const char *ntpServer1 = "pool.ntp.org", const char *ntpServer2 = "time.nist.gov");
void clockSyncLoop();
bool clockSyncIsTimeSet();
bool clockSyncFormatTime(char *out, size_t outSize);
ClockSyncStatus clockSyncStatus();
const char *clockSyncStatusText();

#endif
