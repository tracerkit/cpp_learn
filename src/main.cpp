#include <Arduino.h>
#include <adc.h>
#include <Indication.h>
#include <LightController.h>

constexpr uint16_t LIGHT_THRES = 1000; //above this is a dark
constexpr uint16_t VOLTAGE_THRES = 2500; //below this is no voltage
Indication indication;

LightController lightController;

AdcWrapper voltageAdc;
AdcWrapper lightAdc;
const AdcSetup voltageAdcSetup = AdcSetup(7, 12, 0.2);
const AdcSetup lightAdcSetup = AdcSetup(6, 12, 0.2);

void setup() {
    Serial.begin(115200);
    indication.setUp();
    lightController.setUp();
    voltageAdc.setUp(&voltageAdcSetup);
    lightAdc.setUp(&lightAdcSetup);
    delay(500);
}

void loop() {
 float lightValue = lightAdc.readNormalizedValue();

  if(lightValue > LIGHT_THRES) {
    indication.indicate(IndicationItem::GreenLed);
  }

  float voltageValue = voltageAdc.readNormalizedValue();
  if(voltageValue < VOLTAGE_THRES) {
    indication.indicate(IndicationItem::RedLed);
  }
  if(voltageValue < VOLTAGE_THRES && lightValue > LIGHT_THRES) {
      lightController.turnOn();
  } else {
    lightController.turnOff();
  }
  delay(200);
}