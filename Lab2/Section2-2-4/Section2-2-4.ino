#include <Wire.h>

#define I2C_SDA 4
#define I2C_SCL 5
#define LM73_ADDR 0x4D

// ==========================================
// Function Prototypes (ประกาศล่วงหน้าเพื่อกัน Error)
// ==========================================
void printMenu();
int waitForInt(String prompt);
void handleCommand(int command);
void scanAddr_I2C();
bool LM73_beginCommu(int addr, int clk_speed = 100000, int sda = I2C_SDA, int scl = I2C_SCL);
float LM73_decodeTemp(byte msb, byte lsb);
float LM73_readTemp(int addr);
bool LM73_setResolution(int addr, int resolution);
int LM73_getResolution(int addr);
bool LM73_setShutdown(int addr, bool enable);
int LM73_getShutdown(int addr);
int LM73_readID(int addr);
void test_Unit();

// ==========================================
// Main Program
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Wire.begin(I2C_SDA, I2C_SCL);

  printMenu(); // แสดงเมนูคำสั่งเมื่อเปิด Serial Monitor
}

void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim(); // ตัดช่องว่างและ \r, \n

    if (input.length() > 0) {
      int command = input.toInt();
      handleCommand(command);
    }
  }
}

// ==========================================
// Serial Command Menu
// ==========================================
void printMenu() {
  Serial.println("\n===== LM73 Command Menu =====");
  Serial.println("1 : Scan I2C Address");
  Serial.println("2 : Begin Communication");
  Serial.println("3 : Read Temperature (C)");
  Serial.println("4 : Set Resolution (0=11bit, 1=12bit, 2=13bit, 3=14bit)");
  Serial.println("5 : Get Resolution");
  Serial.println("6 : Set Shutdown Mode (1=Shutdown, 0=Continuous)");
  Serial.println("7 : Get Shutdown Mode");
  Serial.println("8 : Read Device ID");
  Serial.println("9 : Run Unit Test Decode Temp");
  Serial.println("0 : Show Menu");
  Serial.println("=============================");
  Serial.print("Enter command: ");
}

int waitForInt(String prompt) {
  Serial.print(prompt);
  while (Serial.available() == 0) {
    // รอจนกว่าผู้ใช้จะพิมพ์ค่า
  }
  String valStr = Serial.readStringUntil('\n');
  valStr.trim();
  Serial.println(valStr);
  return valStr.toInt();
}

void handleCommand(int command) {
  Serial.println(command);
  Serial.println("-----------------------------");

  switch (command) {
    case 0:
      printMenu();
      return;

    case 1:
      scanAddr_I2C();
      break;

    case 2:
      Serial.print("TC01 (Valid Addr): ");
      Serial.println(LM73_beginCommu(LM73_ADDR) ? "PASS" : "FAIL");
      Serial.print("TC02 (Invalid 0x10): ");
      Serial.println(!LM73_beginCommu(0x10) ? "PASS" : "FAIL");
      break;

    case 3: {
      float tempC = LM73_readTemp(LM73_ADDR);
      if (!isnan(tempC)) {
        Serial.print("Temperature: ");
        Serial.print(tempC, 4);
        Serial.println(" C");
      } else {
        Serial.println("Error: Failed to read temperature (NAN)");
      }
      break;
    }

    case 4: {
      int res = waitForInt("Enter resolution (0-3): ");
      if (LM73_setResolution(LM73_ADDR, res)) {
        int rb = LM73_getResolution(LM73_ADDR);
        Serial.print("Readback: ");
        Serial.print(rb);
        Serial.print(" (");
        Serial.print(rb + 11);
        Serial.println("-bit)");
      }
      break;
    }

    case 5: {
      int rb = LM73_getResolution(LM73_ADDR);
      if (rb >= 0) {
        Serial.print("Current Resolution: "); Serial.print(rb);
        Serial.print(" ("); Serial.print(rb + 11); Serial.println("-bit)");
      } else {
        Serial.println("Error: Failed to get resolution");
      }
      break;
    }

    case 6: {
      int mode = waitForInt("Enter mode (1=Shutdown, 0=Continuous): ");
      bool ok = LM73_setShutdown(LM73_ADDR, mode == 1);
      Serial.println(ok ? "Set mode complete!" : "Set mode failed!");
      Serial.print("Readback PD bit: ");
      Serial.println(LM73_getShutdown(LM73_ADDR));
      break;
    }

    case 7: {
      int sd = LM73_getShutdown(LM73_ADDR);
      if (sd == 1) Serial.println("Current Mode: Shutdown (PD=1)");
      else if (sd == 0) Serial.println("Current Mode: Continuous (PD=0)");
      else Serial.println("Error: Failed to get mode");
      break;
    }

    case 8: {
      int id = LM73_readID(LM73_ADDR);
      if (id >= 0) {
        Serial.print("LM73 ID: 0x");
        Serial.println(id, HEX);
        Serial.println(id == 0x0190 ? "TC14: PASS" : "TC14: FAIL");
      } else {
        Serial.println("Error: Failed to read ID");
      }
      break;
    }

    case 9:
      test_Unit();
      break;

    default:
      Serial.println("Invalid command! Type 0 to show menu.");
      break;
  }

  Serial.print("\nEnter command (0 for menu): ");
}

// ==========================================
// 1. I2C Scanner
// ==========================================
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

// ==========================================
// 2. LM73 Device Driver Layer
// ==========================================
bool LM73_beginCommu(int addr, int clk_speed, int sda, int scl) {
  Wire.begin(sda, scl);
  Wire.setClock(clk_speed);
  Wire.beginTransmission(addr);
  byte err = Wire.endTransmission();

  if (err == 0) {
    Serial.println("begin Communicate with LM73");
    return true;
  }
  return false;
}

float LM73_decodeTemp(byte msb, byte lsb) {
  int16_t raw = ((int16_t)msb << 8) | lsb;
  return raw * 0.0078125f;
}

float LM73_readTemp(int addr) {
  byte reg_addr = 0x00;

  Wire.beginTransmission(addr);
  Wire.write(reg_addr);
  if (Wire.endTransmission(false) != 0) {
    return NAN;
  }

  if (Wire.requestFrom(addr, 2) != 2) {
    return NAN;
  }

  byte msb = Wire.read(); // D15-D8
  byte lsb = Wire.read(); // D7-D0

  Serial.print("Temperature (D15-D8) : 0x");
  Serial.println(msb, HEX);
  Serial.print("Temperature (D7-D0)  : 0x");
  Serial.println(lsb, HEX);
  Serial.println("----------------------------");

  return LM73_decodeTemp(msb, lsb);
}

bool LM73_setResolution(int addr, int resolution) {
  if (resolution < 0 || resolution > 3) {
    Serial.println("Invalid resolution! Must be 0-3");
    return false;
  }

  byte reg_addr = 0x04;

  Wire.beginTransmission(addr);
  Wire.write(reg_addr);
  if (Wire.endTransmission(false) != 0) return false;

  if (Wire.requestFrom(addr, 1) != 1) return false;
  byte current_val = Wire.read();

  byte command = (current_val & 0x9F) | ((byte)resolution << 5);

  Wire.beginTransmission(addr);
  Wire.write(reg_addr);
  Wire.write(command);
  byte err = Wire.endTransmission();

  if (err == 0) {
    Serial.println("set resolution complete!");
    return true;
  } else {
    Serial.println("set resolution failed!");
    return false;
  }
}

int LM73_getResolution(int addr) {
  byte reg_addr = 0x04;

  Wire.beginTransmission(addr);
  Wire.write(reg_addr);
  if (Wire.endTransmission(false) != 0) return -1;

  if (Wire.requestFrom(addr, 1) != 1) return -1;

  byte reg_val = Wire.read();
  return (reg_val >> 5) & 0x03;
}

bool LM73_setShutdown(int addr, bool enable) {
  byte reg_addr = 0x01;

  Wire.beginTransmission(addr);
  Wire.write(reg_addr);
  if (Wire.endTransmission(false) != 0) return false;

  if (Wire.requestFrom(addr, 1) != 1) return false;
  byte current_val = Wire.read();

  byte command;
  if (enable) {
    command = current_val | 0x80; // Bit 7 = 1 (Shutdown)
  } else {
    command = current_val & 0x7F; // Bit 7 = 0 (Continuous)
  }

  Wire.beginTransmission(addr);
  Wire.write(reg_addr);
  Wire.write(command);

  return (Wire.endTransmission() == 0);
}

int LM73_getShutdown(int addr) {
  byte reg_addr = 0x01;

  Wire.beginTransmission(addr);
  Wire.write(reg_addr);
  if (Wire.endTransmission(false) != 0) return -1;

  if (Wire.requestFrom(addr, 1) != 1) return -1;

  byte reg_val = Wire.read();
  return (reg_val >> 7) & 0x01;
}

int LM73_readID(int addr) {
  byte reg_addr = 0x07;

  Wire.beginTransmission(addr);
  Wire.write(reg_addr);
  if (Wire.endTransmission(false) != 0) return -1;

  if (Wire.requestFrom(addr, 2) != 2) return -1;

  byte msb = Wire.read();
  byte lsb = Wire.read();

  return (msb << 8) | lsb;
}

// ==========================================
// 3. Unit Testing (TC03-TC06)
// ==========================================
void test_Unit() {
  Serial.println("=== A. Unit Testing ===");
  Serial.print("TC03 (+25.0): ");    Serial.println(LM73_decodeTemp(0x0C, 0x80), 4);
  Serial.print("TC04 (-25.0): ");    Serial.println(LM73_decodeTemp(0xF3, 0x80), 4);
  Serial.print("TC05 (0.0): ");      Serial.println(LM73_decodeTemp(0x00, 0x00), 4);
  Serial.print("TC06 (+0.03125): "); Serial.println(LM73_decodeTemp(0x00, 0x04), 5);
}