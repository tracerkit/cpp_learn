#include <Arduino.h>


constexpr uint8_t LED_RED = 15;
constexpr uint8_t LED_YELLOW = 16;
constexpr uint8_t BUTTON_EXT_PIN = 21;
constexpr uint8_t BUTTON_INT_PIN = 0;
constexpr uint8_t PT_PIN = 4;
constexpr uint8_t RES = 8;
constexpr uint32_t FREQ = 5000;

constexpr uint32_t TURN_OFF = 0;
constexpr uint32_t TURN_ON = 150;

enum class LedMode {
  SameTime, OneByOne, TurnOff
};

LedMode mode;

void blinkSameTime() {
    ledcWrite(LED_YELLOW, TURN_ON);
    ledcWrite(LED_RED, TURN_ON);
    delay(500);
    ledcWrite(LED_YELLOW, TURN_OFF);
    ledcWrite(LED_RED, TURN_OFF);
}

void blinkOneByOne() {
    ledcWrite(LED_YELLOW, TURN_ON);
    delay(1000);
    ledcWrite(LED_YELLOW, TURN_OFF);
    ledcWrite(LED_RED, TURN_ON);
    delay(1000);
    ledcWrite(LED_RED, TURN_OFF);
}

void turnOff() {
  ledcWrite(LED_RED, 0);
  ledcWrite(LED_YELLOW, 0);
}

void onExternalPressed() {
  Serial.println("External interrupt");
  mode = LedMode::SameTime;
}

void onInternalPressed() {
  Serial.println("Internal interrupt");
  mode = LedMode::OneByOne;
}

void setup() {
    Serial.begin(115200);
    pinMode(BUTTON_EXT_PIN, INPUT_PULLUP);
    pinMode(BUTTON_INT_PIN, INPUT);

    pinMode(LED_RED, OUTPUT);
    pinMode(LED_YELLOW, OUTPUT);
    ledcAttach(LED_RED, FREQ, RES);
    ledcAttach(LED_YELLOW, FREQ, RES);

    mode = LedMode::TurnOff;

    attachInterrupt(digitalPinToInterrupt(BUTTON_EXT_PIN), onExternalPressed, FALLING);
    attachInterrupt(digitalPinToInterrupt(BUTTON_INT_PIN), onInternalPressed, FALLING);

    Serial.println("Setup success!");
}

void loop() {

    Serial.println("MOde is");
    Serial.println(static_cast<int>(mode));
    
    switch (mode)
    {
    case LedMode::TurnOff:
        turnOff();
      break;
    case LedMode::OneByOne:
        blinkOneByOne();
      break;
    case LedMode::SameTime:
        blinkSameTime();    
      break;
    default:
      Serial.println("Defaut");

    }
    delay(500);
}