const int BLUE = 17;
const int RED = 2;
const int YELLOW = 15;
const int GREEN = 12;
const int S1 = 16;
const int S2 = 14;

int state = 0;
int S1_lastStatus = LOW;
int S2_lastStatus = LOW;


void setup() {
  Serial.begin(9600);
  
  pinMode(BLUE, OUTPUT);
  pinMode(RED, OUTPUT);
  pinMode(YELLOW, OUTPUT);
  pinMode(GREEN, OUTPUT);
  pinMode(S1, INPUT_PULLUP);
  pinMode(S2, INPUT_PULLUP);

  digitalWrite(BLUE, LOW);
  digitalWrite(RED, HIGH);
  digitalWrite(YELLOW, HIGH);
  digitalWrite(GREEN, HIGH);
}

void loop() {
  int S1_status = digitalRead(S1);
  int S2_status = digitalRead(S2);

  if (S1_status != S1_lastStatus) {
    if (S1_status == HIGH) {
      Serial.println("ปล่อย S1");
      resetState();
    }
  }

  if (S2_status != S2_lastStatus) {
    if (S2_status == HIGH) {
      Serial.println("ปล่อย S2");
      changeState();
    }
  }

  // อัพเดทสถานะล่าสุดของปุ่ม
  S1_lastStatus = S1_status;
  S2_lastStatus = S2_status;
}

void resetState() {
  state = 0;
  digitalWrite(BLUE, HIGH);
  digitalWrite(GREEN, HIGH);
}

void changeState() {
  switch (state){
    case 0:
        state = 1;
        digitalWrite(BLUE, LOW);
        digitalWrite(GREEN, HIGH);
      break;
    case 1:
        state = 2;
        digitalWrite(BLUE, HIGH);
        digitalWrite(GREEN, LOW);
      break;
    case 2:
        state = 1;
        digitalWrite(BLUE, LOW);
        digitalWrite(GREEN, HIGH);
  }
}