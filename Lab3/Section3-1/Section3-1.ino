#include <Wire.h>
#define MCP_ADDR 0x6F

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("Scan !!\n");
  Wire.begin(4, 5);
  MCP_startOscillator(MCP_ADDR);
  int hour;
  String format;
  MCP_getHOUR(MCP_ADDR, 1, hour, format)
  Serial.print(hour); Serial.print(":");
  Serial.print(MCP_getSEC(MCP_ADDR)); Serial.print(":");
  Serial.print(MCP_getSEC(MCP_ADDR)); Serial.println(" " + format);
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

int MCP_getSEC(int addr) {
  Wire.beginTransmission(addr);
  Wire.write(0x00);
  Wire.endTransmission(false);

  Wire.requestFrom(addr, 1);
  if (Wire.available()) {
    return bcdToDec(Wire.read() & 0x7F);
  }
  return 0;
}

int MCP_getMIN(int addr) {
  Wire.beginTransmission(addr);
  Wire.write(0x01);
  Wire.endTransmission(false);

  Wire.requestFrom(addr, 1);
  if (Wire.available()) {
    return bcdToDec(Wire.read() & 0x7F); 
  }
  return 0;
}

void MCP_getHOUR(int addr, int &hourOut, String &formatOut) {
  Wire.beginTransmission(addr);
  Wire.write(0x02);
  Wire.endTransmission(false);

  Wire.requestFrom(addr, 1);
  if (!Wire.available()) return;
  byte value = Wire.read();

  if (value & 0x40) {
    formatOut = (value & 0x20) ? "PM" : "AM";
    hourOut   = bcdToDec(value & 0x1F);
  } else {
    formatOut = "";
    hourOut   = bcdToDec(value & 0x3F);
  }
}

void MCP_startOscillator(int addr) {
  Wire.beginTransmission(addr);
  Wire.write(0x00);      // Address ของ RTCSEC
  Wire.write(0x80);      // ส่ง 1000 0000 -> ST = 1, วินาที = 00
  Wire.endTransmission();
}