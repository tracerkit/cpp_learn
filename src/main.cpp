#include <Arduino.h>
#include <crsf_reader.h>

#define CRSF_RX_PIN 16
#define CRSF_TX_PIN 17

#define CRSF_BAUD 420000

void setup() {
    Serial.begin(115200);
   crsfBegin(CRSF_TX_PIN, CRSF_RX_PIN); // RX=GPIO16, TX=GPIO17
// Serial2.begin(CRSF_BAUD, SERIAL_8N1, 16, 17);
    Serial.println("Listening to CRSF on Serial2...");
}

void loop() {
crsfUpdate();
  if (crsfLinkUp()) {
    
  }
  Serial.printf("CH1:%d CH2:%d CH3:%d CH4:%d\n CH5:%d\n CH6:%d\n",
                  crsfChannel(1), crsfChannel(2),
                  crsfChannel(3), crsfChannel(4), crsfChannel(5), crsfChannel(6));

  CrsfLinkInfo li = crsfLinkInfo();
  Serial.printf("LQ:%u%% RSSI:%d dBm SNR:%d dB\n", li.lq, li.rssiDbm, li.snr);
  delay(400);
}