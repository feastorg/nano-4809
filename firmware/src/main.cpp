// Bring-up test for nano-4809: blinks L, counts on the USB serial port, scans I2C
// and drives one header pin at a time. Untested on a board.
// Every pin but D13 (the L LED) stays an input until a command asks for it.

#include <Arduino.h>
#include <Wire.h>
#include <stdlib.h>
#include <string.h>

static const uint8_t analogPins[] = {A0, A1, A2, A3, A4, A5, A6, A7};
static int driven = -1;  // Arduino pin number being driven, -1 for none

struct Refusal {
  const char *name;
  const char *why;
};
static const Refusal refusals[] = {
    {"RST", "RESET is an input: driving it would fight SW1 and the auto-reset"},
    {"RESET", "RESET is an input: driving it would fight SW1 and the auto-reset"},
    {"AREF", "AREF is the ADC reference and can have an external supply on it"},
};

static void help() {
  Serial.println(F("D5 h: drive D5 high; D5 l: low (D0-D13, A0-A7, one at a time)"));
  Serial.println(F("x: release the pin; i: scan I2C on A4/A5; ?: this help"));
}

static void release() {
  if (driven >= 0) {
    pinMode(driven, INPUT);
    driven = -1;
  }
}

// "D0" to "D13" and "A0" to "A7" as an Arduino pin number, or -1.
static int parsePin(const char *s) {
  char *end;
  if (s[1] < '0' || s[1] > '9') return -1;
  long n = strtol(s + 1, &end, 10);
  if (*end) return -1;
  if (s[0] == 'D' && n <= 13) return n;
  if (s[0] == 'A' && n <= 7) return analogPins[n];
  return -1;
}

static void drive(const char *name, const char *level) {
  for (const Refusal &r : refusals) {
    if (!strcmp(name, r.name)) {
      Serial.print(F("Refused: "));
      Serial.println(r.why);
      return;
    }
  }
  int pin = parsePin(name);
  if (pin < 0 || !level || (strcmp(level, "H") && strcmp(level, "L"))) {
    help();
    return;
  }
  release();
  pinMode(LED_BUILTIN, INPUT);  // the blink pauses so that only one pin is driven
  pinMode(pin, OUTPUT);  // first: some cores only set the pull-up of an input
  digitalWrite(pin, *level == 'H');
  driven = pin;
  Serial.print(name);
  Serial.println(*level == 'H' ? F(" high") : F(" low"));
}

static void scanI2C() {
  release();
  // A line held low would hang some Wire libraries, so look first.
  pinMode(A4, INPUT_PULLUP);
  pinMode(A5, INPUT_PULLUP);
  delay(1);
  bool idle = digitalRead(A4) && digitalRead(A5);
  pinMode(A4, INPUT);
  pinMode(A5, INPUT);
  if (!idle) {
    Serial.println(F("I2C: SDA (A4) or SCL (A5) is held low, not scanning"));
    return;
  }
  uint8_t found = 0;
  Wire.begin();
  for (uint8_t address = 0x08; address < 0x78; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("I2C: 0x"));
      Serial.println(address, HEX);
      found++;
    }
  }
  Wire.end();
  pinMode(SDA, INPUT);  // drop the pull-ups Wire turned on
  pinMode(SCL, INPUT);
  Serial.print(F("I2C: "));
  Serial.print(found);
  Serial.println(F(" found"));
}

static void run(char *line) {
  char *name = strtok(strupr(line), " ");
  if (!name) return;
  if (!strcmp(name, "X")) {
    release();
    Serial.println(F("Released"));
  } else if (!strcmp(name, "I")) {
    scanI2C();
  } else {
    drive(name, strtok(NULL, " "));
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println(F("nano-4809 bring-up test"));
  help();
}

void loop() {
  static char line[16];
  static uint8_t length = 0;
  static uint32_t last = 0, count = 0;

  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      line[length] = 0;
      length = 0;
      run(line);
    } else if (length < sizeof(line) - 1) {
      line[length++] = c;
    }
  }

  if (millis() - last >= 1000) {
    last += 1000;
    Serial.println(++count);
    if (driven < 0) {
      pinMode(LED_BUILTIN, OUTPUT);
      digitalWrite(LED_BUILTIN, count & 1);
    }
  }
}
