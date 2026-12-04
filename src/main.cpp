#include <Arduino.h>
constexpr uint8_t LED_RED = 15;
constexpr uint8_t LED_YELLOW = 16;
constexpr uint8_t BUTTON_PIN = 21;
constexpr uint8_t PT_PIN = 4;
constexpr uint8_t RES = 8;


void setup() {
    Serial.begin(115200);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    analogReadResolution(RES);
    Serial.println("Setup success!");
}

void loop() {
    int buttonState = digitalRead(BUTTON_PIN);
    uint8_t pt_pin_value = analogRead(PT_PIN);

    Serial.println("Button state:");
    Serial.println(buttonState);
    Serial.println("Pot state:");
    Serial.println(pt_pin_value);

    // if(buttonState == LOW) {
    //   rgbLedWrite(LED, pt_pin_value, 0, 0);
    // } else {
    //   rgbLedWrite(LED, 0, 0, 0);
    // }
    delay(500);
}

// for (uint8_t i = 0; i < 255; ++i){ ledcWrite(BREADBOARD_LED, i); delay(5); }
//     for (uint8_t i = 255; i > 0; --i){ ledcWrite(BREADBOARD_LED, i); delay(5); }