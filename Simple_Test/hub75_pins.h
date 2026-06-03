#ifndef HUB75_PINS_H
#define HUB75_PINS_H

// Raspberry Pi Pico W GPIO mapping for the Waveshare 64x64 HUB75 panel.
// THESE PINS MATCH THE WORKING CIRCUITPYTHON DEMO
// Based on: RGB-Matrix-P3-64x64-Demo\Pico\CircuitPython\main.py

// Address Lines (A, B, C, D, E)
#define HUB75_A 10
#define HUB75_B 16
#define HUB75_C 18
#define HUB75_D 20
#define HUB75_E 22

// Control Signals
#define HUB75_CLK 11  // Clock
#define HUB75_LAT 12  // Latch
#define HUB75_OE  13  // Output Enable

// RGB Data Lines (R1, G1, B1, R2, G2, B2)
#define HUB75_R1 2
#define HUB75_G1 3
#define HUB75_B1 4
#define HUB75_R2 5
#define HUB75_G2 8
#define HUB75_B2 9

static uint8_t HUB75_RGB_PINS[] = {
  HUB75_R1, HUB75_G1, HUB75_B1, HUB75_R2, HUB75_G2, HUB75_B2
};

#endif
