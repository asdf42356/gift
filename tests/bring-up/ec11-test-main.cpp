#include <Arduino.h>

// v0.1 pin map: A=4, B=5, SW=6, C/2=GND, internal pull-ups
static const int PIN_ENC_A = 4;
static const int PIN_ENC_B = 5;
static const int PIN_ENC_SW = 6;

static const int8_t QUAD_TABLE[16] = {
    0, -1,  1,  0,
    1,  0,  0, -1,
   -1,  0,  0,  1,
    0,  1, -1,  0,
};

struct StableInput {
  uint8_t pin;
  bool stable;
  bool candidate;
  uint32_t candidateSince;
};

static StableInput inputA;
static StableInput inputB;

static void initInput(StableInput& input, uint8_t pin) {
  pinMode(pin, INPUT_PULLUP);
  input.pin = pin;
  input.stable = digitalRead(pin);
  input.candidate = input.stable;
  input.candidateSince = millis();
}

static bool readStable(StableInput& input) {
  bool raw = digitalRead(input.pin);
  uint32_t now = millis();
  if (raw != input.candidate) {
    input.candidate = raw;
    input.candidateSince = now;
  }
  if (input.candidate != input.stable && now - input.candidateSince >= 3) {
    input.stable = input.candidate;
  }
  return input.stable;
}

uint8_t history = 0;
uint8_t lastEncodedState = 0xFF;
int32_t quarterCount = 0;
int32_t lastDetents = 0;

bool buttonRaw = HIGH;
bool buttonStable = HIGH;
uint32_t buttonChangedMs = 0;

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println();
  Serial.println("=== EC11 test (debounced) ===");

  initInput(inputA, PIN_ENC_A);
  initInput(inputB, PIN_ENC_B);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);

  uint8_t state = (uint8_t)((inputA.stable << 1) | inputB.stable);
  history = state;
  lastEncodedState = state;
  Serial.printf("initial A=%d B=%d SW=%d\n",
                inputA.stable, inputB.stable, digitalRead(PIN_ENC_SW));
  Serial.println("rotate / press / release, events print below");
}

void loop() {
  bool a = readStable(inputA);
  bool b = readStable(inputB);
  uint8_t state = (uint8_t)((a << 1) | b);

  if (state != lastEncodedState) {
    history = (uint8_t)(((history << 2) | state) & 0x0F);
    quarterCount += QUAD_TABLE[history];
    lastEncodedState = state;

    int32_t detents = quarterCount / 4;
    if (detents != lastDetents) {
      Serial.printf("encoder: %ld (%s) quarters=%ld A=%d B=%d\n",
                    (long)detents, detents > lastDetents ? "CW" : "CCW",
                    (long)quarterCount, a, b);
      lastDetents = detents;
    }
  }

  bool raw = digitalRead(PIN_ENC_SW);
  uint32_t now = millis();
  if (raw != buttonRaw) {
    buttonRaw = raw;
    buttonChangedMs = now;
  }
  if (now - buttonChangedMs > 30 && raw != buttonStable) {
    buttonStable = raw;
    Serial.println(buttonStable == LOW ? "button: pressed" : "button: released");
  }

  delay(1);
}
