#include <Wire.h>
#define MCP_ADDR 0x6F

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("Scan !!\n");
  Wire.begin(4, 5);
  MCP_startOscillator();
}

void loop() {
  // put your main code here, to run repeatedly:
  MCP_getSEC();
  delay(1000);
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

uint8_t bcdToDec(uint8_t val) {
  return ((val >> 4) * 10) + (val & 0x0F);
}

void MCP_getSEC(){
  Wire.beginTransmission(MCP_ADDR);
  Wire.write(0x00);
  Wire.endTransmission(false);

  Wire.requestFrom(MCP_ADDR, 1);
  byte result = bcdToDec(Wire.read() & 0x7F);

  Serial.println(result);
  
}

void MCP_startOscillator() {
  Wire.beginTransmission(MCP_ADDR);
  Wire.write(0x00);      // Address ของ RTCSEC
  Wire.write(0x80);      // ส่ง 1000 0000 -> ST = 1, วินาที = 00
  Wire.endTransmission();
}