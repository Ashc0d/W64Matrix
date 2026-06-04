#ifndef MATRIX_DISPLAY_H
#define MATRIX_DISPLAY_H

#include <Arduino.h>

const int MATRIX_WIDTH = 64;
const int MATRIX_HEIGHT = 64;

const uint8_t MATRIX_BLACK = 0;
const uint8_t MATRIX_RED = 1;
const uint8_t MATRIX_GREEN = 2;
const uint8_t MATRIX_YELLOW = 3;
const uint8_t MATRIX_BLUE = 4;
const uint8_t MATRIX_MAGENTA = 5;
const uint8_t MATRIX_CYAN = 6;
const uint8_t MATRIX_WHITE = 7;

struct Region {
  int x;
  int y;
  int w;
  int h;
};

void initPanel();
void clearScreen();
void drawPixel(int x, int y, uint8_t color);
void fillRect(int x, int y, int w, int h, uint8_t color);
void drawRect(int x, int y, int w, int h, uint8_t color);
void drawLine(int x0, int y0, int x1, int y1, uint8_t color);
void drawText(int x, int y, const char *text, uint8_t color);
void drawTextInRegion(Region region, const char *text, uint8_t color);
void refreshPanel();

#endif
