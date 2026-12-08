#include "crsf_proxy.h"
#include <HardwareSerial.h>

#define CRSF_BAUD        420000
#define CRSF_SYNC        0xC8
#define CRSF_TYPE_RC     0x16
#define CRSF_RC_LEN      0x18   // type + 22 payload + crc
#define CRSF_MAX_FRAME   64

static HardwareSerial elrsSerial(1);
static HardwareSerial fcSerial(2);

static uint8_t buf[CRSF_MAX_FRAME];
static uint8_t pos = 0;

#define CRSF_TYPE_LINK   0x14
#define CRSF_LINK_LEN    0x0C   // type + 10 payload + crc
#define MAX_RULES        8

static ChannelRule rules[MAX_RULES];
static uint8_t ruleCount = 0;
static CrsfLinkStats linkStats = {};

bool crsfProxyAddRule(const ChannelRule& r) {
  if (ruleCount >= MAX_RULES) return false;
  if (r.srcCh < 1 || r.srcCh > 16 || r.dstCh < 1 || r.dstCh > 16) return false;
  rules[ruleCount++] = r;
  return true;
}

bool crsfProxyGetLinkStats(CrsfLinkStats& out, uint32_t maxAgeMs) {
  if (linkStats.updatedMs == 0) return false;               // never received
  if (millis() - linkStats.updatedMs > maxAgeMs) return false;  // stale
  out = linkStats;
  return true;
}

static void applyRules(uint16_t* ch) {
  uint16_t orig[16];
  memcpy(orig, ch, sizeof(orig));  // evaluate conditions on original values only
  for (uint8_t i = 0; i < ruleCount; i++) {
    const ChannelRule& r = rules[i];
    int us = crsfToUs(orig[r.srcCh - 1]);
    if (us >= r.minUs && us <= r.maxUs) {
      ch[r.dstCh - 1] = usToCrsf(r.valueUs);
    }
  }
}

static void parseLinkStats(const uint8_t* p) {
  linkStats.rssi1Dbm      = -(int16_t)p[0];  // sent as dBm * -1
  linkStats.rssi2Dbm      = -(int16_t)p[1];
  linkStats.lq            = p[2];
  linkStats.snr           = (int8_t)p[3];
  linkStats.activeAntenna = p[4];
  linkStats.rfMode        = p[5];
  linkStats.txPower       = p[6];
  linkStats.updatedMs     = millis();
}

// CRC8 DVB-S2, poly 0xD5, over type + payload
static uint8_t crc8(const uint8_t* d, uint8_t len) {
  uint8_t crc = 0;
  for (uint8_t i = 0; i < len; i++) {
    crc ^= d[i];
    for (uint8_t j = 0; j < 8; j++)
      crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0xD5) : (uint8_t)(crc << 1);
  }
  return crc;
}

// 22 bytes -> 16 x 11-bit channels, little-endian bit order
static void unpackChannels(const uint8_t* p, uint16_t* ch) {
  uint32_t bits = 0;
  uint8_t nbits = 0, idx = 0;
  for (uint8_t i = 0; i < 22 && idx < 16; i++) {
    bits |= (uint32_t)p[i] << nbits;
    nbits += 8;
    while (nbits >= 11 && idx < 16) {
      ch[idx++] = bits & 0x7FF;
      bits >>= 11;
      nbits -= 11;
    }
  }
}

// 16 x 11-bit channels -> 22 bytes
static void packChannels(const uint16_t* ch, uint8_t* p) {
  uint32_t bits = 0;
  uint8_t nbits = 0, out = 0;
  for (uint8_t i = 0; i < 16; i++) {
    bits |= (uint32_t)(ch[i] & 0x7FF) << nbits;
    nbits += 11;
    while (nbits >= 8) {
      p[out++] = bits & 0xFF;
      bits >>= 8;
      nbits -= 8;
    }
  }
}

static void handleFrame(uint8_t* f, uint8_t len) {
 if (crc8(&f[2], f[1] - 1) != f[len - 1]) return;  // drop corrupted frame

  if (f[2] == CRSF_TYPE_RC && f[1] == CRSF_RC_LEN) {
    uint16_t ch[16];
    unpackChannels(&f[3], ch);
    applyRules(ch);
    packChannels(ch, &f[3]);
    f[len - 1] = crc8(&f[2], f[1] - 1);  // recalc crc after modification
  } else if (f[2] == CRSF_TYPE_LINK && f[1] == CRSF_LINK_LEN) {
    parseLinkStats(&f[3]);  // read only, frame forwarded untouched
  }
  fcSerial.write(f, len);
}

static void parseByte(uint8_t b) {
  if (pos == 0 && b != CRSF_SYNC) return;  // wait for sync byte
  buf[pos++] = b;
  if (pos == 2 && (b < 2 || b > CRSF_MAX_FRAME - 2)) {  // invalid length
    pos = 0;
    return;
  }
  if (pos >= 2 && pos == buf[1] + 2) {  // full frame received
    handleFrame(buf, pos);
    pos = 0;
  }
}

void crsfProxyBegin(int rxElrs, int txElrs, int rxFc, int txFc) {
  elrsSerial.begin(CRSF_BAUD, SERIAL_8N1, rxElrs, txElrs);
  fcSerial.begin(CRSF_BAUD, SERIAL_8N1, rxFc, txFc);
}

void crsfProxyUpdate() {
  // Receiver -> FC: parse, modify RC frames, forward everything valid
  while (elrsSerial.available()) parseByte(elrsSerial.read());

  // FC -> receiver: telemetry passthrough, untouched
  while (fcSerial.available()) elrsSerial.write(fcSerial.read());
}