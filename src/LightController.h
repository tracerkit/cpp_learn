#include <Arduino.h>

class LightController {
private:
    uint8_t _pin = 17;
public:
    LightController();
    ~LightController();
    void turnOn();
    void turnOff();
    void setUp();
};

LightController::LightController()
{
}

LightController::~LightController()
{
}

void LightController::setUp() {
    pinMode(_pin, OUTPUT);
    digitalWrite(_pin, LOW);
}

void LightController::turnOff() {
    digitalWrite(_pin, LOW);
}

void LightController::turnOn() {
    digitalWrite(_pin, HIGH);
}