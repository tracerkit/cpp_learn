#include <crsf_reader.h>
#include <HardwareSerial.h>
#include <AlfredoCRSF.h>

#define CRSF_BAUD 420000

static HardwareSerial crsfSerial(2);
static AlfredoCRSF crsf;

void crsfBegin(int txPin, int rxPin) {
    crsfSerial.begin(CRSF_BAUD, SERIAL_8N1, rxPin, txPin);
    crsf.begin(crsfSerial);
    // crsfSerial.begin(420000, SERIAL_8N1, 16, 17);
}

void crsfUpdate() {
    crsf.update();
}

int crsfChannel(uint8_t channelNumber) {
    // return 0;
    return crsf.getChannel(channelNumber);
}

bool crsfLinkUp() {
    return crsf.isLinkUp();
    // return true;
}

void testLoop() {
     static uint8_t prev2 = 0, prev1 = 0;
  static uint32_t bytes = 0, rc = 0, link = 0, t = 0;

  while (crsfSerial.available()) {
    uint8_t b = crsfSerial.read();
    bytes++;
    // CRSF header: sync 0xC8, length, type
    if (prev2 == 0xC8 && prev1 == 0x18 && b == 0x16) rc++;    // RC channels
    if (prev2 == 0xC8 && prev1 == 0x0C && b == 0x14) link++;  // link statistics
    prev2 = prev1;
    prev1 = b;
  }

  if (millis() - t > 1000) {
    Serial.printf("bytes/s=%lu rc/s=%lu link/s=%lu\n", bytes, rc, link);
    bytes = rc = link = 0;
    t = millis();
  }
}

CrsfLinkInfo crsfLinkInfo() {
  const crsfLinkStatistics_t* ls = crsf.getLinkStatistics();
  CrsfLinkInfo info;
  info.lq = ls->uplink_Link_quality;
  // RSSI is sent as dBm * -1; take the currently active antenna
  uint8_t raw = (ls->active_antenna == 0) ? ls->uplink_RSSI_1 : ls->uplink_RSSI_2;
  info.rssiDbm = -(int16_t)raw;
  info.snr = ls->uplink_SNR;
  return info;
}