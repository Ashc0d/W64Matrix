// Ultra-simple LED matrix test - bypass the library entirely
// This will help us verify basic GPIO functionality

#include "hub75_pins.h"
#include "hardware/gpio.h"

void setup() {
  Serial.begin(115200);
  delay(500);
  
  Serial.println("\n=== Simple GPIO Test ===");
  
  // Initialize all pins as outputs
  gpio_init(HUB75_CLK);
  gpio_set_dir(HUB75_CLK, GPIO_OUT);
  
  gpio_init(HUB75_LAT);
  gpio_set_dir(HUB75_LAT, GPIO_OUT);
  
  gpio_init(HUB75_OE);
  gpio_set_dir(HUB75_OE, GPIO_OUT);
  
  // Address pins
  gpio_init(HUB75_A);
  gpio_set_dir(HUB75_A, GPIO_OUT);
  gpio_init(HUB75_B);
  gpio_set_dir(HUB75_B, GPIO_OUT);
  gpio_init(HUB75_C);
  gpio_set_dir(HUB75_C, GPIO_OUT);
  gpio_init(HUB75_D);
  gpio_set_dir(HUB75_D, GPIO_OUT);
  gpio_init(HUB75_E);
  gpio_set_dir(HUB75_E, GPIO_OUT);
  
  // RGB pins
  gpio_init(HUB75_R1);
  gpio_set_dir(HUB75_R1, GPIO_OUT);
  gpio_init(HUB75_G1);
  gpio_set_dir(HUB75_G1, GPIO_OUT);
  gpio_init(HUB75_B1);
  gpio_set_dir(HUB75_B1, GPIO_OUT);
  gpio_init(HUB75_R2);
  gpio_set_dir(HUB75_R2, GPIO_OUT);
  gpio_init(HUB75_G2);
  gpio_set_dir(HUB75_G2, GPIO_OUT);
  gpio_init(HUB75_B2);
  gpio_set_dir(HUB75_B2, GPIO_OUT);
  
  Serial.println("All pins initialized");
  
  // Set initial states
  gpio_put(HUB75_OE, 1);  // Disable output initially
  gpio_put(HUB75_LAT, 0);
  gpio_put(HUB75_CLK, 0);
  
  // Set all address lines to 0
  gpio_put(HUB75_A, 0);
  gpio_put(HUB75_B, 0);
  gpio_put(HUB75_C, 0);
  gpio_put(HUB75_D, 0);
  gpio_put(HUB75_E, 0);
  
  // Turn off all RGB
  gpio_put(HUB75_R1, 0);
  gpio_put(HUB75_G1, 0);
  gpio_put(HUB75_B1, 0);
  gpio_put(HUB75_R2, 0);
  gpio_put(HUB75_G2, 0);
  gpio_put(HUB75_B2, 0);
  
  Serial.println("Testing: Turn on all RED LEDs");
  
  // Turn on all RED pixels on upper half
  gpio_put(HUB75_R1, 1);
  gpio_put(HUB75_R2, 1);
  
  // Clock in 64 pixels worth of data
  for(int i = 0; i < 64; i++) {
    gpio_put(HUB75_CLK, 1);
    delayMicroseconds(1);
    gpio_put(HUB75_CLK, 0);
    delayMicroseconds(1);
  }
  
  // Latch the data
  gpio_put(HUB75_LAT, 1);
  delayMicroseconds(1);
  gpio_put(HUB75_LAT, 0);
  
  // Enable output
  gpio_put(HUB75_OE, 0);
  
  Serial.println("Red should be ON now!");
  Serial.println("If you see nothing, check:");
  Serial.println("1. Power supply to matrix (5V/4A)");
  Serial.println("2. GND connection between Pico and matrix");
  Serial.println("3. All 14 wire connections");
  Serial.println("4. Matrix power switch (if present)");
}

void displayColor(bool r1, bool g1, bool b1, bool r2, bool g2, bool b2) {
  for(int row = 0; row < 32; row++) {
    gpio_put(HUB75_OE, 1);  // Disable output
    
    // Set row address
    gpio_put(HUB75_A, (row & 0x01) ? 1 : 0);
    gpio_put(HUB75_B, (row & 0x02) ? 1 : 0);
    gpio_put(HUB75_C, (row & 0x04) ? 1 : 0);
    gpio_put(HUB75_D, (row & 0x08) ? 1 : 0);
    gpio_put(HUB75_E, (row & 0x10) ? 1 : 0);
    
    // Set color data
    gpio_put(HUB75_R1, r1);
    gpio_put(HUB75_G1, g1);
    gpio_put(HUB75_B1, b1);
    gpio_put(HUB75_R2, r2);
    gpio_put(HUB75_G2, g2);
    gpio_put(HUB75_B2, b2);
    
    // Clock in 64 pixels (DELAYS ADDED)
    for(int i = 0; i < 64; i++) {
      gpio_put(HUB75_CLK, 1);
      delayMicroseconds(1); // Give the matrix time to see the HIGH
      gpio_put(HUB75_CLK, 0);
      delayMicroseconds(1); // Give the matrix time to see the LOW
    }
    
    // Latch (DELAYS ADDED)
    gpio_put(HUB75_LAT, 1);
    delayMicroseconds(1);
    gpio_put(HUB75_LAT, 0);
    
    // Enable output
    gpio_put(HUB75_OE, 0);
    
    delayMicroseconds(100);
  }
}

void loop() {
  static unsigned long lastChange = 0;
  static int colorMode = 0;
  
  // Change color every 1 second
  if(millis() - lastChange > 1000) {
    lastChange = millis();
    colorMode++;
    if(colorMode > 7) colorMode = 0;
    
    switch(colorMode) {
      case 0:
        Serial.println("BLACK");
        break;
      case 1:
        Serial.println("RED");
        break;
      case 2:
        Serial.println("GREEN");
        break;
      case 3:
        Serial.println("YELLOW");
        break;
      case 4:
        Serial.println("BLUE");
        break;
      case 5:
        Serial.println("MAGENTA");
        break;
      case 6:
        Serial.println("CYAN");
        break;
      case 7:
        Serial.println("WHITE");
        break;
    }
  }
  
  // Display current color
  switch(colorMode) {
    case 0: displayColor(0,0,0, 0,0,0); break; // Black
    case 1: displayColor(1,0,0, 1,0,0); break; // Red
    case 2: displayColor(0,1,0, 0,1,0); break; // Green
    case 3: displayColor(1,1,0, 1,1,0); break; // Yellow
    case 4: displayColor(0,0,1, 0,0,1); break; // Blue
    case 5: displayColor(1,0,1, 1,0,1); break; // Magenta
    case 6: displayColor(0,1,1, 0,1,1); break; // Cyan
    case 7: displayColor(1,1,1, 1,1,1); break; // White
  }
}
