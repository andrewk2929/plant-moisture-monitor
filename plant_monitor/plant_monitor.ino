/*
  Self-calibrating plant moisture monitor
  Board: Arduino Mega 2560

  Wiring
    Capacitive probe AOUT -> A0, VCC -> 5V, GND -> GND
    RGB LED (common cathode): red -> pin 9, green -> pin 10, blue -> pin 11,
             each through a 220 ohm resistor. Long leg -> GND.
    Button: one side -> pin 2, other side -> GND.

  How to use it
    1. Water the plant thoroughly and let it drain for about an hour.
    2. Hold the button for 2 seconds. The LED flashes blue twice.
       That records "full" (field capacity).
    3. Leave it alone. It learns the dry end on its own over the first cycle
       and starts reporting a real percentage after that.

  LED meaning
    Blue pulse   waiting for its first calibration
    Blue-green   still learning the dry end
    Green        plenty of water
    Amber        getting dry, check on it
    Red blink    water me
*/

#include <EEPROM.h>

const uint8_t PIN_PROBE  = A0;
const uint8_t PIN_RED    = 9;
const uint8_t PIN_GREEN  = 10;
const uint8_t PIN_BLUE   = 11;
const uint8_t PIN_BUTTON = 2;

// Capacitive probes read LOW when wet and HIGH when dry.
const int SAMPLES          = 15;
const int READ_INTERVAL_MS = 60000;
const int HOLD_MS          = 2000;
const int MIN_SPREAD       = 80;   // reject nonsense calibrations
const int AMBER_BELOW      = 55;   // percent
const int RED_BELOW        = 30;   // percent

const int EE_ADDR = 0;
const uint32_t EE_MAGIC = 0x504C4E54;

struct Calibration {
  uint32_t magic;
  int wetValue;   // reading at field capacity
  int dryValue;   // driest reading observed so far
  bool hasWet;
};

Calibration cal;
unsigned long lastRead = 0;
unsigned long buttonDownAt = 0;
bool buttonWasDown = false;
int lastPercent = -1;

int readProbe() {
  int samples[SAMPLES];
  for (int i = 0; i < SAMPLES; i++) {
    samples[i] = analogRead(PIN_PROBE);
    delay(20);
  }
  // Insertion sort, then take the median. Median beats an average here
  // because it throws out single-sample electrical glitches entirely.
  for (int i = 1; i < SAMPLES; i++) {
    int key = samples[i];
    int j = i - 1;
    while (j >= 0 && samples[j] > key) {
      samples[j + 1] = samples[j];
      j--;
    }
    samples[j + 1] = key;
  }
  return samples[SAMPLES / 2];
}

void setColor(uint8_t r, uint8_t g, uint8_t b) {
  analogWrite(PIN_RED, r);
  analogWrite(PIN_GREEN, g);
  analogWrite(PIN_BLUE, b);
}

void flashBlue(int times) {
  for (int i = 0; i < times; i++) {
    setColor(0, 0, 200);
    delay(180);
    setColor(0, 0, 0);
    delay(180);
  }
}

void saveCalibration() {
  EEPROM.put(EE_ADDR, cal);
}

void loadCalibration() {
  EEPROM.get(EE_ADDR, cal);
  if (cal.magic != EE_MAGIC) {
    cal.magic = EE_MAGIC;
    cal.wetValue = 0;
    cal.dryValue = 0;
    cal.hasWet = false;
    saveCalibration();
  }
}

bool isCalibrated() {
  return cal.hasWet && (cal.dryValue - cal.wetValue) >= MIN_SPREAD;
}

int toPercent(int raw) {
  long span = cal.dryValue - cal.wetValue;
  if (span < MIN_SPREAD) return -1;
  long pct = 100L * (cal.dryValue - raw) / span;
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return (int)pct;
}

void markFieldCapacity() {
  int raw = readProbe();
  cal.wetValue = raw;
  cal.hasWet = true;
  // The dry end has to be relearned; the pot just got refilled.
  cal.dryValue = raw + MIN_SPREAD;
  saveCalibration();
  flashBlue(2);
  Serial.print(F("Field capacity recorded at raw="));
  Serial.println(raw);
}

void handleButton() {
  bool down = (digitalRead(PIN_BUTTON) == LOW);
  if (down && !buttonWasDown) {
    buttonDownAt = millis();
  }
  if (down && buttonWasDown && (millis() - buttonDownAt >= HOLD_MS)) {
    markFieldCapacity();
    while (digitalRead(PIN_BUTTON) == LOW) delay(10);
  }
  buttonWasDown = down;
}

void showStatus(int percent) {
  if (!cal.hasWet) {
    // Slow blue breathing: nothing has been calibrated yet.
    int phase = (millis() / 8) % 512;
    int level = phase < 256 ? phase : 511 - phase;
    setColor(0, 0, level / 3);
    return;
  }
  if (percent < 0) {
    setColor(0, 40, 60);   // learning the dry end
    return;
  }
  if (percent < RED_BELOW) {
    bool on = (millis() / 600) % 2 == 0;
    setColor(on ? 220 : 0, 0, 0);
  } else if (percent < AMBER_BELOW) {
    setColor(200, 90, 0);
  } else {
    setColor(0, 180, 0);
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_GREEN, OUTPUT);
  pinMode(PIN_BLUE, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  loadCalibration();
  flashBlue(1);
  Serial.println(F("Plant monitor ready. Hold the button 2s right after watering."));
}

void loop() {
  handleButton();

  if (millis() - lastRead >= (unsigned long)READ_INTERVAL_MS || lastRead == 0) {
    lastRead = millis();
    int raw = readProbe();

    // Learn the dry end: the driest value ever seen becomes 0%.
    if (cal.hasWet && raw > cal.dryValue) {
      cal.dryValue = raw;
      saveCalibration();
    }

    lastPercent = isCalibrated() ? toPercent(raw) : -1;

    Serial.print(F("raw="));
    Serial.print(raw);
    Serial.print(F("  wet="));
    Serial.print(cal.wetValue);
    Serial.print(F("  dry="));
    Serial.print(cal.dryValue);
    Serial.print(F("  moisture="));
    if (lastPercent < 0) Serial.println(F("learning"));
    else { Serial.print(lastPercent); Serial.println(F("%")); }
  }

  showStatus(lastPercent);
  delay(10);
}
