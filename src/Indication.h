#include <stdint.h>
#include <Arduino.h>
#include <map>

enum class IndicationItem {
    RedLed, GreenLed
};

class Indication
{
private:
    void blinkLed(uint8_t ledPin);
    std::map<IndicationItem, uint8_t> pins = {
        {IndicationItem::RedLed, 16},
        {IndicationItem::GreenLed, 15},
    };
public:
    Indication();
    ~Indication();
    void indicate(IndicationItem item);
    void setUp();
};

Indication::Indication()
{
}

Indication::~Indication()
{
}

void Indication::setUp() {
    for(const auto& [item, pin]: pins) {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
    }    
}

void Indication::indicate(IndicationItem item) {
    auto pin = pins.find(item);
    if(pin != pins.end()) {
        blinkLed(pin->second);
    }
}

 void Indication::blinkLed(uint8_t ledPin) {
    for(uint8_t i = 0; i < 5; i++) {
        digitalWrite(ledPin, HIGH);
        delay(20);
        digitalWrite(ledPin, LOW);
        delay(20);
    }
}