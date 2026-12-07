
void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(CALIB, INPUT);
  strip.begin();
  strip1.begin();
  Serial.begin(9600);
  Serial.println("HX711 calibration sketch");
  Serial.println("Remove all weight from scale");

  Setting = map(analogRead(CALIB), 0, 1024, 50, 500);
  if (Setting > 500)Setting = 500;
  Serial.println(Setting);
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  scale.set_scale();
  scale.tare(); //Reset the scale to 0

  int Status = 1;
  dataKeled = 0;
  Stop = 0;
  Dold = 0;

  long zero_factor = scale.read_average(); //Get a baseline reading
  Serial.print("Zero factor: "); //This can be used to remove the need to tare the scale. Useful in permanent scale projects.
  Serial.println(zero_factor);
}
long fPixelHue = 0;

void loop() {

  boolean newState = digitalRead(BUTTON_PIN);
  if ((newState == LOW) && (oldState == HIGH)) {
    delay(20);
    newState = digitalRead(BUTTON_PIN);
    if (newState == LOW) {     // Yes, still low
      strip.clear();
      strip1.clear();
      Setting = map(analogRead(CALIB), 0, 1028, 0, 500);
      if (Setting > 500)Setting = 500;
      int k = map(Setting, 0, 500, 0, PIXEL_COUNT);
      if (k > PIXEL_COUNT)k = PIXEL_COUNT;
      strip.setPixelColor(k, strip.Color(255,   255,   255));
      delay(5000);
      delay(5000);
      setup();
    }
  }

  oldState = newState;

  scale.set_scale(calibration_factor); //Adjust to this calibration factor
  Dnew = scale.get_units() ;
  if (Dnew > 15) {
    mode++;
    Serial.print("\t");
    Serial.println(Dnew);

    dataKeled = max(Dnew, Dold);
    Dold = dataKeled;
    Serial.println(dataKeled); Status = 0; Tampil();
  }
    else {
  meteor(30);
    }

  if (Serial.available())
  {
    char temp = Serial.read();
    if (temp == '+' || temp == 'a')
      calibration_factor += 10;
    else if (temp == '-' || temp == 'z')
      calibration_factor -= 10;
  }
}
