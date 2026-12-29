#include <Wire.h>

#define MCP_ADDR 0x6F
#define I2C_SDA  4
#define I2C_SCL  5

bool autoPrint = false;
unsigned long lastPrintTime = 0;

// --------------------------------------------------
// ฟังก์ชันช่วยแปลงเลข (BCD <-> Decimal)
// --------------------------------------------------
uint8_t bcdToDec(uint8_t val) {
  return ((val >> 4) * 10) + (val & 0x0F);
}

uint8_t decToBcd(uint8_t val) {
  return ((val / 10) << 4) | (val % 10);
}

// --------------------------------------------------
// ฟังก์ชันอ่านค่าทีละ Register (ต่อจากโค้ดเดิม)
// --------------------------------------------------
int MCP_getSEC(int addr) {
  Wire.beginTransmission(addr);
  Wire.write(0x00);
  if (Wire.endTransmission(false) != 0) return -1;

  if (Wire.requestFrom(addr, 1) == 1 && Wire.available()) {
    return bcdToDec(Wire.read() & 0x7F); // ตัด bit 7 (ST)
  }
  return -1;
}

int MCP_getMIN(int addr) {
  Wire.beginTransmission(addr);
  Wire.write(0x01);
  if (Wire.endTransmission(false) != 0) return -1;

  if (Wire.requestFrom(addr, 1) == 1 && Wire.available()) {
    return bcdToDec(Wire.read() & 0x7F); // ตัด bit 7
  }
  return -1;
}

void MCP_getHOUR(int addr, int &hourOut, String &formatOut) {
  Wire.beginTransmission(addr);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) {
    hourOut = -1;
    formatOut = "ERR";
    return;
  }

  if (Wire.requestFrom(addr, 1) == 1 && Wire.available()) {
    byte value = Wire.read();
    if (value & 0x40) { // bit 6: 1 = 12-hour
      formatOut = (value & 0x20) ? "PM" : "AM"; // bit 5
      hourOut   = bcdToDec(value & 0x1F);       // bit 4-0
    } else {            // bit 6: 0 = 24-hour
      formatOut = "";
      hourOut   = bcdToDec(value & 0x3F);       // bit 5-0
    }
  } else {
    hourOut = -1;
    formatOut = "ERR";
  }
}

int MCP_getWKDAY(int addr) {
  Wire.beginTransmission(addr);
  Wire.write(0x03);
  if (Wire.endTransmission(false) != 0) return -1;

  if (Wire.requestFrom(addr, 1) == 1 && Wire.available()) {
    return Wire.read() & 0x07; // bit 2-0
  }
  return -1;
}

int MCP_getDATE(int addr) {
  Wire.beginTransmission(addr);
  Wire.write(0x04);
  if (Wire.endTransmission(false) != 0) return -1;

  if (Wire.requestFrom(addr, 1) == 1 && Wire.available()) {
    return bcdToDec(Wire.read() & 0x3F); // bit 5-0
  }
  return -1;
}

int MCP_getMONTH(int addr) {
  Wire.beginTransmission(addr);
  Wire.write(0x05);
  if (Wire.endTransmission(false) != 0) return -1;

  if (Wire.requestFrom(addr, 1) == 1 && Wire.available()) {
    return bcdToDec(Wire.read() & 0x1F); // bit 4-0 (ตัด LPYR)
  }
  return -1;
}

int MCP_getYEAR(int addr) {
  Wire.beginTransmission(addr);
  Wire.write(0x06);
  if (Wire.endTransmission(false) != 0) return -1;

  if (Wire.requestFrom(addr, 1) == 1 && Wire.available()) {
    return bcdToDec(Wire.read()); // bit 7-0
  }
  return -1;
}

// --------------------------------------------------
// ฟังก์ชันตั้งค่าเวลาและวันที่ครบ 7 รายการ (Sequential Write)
// --------------------------------------------------
bool MCP_setDateTime(int addr, int hour, int minute, int sec,
                     int wkday, int date, int month, int year,
                     int format = 0, bool isPM = false) {
  if (sec < 0 || sec > 59 || minute < 0 || minute > 59) return false;
  if (format == 0 && (hour < 0 || hour > 23)) return false;
  if (format == 1 && (hour < 1 || hour > 12)) return false;
  if (wkday < 1 || wkday > 7) return false;
  if (month < 1 || month > 12) return false;
  if (year < 0 || year > 99) return false;

  int fullYear = 2000 + year;
  bool isLeap = ((fullYear % 4 == 0) && (fullYear % 100 != 0)) || (fullYear % 400 == 0);
  int daysInMonth[] = { 31, isLeap ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  if (date < 1 || date > daysInMonth[month - 1]) return false;

  uint8_t secReg  = decToBcd(sec) | 0x80; // เปิด ST = 1
  uint8_t minReg  = decToBcd(minute) & 0x7F;
  uint8_t hourReg = (format == 1)
                      ? (decToBcd(hour) & 0x1F) | 0x40 | (isPM ? 0x20 : 0x00)
                      : (decToBcd(hour) & 0x3F);
  uint8_t wkdayReg = (wkday & 0x07) | 0x08; // เปิด VBATEN = 1
  uint8_t dateReg  = decToBcd(date) & 0x3F;
  uint8_t mthReg   = decToBcd(month) & 0x1F;
  uint8_t yearReg  = decToBcd(year);

  Wire.beginTransmission(addr);
  Wire.write(0x00);
  Wire.write(secReg);
  Wire.write(minReg);
  Wire.write(hourReg);
  Wire.write(wkdayReg);
  Wire.write(dateReg);
  Wire.write(mthReg);
  Wire.write(yearReg);

  return (Wire.endTransmission() == 0);
}

// --------------------------------------------------
// ฟังก์ชันแสดงผลและจัดการเมนู
// --------------------------------------------------
void printDateTime() {
  int hour;
  String format;
  MCP_getHOUR(MCP_ADDR, hour, format);

  int min   = MCP_getMIN(MCP_ADDR);
  int sec   = MCP_getSEC(MCP_ADDR);
  int wkday = MCP_getWKDAY(MCP_ADDR);
  int date  = MCP_getDATE(MCP_ADDR);
  int month = MCP_getMONTH(MCP_ADDR);
  int year  = MCP_getYEAR(MCP_ADDR);

  if (hour == -1 || min == -1 || sec == -1 || wkday == -1 ||
      date == -1 || month == -1 || year == -1) {
    Serial.println("ERROR: Cannot read from MCP79411");
    return;
  }

  Serial.printf("Day %d | %02d/%02d/20%02d %02d:%02d:%02d %s\n",
                wkday, date, month, year, hour, min, sec, format.c_str());
}

void printMenu() {
  Serial.println("\n===== MCP79411 Serial Menu =====");
  Serial.println("1 : Read Date & Time (once)");
  Serial.println("2 : Toggle Auto Read (every 1 sec)");
  Serial.println("3 : Set Date & Time");
  Serial.println("m : Show Menu");
  Serial.println("================================");
}

void handleSetTimeFromSerial() {
  autoPrint = false; // พักการพิมพ์อัตโนมัติระหว่างรอพิมพ์ค่า
  Serial.println("\nEnter: hour min sec wkday date month year [format] [isPM]");
  Serial.println("  - wkday : 1-7 (e.g. 1=Sun, 4=Wed)");
  Serial.println("  - year  : 0-99 (e.g. 26 = 2026)");
  Serial.println("  - format: 0=24h (default), 1=12h");
  Serial.println("  - isPM  : 0=AM, 1=PM (use only if format=1)");
  Serial.println("Example 24h: 23 59 50 4 30 12 26");
  Serial.println("Example 12h: 11 59 50 4 30 12 26 1 1");

  // ล้างข้อมูลค้างใน Buffer ก่อนรอรับอินพุตใหม่
  while (Serial.available()) Serial.read();
  while (!Serial.available()) {
    delay(10);
  }

  String line = Serial.readStringUntil('\n');
  line.trim();

  int hour, minute, sec, wkday, date, month, year;
  int format = 0, isPM = 0;

  int parsed = sscanf(line.c_str(), "%d %d %d %d %d %d %d %d %d",
                      &hour, &minute, &sec, &wkday, &date, &month, &year, &format, &isPM);

  if (parsed < 7) {
    Serial.println("ERROR: Invalid input format (need at least 7 numbers)");
    return;
  }

  if (MCP_setDateTime(MCP_ADDR, hour, minute, sec, wkday, date, month, year, format, isPM == 1)) {
    Serial.println("SUCCESS: Date & Time updated!");
    printDateTime();
  } else {
    Serial.println("ERROR: Value out of range or I2C write failed!");
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);
  delay(200);

  printMenu();
}

void loop() {
  // ตรวจจับคำสั่งจากแป้นพิมพ์ (Serial Monitor)
  if (Serial.available() > 0) {
    char cmd = Serial.read();

    // ข้ามตัวอักษรขึ้นบรรทัดใหม่
    if (cmd == '\n' || cmd == '\r') return;

    switch (cmd) {
      case '1':
        printDateTime();
        break;
      case '2':
        autoPrint = !autoPrint;
        Serial.println(autoPrint ? "Auto Read: ON" : "Auto Read: OFF");
        break;
      case '3':
        handleSetTimeFromSerial();
        break;
      case 'm':
      case 'M':
        printMenu();
        break;
      default:
        Serial.println("Unknown command. Press 'm' for menu.");
        break;
    }
  }

  // โหมดอ่านค่าอัตโนมัติทุก 1 วินาที (ไม่ใช้ delay เพื่อไม่ให้บล็อกการรับแป้นพิมพ์)
  if (autoPrint && (millis() - lastPrintTime >= 1000)) {
    lastPrintTime = millis();
    printDateTime();
  }
}