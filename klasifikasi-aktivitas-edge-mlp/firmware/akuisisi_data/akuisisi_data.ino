#include <Wire.h>

#define MPU 0x68
const unsigned long PERIODE_US = 20000;  // 50 Hz
unsigned long nanti;

void tulis(byte reg, byte val) {
  Wire.beginTransmission(MPU);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

int16_t baca() {
  byte h = Wire.read();
  byte l = Wire.read();
  return (int16_t)((h << 8) | l);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  Wire.beginTransmission(MPU);
  if (Wire.endTransmission() != 0) {
    Serial.println("MPU6050 tidak ketemu, cek kabel");
  }

  tulis(0x6B, 0);     // bangunkan sensor
  tulis(0x1C, 0x10);  // rentang +-8g
  tulis(0x1A, 0x04);  // DLPF ~21 Hz
  delay(100);
  nanti = micros();
}

void loop() {
  if ((long)(micros() - nanti) < 0) return;
  nanti += PERIODE_US;

  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom((uint8_t)MPU, (uint8_t)6);
  if (Wire.available() < 6) return;

  float ax = baca() / 4096.0;
  float ay = baca() / 4096.0;
  float az = baca() / 4096.0;
  Serial.printf("%.3f,%.3f,%.3f\n", ax, ay, az);
}
