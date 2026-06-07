#include "matrix_display.h"

#include "hardware/gpio.h"
#include "hub75_pins.h"

static uint8_t framebuffer[MATRIX_HEIGHT][MATRIX_WIDTH];

struct FontGlyph {
  char c;
  uint8_t columns[5];
};

static const FontGlyph FONT_5X7[] = {
  {' ', {0x00, 0x00, 0x00, 0x00, 0x00}},
  {'-', {0x08, 0x08, 0x08, 0x08, 0x08}},
  {'.', {0x00, 0x60, 0x60, 0x00, 0x00}},
  {'/', {0x20, 0x10, 0x08, 0x04, 0x02}},
  {':', {0x00, 0x36, 0x36, 0x00, 0x00}},
  {'0', {0x3E, 0x51, 0x49, 0x45, 0x3E}},
  {'1', {0x00, 0x42, 0x7F, 0x40, 0x00}},
  {'2', {0x42, 0x61, 0x51, 0x49, 0x46}},
  {'3', {0x21, 0x41, 0x45, 0x4B, 0x31}},
  {'4', {0x18, 0x14, 0x12, 0x7F, 0x10}},
  {'5', {0x27, 0x45, 0x45, 0x45, 0x39}},
  {'6', {0x3C, 0x4A, 0x49, 0x49, 0x30}},
  {'7', {0x01, 0x71, 0x09, 0x05, 0x03}},
  {'8', {0x36, 0x49, 0x49, 0x49, 0x36}},
  {'9', {0x06, 0x49, 0x49, 0x29, 0x1E}},
  {'A', {0x7E, 0x09, 0x09, 0x09, 0x7E}},
  {'B', {0x7F, 0x49, 0x49, 0x49, 0x36}},
  {'C', {0x3E, 0x41, 0x41, 0x41, 0x22}},
  {'D', {0x7F, 0x41, 0x41, 0x22, 0x1C}},
  {'E', {0x7F, 0x49, 0x49, 0x49, 0x41}},
  {'F', {0x7F, 0x09, 0x09, 0x09, 0x01}},
  {'G', {0x3E, 0x41, 0x49, 0x49, 0x7A}},
  {'H', {0x7F, 0x08, 0x08, 0x08, 0x7F}},
  {'I', {0x00, 0x41, 0x7F, 0x41, 0x00}},
  {'J', {0x20, 0x40, 0x41, 0x3F, 0x01}},
  {'K', {0x7F, 0x08, 0x14, 0x22, 0x41}},
  {'L', {0x7F, 0x40, 0x40, 0x40, 0x40}},
  {'M', {0x7F, 0x02, 0x0C, 0x02, 0x7F}},
  {'N', {0x7F, 0x04, 0x08, 0x10, 0x7F}},
  {'O', {0x3E, 0x41, 0x41, 0x41, 0x3E}},
  {'P', {0x7F, 0x09, 0x09, 0x09, 0x06}},
  {'Q', {0x3E, 0x41, 0x51, 0x21, 0x5E}},
  {'R', {0x7F, 0x09, 0x19, 0x29, 0x46}},
  {'S', {0x46, 0x49, 0x49, 0x49, 0x31}},
  {'T', {0x01, 0x01, 0x7F, 0x01, 0x01}},
  {'U', {0x3F, 0x40, 0x40, 0x40, 0x3F}},
  {'V', {0x1F, 0x20, 0x40, 0x20, 0x1F}},
  {'W', {0x3F, 0x40, 0x38, 0x40, 0x3F}},
  {'X', {0x63, 0x14, 0x08, 0x14, 0x63}},
  {'Y', {0x07, 0x08, 0x70, 0x08, 0x07}},
  {'Z', {0x61, 0x51, 0x49, 0x45, 0x43}},
};

static const uint8_t *findGlyph(char c) {
  if (c >= 'a' && c <= 'z') {
    c = c - 'a' + 'A';
  }

  for (size_t i = 0; i < sizeof(FONT_5X7) / sizeof(FONT_5X7[0]); i++) {
    if (FONT_5X7[i].c == c) {
      return FONT_5X7[i].columns;
    }
  }

  return FONT_5X7[0].columns;
}

static void initOutputPin(uint pin) {
  // GPIO INITIALIZATION HARDENING (Option 2):
  // When matrix power and Pico W power are applied simultaneously, GPIO hardware
  // can be in an unstable state. This function initializes each GPIO with settling
  // delays to ensure the hardware is fully ready before use.
  
  // Initialize the GPIO pin and configure as output
  gpio_init(pin);
  
  // SETTLING DELAY #1: Allow GPIO hardware to stabilize after init
  // Without this delay, the next GPIO operation may fail if hardware isn't ready
  delayMicroseconds(100);
  
  // Set pin direction to output
  gpio_set_dir(pin, GPIO_OUT);
  
  // SETTLING DELAY #2: Ensure GPIO direction change is complete before setting value
  // This prevents race conditions where the pin value is set before direction is applied
  delayMicroseconds(100);
  
  // Set pin to LOW (0) to establish a known initial state
  gpio_put(pin, 0);
}

static void setAddress(int row) {
  gpio_put(HUB75_A, (row & 0x01) ? 1 : 0);
  gpio_put(HUB75_B, (row & 0x02) ? 1 : 0);
  gpio_put(HUB75_C, (row & 0x04) ? 1 : 0);
  gpio_put(HUB75_D, (row & 0x08) ? 1 : 0);
  gpio_put(HUB75_E, (row & 0x10) ? 1 : 0);
}

static void writeColorPins(uint8_t topColor, uint8_t bottomColor) {
  gpio_put(HUB75_R1, (topColor & MATRIX_RED) ? 1 : 0);
  gpio_put(HUB75_G1, (topColor & MATRIX_GREEN) ? 1 : 0);
  gpio_put(HUB75_B1, (topColor & MATRIX_BLUE) ? 1 : 0);

  gpio_put(HUB75_R2, (bottomColor & MATRIX_RED) ? 1 : 0);
  gpio_put(HUB75_G2, (bottomColor & MATRIX_GREEN) ? 1 : 0);
  gpio_put(HUB75_B2, (bottomColor & MATRIX_BLUE) ? 1 : 0);
}

static void pulseClock() {
  gpio_put(HUB75_CLK, 1);
  delayMicroseconds(1);
  gpio_put(HUB75_CLK, 0);
}

static void pulseLatch() {
  gpio_put(HUB75_LAT, 1);
  delayMicroseconds(1);
  gpio_put(HUB75_LAT, 0);
}

void initPanel() {
  initOutputPin(HUB75_CLK);
  initOutputPin(HUB75_LAT);
  initOutputPin(HUB75_OE);

  initOutputPin(HUB75_A);
  initOutputPin(HUB75_B);
  initOutputPin(HUB75_C);
  initOutputPin(HUB75_D);
  initOutputPin(HUB75_E);

  initOutputPin(HUB75_R1);
  initOutputPin(HUB75_G1);
  initOutputPin(HUB75_B1);
  initOutputPin(HUB75_R2);
  initOutputPin(HUB75_G2);
  initOutputPin(HUB75_B2);

  gpio_put(HUB75_OE, 1);
  clearScreen();
}

void clearScreen() {
  fillRect(0, 0, MATRIX_WIDTH, MATRIX_HEIGHT, MATRIX_BLACK);
}

void drawPixel(int x, int y, uint8_t color) {
  if (x < 0 || x >= MATRIX_WIDTH || y < 0 || y >= MATRIX_HEIGHT) {
    return;
  }

  framebuffer[y][x] = color & 0x07;
}

void fillRect(int x, int y, int w, int h, uint8_t color) {
  for (int py = y; py < y + h; py++) {
    for (int px = x; px < x + w; px++) {
      drawPixel(px, py, color);
    }
  }
}

void drawRect(int x, int y, int w, int h, uint8_t color) {
  if (w <= 0 || h <= 0) {
    return;
  }

  for (int px = x; px < x + w; px++) {
    drawPixel(px, y, color);
    drawPixel(px, y + h - 1, color);
  }

  for (int py = y; py < y + h; py++) {
    drawPixel(x, py, color);
    drawPixel(x + w - 1, py, color);
  }
}

void drawLine(int x0, int y0, int x1, int y1, uint8_t color) {
  int dx = abs(x1 - x0);
  int sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0);
  int sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;

  while (true) {
    drawPixel(x0, y0, color);

    if (x0 == x1 && y0 == y1) {
      break;
    }

    int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void drawText(int x, int y, const char *text, uint8_t color) {
  int cursorX = x;

  while (*text) {
    const uint8_t *glyph = findGlyph(*text);

    for (int col = 0; col < 5; col++) {
      uint8_t columnBits = glyph[col];
      for (int row = 0; row < 7; row++) {
        if (columnBits & (1 << row)) {
          drawPixel(cursorX + col, y + row, color);
        }
      }
    }

    cursorX += 6;
    text++;
  }
}

void drawTextInRegion(Region region, const char *text, uint8_t color) {
  int textX = region.x + 1;
  int textY = region.y + ((region.h - 7) / 2);

  if (textY < region.y) {
    textY = region.y;
  }

  drawText(textX, textY, text, color);
}

void refreshPanel() {
  for (int row = 0; row < 32; row++) {
    gpio_put(HUB75_OE, 1);
    setAddress(row);

    for (int col = 0; col < MATRIX_WIDTH; col++) {
      writeColorPins(framebuffer[row][col], framebuffer[row + 32][col]);
      pulseClock();
    }

    pulseLatch();
    gpio_put(HUB75_OE, 0);
    delayMicroseconds(100);
  }
}
