#include "HX711.h"
#include <Adafruit_NeoPixel.h>
#ifdef __AVR__
#include <avr/power.h> // Required for 16 MHz Adafruit Trinket
#endif

#define BUTTON_PIN   D0
#define CALIB   A0
#define PIXEL_PIN    D8
#define PIXEL_PIN1    D3
#define PIXEL_COUNT 26

int half =  PIXEL_COUNT / 2;

Adafruit_NeoPixel strip(PIXEL_COUNT, PIXEL_PIN, NEO_RGB + NEO_KHZ800);
Adafruit_NeoPixel strip1(PIXEL_COUNT, PIXEL_PIN1, NEO_RGB + NEO_KHZ800);

#define LOADCELL_DOUT_PIN  D1
#define LOADCELL_SCK_PIN  D2

HX711 scale;

float calibration_factor = -7050;

boolean oldState = HIGH;
int     i     = 0;
int     mode     = 0;

int dataKeled = 0;
int containData[100];

int Dold = 20;
int Dnew = 0;

int Status = 0;
int Stop = 0;
int Setting = 0;

const uint32_t colors[] = {
  //grb
  strip.Color(255, 255, 255),
  //  strip.Color(255, 0, 0),
  strip.Color(255, 128, 0),
  strip.Color(255, 255, 0),
  strip.Color(128, 255, 0),
  strip.Color(0, 255, 0),
  strip.Color(0, 255, 128),
  strip.Color(0, 255, 255),
  strip.Color(0, 0, 255),
  strip.Color(128, 0, 255),
  strip.Color(255, 0, 255),
  strip.Color(255, 0, 128),
  strip.Color(0, 0, 0),
  strip.Color(255, 255, 255)
};


const uint32_t colors2[] = {
  //grb
  strip.Color(255, 0, 0),
  strip.Color(255, 128, 0),
  strip.Color(255, 255, 0),
  strip.Color(128, 255, 0),
  strip.Color(0, 255, 0),
  strip.Color(0, 255, 128),
  strip.Color(0, 255, 255),
  strip.Color(0, 0, 255),
  strip.Color(128, 0, 255),
  strip.Color(255, 0, 255),
  strip.Color(255, 0, 128),
  strip.Color(0, 0, 0),
  strip.Color(255, 255, 255)
};

void colorWipe(uint32_t color, int wait) {
  for (int i = 0; i < strip.numPixels(); i++) { // For each pixel in strip...
    strip1.clear();                          //  Update strip to match
    strip1.show();                          //  Update strip to match
    strip.setPixelColor(i, color);         //  Set pixel's color (in RAM)
    strip.show();                          //  Update strip to match
    delay(wait);                           //  Pause for a moment
  }
}
int z = 0;
void meteor(int wait) {
  if (z < half * 2 -1)z++;
  else z = 0;
  strip1.clear();                          //  Update strip to match
  strip1.show();                          //  Update strip to match

  strip.clear();                          //  Update strip to match
  for (int y = 0; y < half; y++) { // For each pixel in strip...
    strip.setPixelColor(y + z, strip.Color(y * 255 / half,   y * 255 / half,   y * 255 / half)); //  Set pixel's color (in RAM)
    strip.setPixelColor(y + z - PIXEL_COUNT, strip.Color(y * 255 / half,   y * 255 / half,   y * 255 / half)); //  Set pixel's color (in RAM)
  }

  strip.show();                          //  Update strip to match
  delay(wait);                           //  Pause for a moment
}

void colorUP(uint32_t color, int i) {
  for ( int j = 0; j < i; j++) { // For each pixel in strip...
    strip1.clear();                          //  Update strip to match
    strip1.show();                          //  Update strip to match

    strip.setPixelColor(j, color);         //  Set pixel's color (in RAM)
    strip.show();                          //  Update strip to match

    if (i < 10)    delay(j * 5);
    if (i > 10)    delay(j * 7);
    if (i > 20)    delay(j * 10);
    if (i > 30)    delay(j * 12);
    if (i > 40)    delay(j * 15);
    if (i > 50)    delay(j * 17);

  }
  Stop = i;
}

void colorUPP(uint32_t color, int i) {
  for ( int j = 0; j < i; j++) { // For each pixel in strip...
    strip.setPixelColor(j, color);         //  Set pixel's color (in RAM)
  }
  strip.show();
}

void rainbow(int wait) {
  // Hue of first pixel runs 3 complete loops through the color wheel.
  // Color wheel has a range of 65536 but it's OK if we roll over, so
  // just count from 0 to 3*65536. Adding 256 to firstPixelHue each time
  // means we'll make 3*65536/256 = 768 passes through this outer loop:
  for (long firstPixelHue = 0; firstPixelHue < 3 * 65536; firstPixelHue += 256) {
    for (int i = 0; i < strip.numPixels(); i++) { // For each pixel in strip...
      // Offset pixel hue by an amount to make one full revolution of the
      // color wheel (range of 65536) along the length of the strip
      // (strip.numPixels() steps):
      int pixelHue = firstPixelHue + (i * 65536L / strip.numPixels());
      // strip.ColorHSV() can take 1 or 3 arguments: a hue (0 to 65535) or
      // optionally add saturation and value (brightness) (each 0 to 255).
      // Here we're using just the single-argument hue variant. The result
      // is passed through strip.gamma32() to provide 'truer' colors
      // before assigning to each pixel:
      strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(pixelHue)));
    }
    strip.show(); // Update strip with new contents
    delay(wait);  // Pause for a moment
  }
}

void blinking1(uint32_t color1, int q) {
  for (byte i = 0; i < q; i++) {
    strip.setPixelColor(i, color1);
  }
  strip.show();
  delay(100);
}
void blinking2(uint32_t color1, int q) {
  for (byte i = 0; i < q; i++) {
    strip.setPixelColor(i, color1);
  }
  strip.show();
  delay(100);
}

void blinking11(uint32_t color1, int q) {
  for (byte i = 0; i < q; i++) {
    strip1.setPixelColor(i, color1);
  }
  strip1.show();
  delay(100);
}
void blinking22(uint32_t color1, int q) {
  for (byte i = 0; i < q; i++) {
    strip1.setPixelColor(i, color1);
  }
  strip1.show();
  delay(100);
}

void RainbowWipe(uint8_t nmode, int wait) {
  for (uint8_t i = 0; i < strip.numPixels(); i++) {
    if (Status != nmode) {
      break;
    }
    strip.setPixelColor(i, Wheel(((i * 256 / strip.numPixels())) & 255));
    strip.show();
    delay(wait);

  }
}


uint32_t WheelFire(byte WheelPos) {
  WheelPos = 255 - WheelPos;
  if (WheelPos < 128) {
    return strip.Color(255 - WheelPos * 2, 0, WheelPos * 2);
  } else {
    WheelPos -= 128;
    return strip.Color(0, WheelPos * 2, 255 - WheelPos * 2);
  }
}

uint32_t Wheel(byte WheelPos) {
  WheelPos = 255 - WheelPos;
  if (WheelPos < 85) {
    return strip.Color(255 - WheelPos * 3, 0, WheelPos * 3);
  } else if (WheelPos < 170) {
    WheelPos -= 85;
    return strip.Color(0, WheelPos * 3, 255 - WheelPos * 3);
  } else {
    WheelPos -= 170;
    return strip.Color(WheelPos * 3, 255 - WheelPos * 3, 0);
  }
}
