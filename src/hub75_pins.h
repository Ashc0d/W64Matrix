// ============================================================================
// HUB75 MATRIX PIN CONFIGURATION - WAVESHARE RGB-MATRIX-P-64x64
// ============================================================================
// IMPORTANT: Pin assignments MUST match the Waveshare manufacturer's documentation.
// Using incorrect pins will cause the matrix to not display properly or fail silently.
// See: https://www.waveshare.com/wiki/RGB-Matrix-P-64x64
// ============================================================================

#ifndef HUB75_PINS_H
#define HUB75_PINS_H

// ============================================================================
// PICO W PIN ASSIGNMENTS (from Waveshare RGB-Matrix-P-64x64 documentation)
// ============================================================================
// These pin assignments are specific to the Waveshare configuration.
// Using different pins requires updating this file according to your wiring.

// Row Address Pins (multiplexer selection: selects which row pair is active)
#define HUB75_A   6   // Row address bit 0
#define HUB75_B   7   // Row address bit 1
#define HUB75_C   8   // Row address bit 2
#define HUB75_D   9   // Row address bit 3
#define HUB75_E   10  // Row address bit 4

// Control Pins
#define HUB75_CLK 11  // Clock - shifts data into shift registers
#define HUB75_LAT 12  // Latch - transfers shift register data to output
#define HUB75_OE  13  // Output Enable - controls when pixels are displayed

// Color Data Pins (6-bit RGB: 2 bits each for R, G, B on two rows)
// Top half of matrix (Row 0-31)
#define HUB75_R1  0   // Red channel, top half
#define HUB75_G1  1   // Green channel, top half
#define HUB75_B1  2   // Blue channel, top half

// Bottom half of matrix (Row 32-63)
#define HUB75_R2  3   // Red channel, bottom half
#define HUB75_G2  4   // Green channel, bottom half
#define HUB75_B2  5   // Blue channel, bottom half

// ============================================================================
// TROUBLESHOOTING PIN ISSUES
// ============================================================================
// If the matrix does not display correctly:
// 1. Verify these pins match the Waveshare documentation for your specific board
// 2. Check physical wiring matches the HUB75 connector pinout
// 3. Ensure no pin conflicts with other components (USB, power, LEDs, etc.)
// 4. Test with a known working pinout first
// 5. If changing pins, update ALL defines above to match your wiring
// ============================================================================

static uint8_t HUB75_RGB_PINS[] = {
  HUB75_R1,
  HUB75_G1,
  HUB75_B1,
  HUB75_R2,
  HUB75_G2,
  HUB75_B2
};

#endif
