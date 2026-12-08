#pragma once
#include <Arduino.h>

struct ChannelRule {
  uint8_t srcCh;    // channel to watch, 1..16
  int     minUs;    // condition range, inclusive
  int     maxUs;
  uint8_t dstCh;    // channel to override, 1..16
  int     valueUs;  // value written to dstCh when condition is true
};

struct CrsfLinkStats {
  int16_t  rssi1Dbm;      // uplink RSSI antenna 1, dBm
  int16_t  rssi2Dbm;      // uplink RSSI antenna 2, dBm
  uint8_t  lq;            // uplink link quality, %
  int8_t   snr;           // uplink SNR, dB
  uint8_t  activeAntenna; // 0 or 1
  uint8_t  rfMode;        // packet rate enum
  uint8_t  txPower;       // TX power enum
  uint32_t updatedMs;     // millis() of last received frame

  int16_t rssiDbm() const { return activeAntenna == 0 ? rssi1Dbm : rssi2Dbm; }
};

void crsfProxyBegin(int rxElrs, int txElrs, int rxFc, int txFc);
void crsfProxyUpdate();  // call from loop() without delays

bool crsfProxyAddRule(const ChannelRule& rule);  // false if rule invalid or table full

// Copies latest link stats; false if none received within maxAgeMs
bool crsfProxyGetLinkStats(CrsfLinkStats& out, uint32_t maxAgeMs = 1000);

inline int crsfToUs(uint16_t v) { return ((int)v - 992) * 5 / 8 + 1500; }
inline uint16_t usToCrsf(int us) { return (uint16_t)((us - 1500) * 8 / 5 + 992); }