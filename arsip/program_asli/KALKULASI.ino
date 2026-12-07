void Tampil() {
int bats = 10;
  int j = map(dataKeled, 0, Setting, 0, PIXEL_COUNT);
  if (j > PIXEL_COUNT){
    j = PIXEL_COUNT;
    bats =30;
  }
  Serial.println(j);
  colorWipe(strip.Color(255,   255,   255), 7);
    strip.clear();
  //  if (Stop == 0)
  colorUP(strip.Color(255,   255,   255), j);
//  for (int k = 0; k < 5; k++) {
    for (int i = 0; i < bats; i++) {
      blinking1(colors[0], j);
      blinking2(colors[11], j);
      if (j >= PIXEL_COUNT) blinking11(colors[0], j);blinking22(colors[11], j);
    }
//  }
  strip.clear();
  strip1.clear();
  setup();
  //RainbowWipe(1,50);

}
