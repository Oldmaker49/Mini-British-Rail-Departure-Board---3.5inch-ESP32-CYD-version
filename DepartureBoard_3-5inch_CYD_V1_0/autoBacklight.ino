// 
// This code deals with the automatic adjustment of the TFT display screen brightness according to
// the ambient light level as measured by the build-in light sensor - Light Dependant Resistor (LDR)
// the brighter the ambient light the brighter the display. In a dark room the display will at its minimum.
// the light reading is averaged so smooth out short variations of leight level and provides a smooth transition
// from one light level to another.
// The LDR characteristics vary 
// If this feature is not required #define AUTO_BACKLIGHT in the main sketch should be commented out
//

#ifdef AUTO_BACKLIGHT

#define WINDOW_SIZE 15   //number of samples
#define SAMPLE_TIME 100  //sample interval
noDelay LDRsampleTime(SAMPLE_TIME);

int readings[WINDOW_SIZE] = { 0 };  // array to hold the LDR reading samples
int nextIndex = 0;
int readingCount = 0;
long runningTotal = 0;

int runningAverage(int value) {
  if (readingCount == WINDOW_SIZE) {
    runningTotal -= readings[nextIndex];  // Remove the oldest reading
  } else {
    readingCount++;
  }

  readings[nextIndex] = value;
  runningTotal += value;
  nextIndex = (nextIndex + 1) % WINDOW_SIZE;

  return runningTotal / readingCount;
}
void autoAdjustBacklight(int LDRpin, int backlightPin) {
  if (LDRsampleTime.update()) {  // read the LDR value
    analogSetAttenuation(ADC_0db);
    int ldrReading = analogReadMilliVolts(LDRpin); // 75mV LIGHT, 1051mV DARK
    int averageLDRreading = runningAverage(ldrReading);
    int adjustedLDRreading = constrain(averageLDRreading, 0, 800); 
    int backLightSetting = map(adjustedLDRreading, 50, 800, 255, 5);
    //Serial.print("AVERAG LDR READING: ");
    //Serial.print(averageLDRreading);
    //Serial.print("  BACKLIGHT SETTING:  ");
    //Serial.println(backLightSetting);
    analogWrite(backlightPin, backLightSetting);
  }
}

#endif