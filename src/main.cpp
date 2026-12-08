#include <Arduino.h>
#include <crsf_proxy.h>
#include <mavlink/mavlink_reader.h>

#define CRSF_RX_PIN 16
#define CRSF_TX_PIN 17

#define CRSF_BAUD 420000

static HardwareSerial fcMavSerial(0);  // UART0 remapped to GPIO6/7
static MavlinkReader mav(fcMavSerial);

void setup() {
    Serial.begin(115200);

    mav.begin(115200, 6, 7);  // RX=GPIO6, TX=GPIO7
  mav.requestInterval(MAVLINK_MSG_ID_ATTITUDE, 10);  // 10 Hz
  mav.requestInterval(MAVLINK_MSG_ID_VFR_HUD, 5);    // 
  crsfProxyBegin(16, 17, 4, 5);  // ELRS RX/TX, FC RX/TX

  // If CH5 is in 1700..2100 us -> write 1800 us to CH8
  crsfProxyAddRule({10, 1400, 1600, 14, 1600});
    Serial.println("Listening to CRSF on Serial2...");
}

void loop() {
  crsfProxyUpdate();  // keep loop fast, no delay()

  mav.update();
  static uint32_t t = 0;
  if (millis() - t >= 500) {  // print link stats twice per second
    t = millis();
    CrsfLinkStats ls;
    if (crsfProxyGetLinkStats(ls)) {
      Serial.printf("RSSI:%d dBm LQ:%u%% SNR:%d dB ant:%u\n",
                    ls.rssiDbm(), ls.lq, ls.snr, ls.activeAntenna);
    } else {
      Serial.println("No link stats (link lost or not connected)");
    }
    if (mav.isConnected()) {
      const auto& a = mav.attitude();
      Serial.printf("yaw:%.1f roll:%.1f pitch:%.1f hdg:%d drop:%lu\n",
                    a.yawDeg, a.rollDeg, a.pitchDeg,
                    mav.hud().headingDeg, mav.droppedPackets());
    } else {
      Serial.println("No MAVLink heartbeat from FC");
    }
  }
}