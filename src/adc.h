#include <stdint.h>
struct AdcSetup
{
    const uint8_t LDR_PIN = 0;
    const uint8_t RESOLUTION = 0;
    const float ALPHA = 0.2;
};


class AdcWrapper {
public:
    AdcWrapper();
    void setUp(const AdcSetup* setUp);
    float readRawValue();
    float readNormalizedValue();
private:
    const AdcSetup* _setUp;
    float evReading = 0;
    bool hasReading = false; 
};
