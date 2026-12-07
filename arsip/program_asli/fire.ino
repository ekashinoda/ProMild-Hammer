
int hi = 0;
int ijo = 0;
int cont = 0;

void Fire(int Cooling, int Sparking, int SpeedDelay) {
  const int NUM = PIXEL_COUNT;
  static byte heat[NUM];
  int cooldown;
  // Step 1.  Cool down every cell a little
  for ( int i = 0; i < NUM; i++) {
    cooldown = random(0, ((Cooling * 10) / NUM) + 2);

    if (cooldown > heat[i]) {
      heat[i] = 0;
    } else {
      heat[i] = heat[i] - cooldown;
    }
  }

  // Step 2.  Heat from each cell drifts 'up' and diffuses a little
  for ( int k = NUM - 1; k >= 2; k--) {
    heat[k] = (heat[k - 1] + heat[k - 2] + heat[k - 2]) / 3;
  }

  // Step 3.  Randomly ignite new 'sparks' near the bottom
  if ( random(255) < Sparking ) {
    int y = random(7);
    heat[y] = heat[y] + random(160, 255);
    //heat[y] = random(160,255);
  }

  // Step 4.  Convert heat to LED colors
  for ( int j = 0; j < NUM; j++) {
    setPixelHeatColor(j, heat[j] );
    //  Serial.print(heat[j]);
    //  Serial.print("  ");
  }
  //Serial.println();
  
//  cont++;
//  if (cont == 20) {
//    if (hi = 0)ijo ++;
//    else ijo--;
//    if (ijo >= 255)hi = 1;
//    if (ijo <= 0)hi = 0;
//    cont = 0;
//  }

  strip1.clear();
  strip.show();
    for (int ii = 0; ii < strip1.numPixels(); ii++) {
    strip1.setPixelColor(ii, strip1.Color(250,   250,   0));
  }
  strip1.show();

  delay(SpeedDelay);
}

void setPixelHeatColor (int Pixel, byte temperature) {
  // Scale 'heat' down from 0-255 to 0-191
  byte t192 = round((temperature / 255.0) * 191);

  // calculate ramp up from
  byte heatramp = t192 & 0x3F; // 0..63
  heatramp <<= 2; // scale up to 0..252
  // figure out which third of the spectrum we're in:
  if ( t192 > 0x80) {                    // hottest
    //     strip.setPixelColor(Pixel,  strip.Color(255, heatramp, 0));
    strip.setPixelColor(Pixel,  strip.Color(255, 255, heatramp));
  } else if ( t192 > 0x40 ) {            // middle
    //     strip.setPixelColor(Pixel,  strip.Color(heatramp, 0, 0));
    strip.setPixelColor(Pixel, strip.Color(255, heatramp, 0));
  } else {                               // coolest
    //     strip.setPixelColor(Pixel,  strip.Color(0, 0, 0));
    strip.setPixelColor(Pixel,  strip.Color(heatramp, 0, 0));
  }
}
