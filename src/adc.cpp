#include <adc.h>
#include <Arduino.h>


AdcWrapper::AdcWrapper(){}

void AdcWrapper::setUp(const AdcSetup* setup) {
    _setUp = setup;
    analogReadResolution(_setUp->RESOLUTION);
    analogSetPinAttenuation(_setUp->LDR_PIN, ADC_11db);
}

float AdcWrapper::readRawValue() {
    return analogRead(_setUp->LDR_PIN);
}

float AdcWrapper::readNormalizedValue() {
    float currentReading = analogRead(_setUp->LDR_PIN);
    if(!hasReading) {
        evReading = currentReading;
        hasReading = true;
    } else {
        evReading = (_setUp->ALPHA * currentReading) + ((1.0f - _setUp->ALPHA) * evReading);
    }
    return evReading;
}