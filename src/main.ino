#include "matrix_display.h"
#include "clock_sync.h"

const Region CLOCK_REGION = {0, 0, 36, 9};
const Region STATUS_REGION = {0, 12, 64, 9};
const Region SYNC_REGION = {0, 31, 64, 9};
const Region TEXT_REGION = {0, 52, 64, 11};

char clockText[6] = "00:00";

const char *WIFI_SSID = "";
const char *WIFI_PASSWORD = "";

void updateClockText() {
  clockSyncFormatTime(clockText, sizeof(clockText));
}

void drawDashboard() {
  clearScreen();

  drawRect(CLOCK_REGION.x, CLOCK_REGION.y, CLOCK_REGION.w, CLOCK_REGION.h, MATRIX_BLUE);
  drawTextInRegion(CLOCK_REGION, clockText, MATRIX_WHITE);

  drawTextInRegion(STATUS_REGION, "SYS ONLINE", MATRIX_GREEN);
  drawTextInRegion(SYNC_REGION, clockSyncStatusText(), clockSyncIsTimeSet() ? MATRIX_CYAN : MATRIX_YELLOW);

  drawRect(TEXT_REGION.x, TEXT_REGION.y, TEXT_REGION.w, TEXT_REGION.h, MATRIX_RED);
  drawTextInRegion(TEXT_REGION, "TEXT AREA", MATRIX_YELLOW);
}

void setup() {
  // Initialize serial communication at 115200 baud
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== W64Matrix dashboard demo ===");
  
  // POWER SEQUENCING FIX (Option 1):
  // When both Pico W and matrix are powered simultaneously, power surges from the matrix
  // can cause noise on the Pico W's 3.3V rail, interfering with GPIO initialization.
  // This additional delay allows the matrix power to stabilize before GPIO operations begin.
  // Without this delay, the system may not initialize properly or produce serial output.
  Serial.println("[setup] Waiting for matrix power to stabilize...");
  delay(1000);
  Serial.println("[setup] Power stabilization complete, initializing GPIO...");
  
  initPanel();
  clockSyncBegin(WIFI_SSID, WIFI_PASSWORD);
  drawDashboard();
}

void loop() {
  static unsigned long lastDraw = 0;

  clockSyncLoop();

  if (millis() - lastDraw >= 250) {
    lastDraw = millis();
    updateClockText();
    drawDashboard();
  }

  refreshPanel();
}
