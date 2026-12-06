#pragma once
#include <Arduino.h>

void crsfBegin(int txPin, int rxPin);

void crsfUpdate();

int crsfChannel(uint8_t channelNumber);

bool crsfLinkUp();

void testLoop();

struct CrsfLinkInfo {
  uint8_t lq;       // uplink link quality, %
  int16_t rssiDbm;  // uplink RSSI of active antenna, dBm (negative)
  int8_t  snr;      // uplink SNR, dB
};

CrsfLinkInfo crsfLinkInfo();
