#include "matrix_display.h"

const Region CLOCK_REGION = {0, 0, 36, 9};
const Region STATUS_REGION = {0, 12, 64, 9};
const Region TEXT_REGION = {0, 52, 64, 11};

char clockText[6] = "00:00";

void updateClockText() {
  unsigned long totalSeconds = millis() / 1000;
  int minutes = (totalSeconds / 60) % 60;
  int hours = (totalSeconds / 3600) % 24;

  clockText[0] = '0' + (hours / 10);
  clockText[1] = '0' + (hours % 10);
  clockText[2] = ':';
  clockText[3] = '0' + (minutes / 10);
  clockText[4] = '0' + (minutes % 10);
  clockText[5] = '\0';
}

void drawDashboard() {
  clearScreen();

  drawRect(CLOCK_REGION.x, CLOCK_REGION.y, CLOCK_REGION.w, CLOCK_REGION.h, MATRIX_BLUE);
  drawTextInRegion(CLOCK_REGION, clockText, MATRIX_WHITE);

  drawTextInRegion(STATUS_REGION, "SYS ONLINE", MATRIX_GREEN);

  drawRect(TEXT_REGION.x, TEXT_REGION.y, TEXT_REGION.w, TEXT_REGION.h, MATRIX_RED);
  drawTextInRegion(TEXT_REGION, "TEXT AREA", MATRIX_YELLOW);
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== W64Matrix dashboard demo ===");
  initPanel();
  drawDashboard();
}

void loop() {
  static unsigned long lastDraw = 0;

  if (millis() - lastDraw >= 250) {
    lastDraw = millis();
    updateClockText();
    drawDashboard();
  }

  refreshPanel();
}
