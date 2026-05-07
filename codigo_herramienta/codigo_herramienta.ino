#include <Wire.h>
#include <U8g2lib.h>

//OLED
#define SDA_PIN 21
#define SCL_PIN 22
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

//SENSORES (TU SETUP REAL)
#define MQ135_PIN 33
#define PH_PIN 32
#define SOIL_PIN 27

#define SWITCH_PIN 18

//MEMORIA HOLD
int savedAir = 0;
float savedPH = 0;
int savedSoil = 0;

//PROMEDIo
int readAverage(int pin, int samples = 10) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delay(5);
  }
  return sum / samples;
}

//MQ135
String getAirQuality(int value) {
  if (value < 1000) return "GOOD";
  else if (value < 1800) return "NORMAL";
  else return "BAD";
}

//pH
float getPH() {
  int adc = readAverage(PH_PIN, 10);
  float voltage = adc * (3.3 / 4095.0);

  // ⚠️ pendiente calibración real
  float m = -5.7;
  float b = 21.3;

  return (m * voltage) + b;
}

//HUMEDAD
int getSoil() {
  int adc = readAverage(SOIL_PIN, 10);

  int dry = 3000;
  int wet = 1200;

  int percent = map(adc, dry, wet, 0, 100);

  if (percent > 100) percent = 100;
  if (percent < 0) percent = 0;

  return percent;
}

//SETUP
void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);
  u8g2.begin();

  analogReadResolution(12);

  pinMode(SWITCH_PIN, INPUT_PULLUP);
}

//LOOP
void loop() {
  bool hold = digitalRead(SWITCH_PIN) == LOW;

  int air;
  float ph;
  int soil;

  if (!hold) {
    air = readAverage(MQ135_PIN, 10);
    ph = getPH();
    soil = getSoil();

    savedAir = air;
    savedPH = ph;
    savedSoil = soil;
  } else {
    air = savedAir;
    ph = savedPH;
    soil = savedSoil;
  }

  String airState = getAirQuality(air);

  //SERIAL
  Serial.print("AIR: ");
  Serial.print(air);
  Serial.print(" | PH: ");
  Serial.print(ph);
  Serial.print(" | SOIL: ");
  Serial.print(soil);
  Serial.print("% | ");
  Serial.println(hold ? "HOLD" : "LIVE");

  //OLED
  u8g2.clearBuffer();

  // CO2
  char airBuffer[20];
  sprintf(airBuffer, "AIR: %d", air);
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(0, 12, airBuffer);
  u8g2.drawStr(80, 12, airState.c_str());

  // pH
  char phBuffer[20];
  sprintf(phBuffer, "pH: %.2f", ph);
  u8g2.drawStr(0, 30, phBuffer);

  // SOIL
  char soilBuffer[20];
  sprintf(soilBuffer, "SOIL: %d%%", soil);
  u8g2.drawStr(0, 48, soilBuffer);

  // STATE
  if (hold)
    u8g2.drawStr(80, 62, "HOLD");
  else
    u8g2.drawStr(80, 62, "LIVE");

  u8g2.sendBuffer();

  delay(200);
}