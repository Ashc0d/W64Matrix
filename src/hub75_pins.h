#ifndef HUB75_PINS_H
#define HUB75_PINS_H

// RP2040Matrix V2 layout
// R1=GP6, G1=GP7, B1=GP8, R2=GP9, G2=GP10, B2=GP11
// A=GP18, B=GP19, C=GP20, D=GP21, E=GP22
// LAT=GP26, OE=GP27, CLK=GP28

#define HUB75_A 18
#define HUB75_B 19
#define HUB75_C 20
#define HUB75_D 21
#define HUB75_E 22

#define HUB75_CLK 28
#define HUB75_LAT 26
#define HUB75_OE  27

#define HUB75_R1 6
#define HUB75_G1 7
#define HUB75_B1 8
#define HUB75_R2 9
#define HUB75_G2 10
#define HUB75_B2 11

static uint8_t HUB75_RGB_PINS[] = {
  HUB75_R1, HUB75_G1, HUB75_B1, HUB75_R2, HUB75_G2, HUB75_B2
};

#endif
