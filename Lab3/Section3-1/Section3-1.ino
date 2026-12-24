#include <Wire.h>

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("Scan !!\n");
  Wire.begin(4, 5);
  scanAddr_I2C();
}

void loop() {
  // put your main code here, to run repeatedly:

}

void scanAddr_I2C() {
  byte addr, err;
  int nDevices = 0;

  Serial.println("=== Scanning I2C Bus ===");
  for (addr = 0; addr < 255; addr++) {
    Wire.beginTransmission(addr);
    err = Wire.endTransmission();

    if (err == 0) {
      Serial.print("I2C device found at addr 0x");
      Serial.print(addr, HEX);
      Serial.println(" !");
      nDevices++;
    }
  }
  
  if (nDevices == 0) {
    Serial.println("I2C Devices not found");
  } else {
    Serial.println("Scan Done");
  }
}