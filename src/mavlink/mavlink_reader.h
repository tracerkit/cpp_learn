#pragma once
#include <Arduino.h>
#include <ardupilotmega/mavlink.h>

class MavlinkReader {
public:
  struct Attitude {
    float rollDeg;
    float pitchDeg;
    float yawDeg;        // 0..360
    uint32_t updatedMs;  // 0 = never received
  };

  struct Hud {
    int16_t headingDeg;  // 0..359
    float altM;
    float groundSpeed;   // m/s
    float climb;         // m/s
    uint32_t updatedMs;
  };

  using MessageCallback = void (*)(const mavlink_message_t& msg);

  explicit MavlinkReader(HardwareSerial& port);

  void begin(uint32_t baud, int rxPin, int txPin);
  void update();  // call from loop() without delays

  // Queue a stream request; sent on (re)connect via SET_MESSAGE_INTERVAL
  bool requestInterval(uint32_t msgId, float hz);

  void setCallback(MessageCallback cb) { callback_ = cb; }

  bool isConnected(uint32_t timeoutMs = 3000) const;
  uint8_t fcSystemId() const { return fcSysId_; }
  uint32_t droppedPackets() const;

  const Attitude& attitude() const { return attitude_; }
  const Hud& hud() const { return hud_; }

private:
  static const uint8_t MAX_REQUESTS = 8;
  static const uint8_t OWN_COMP_ID = MAV_COMP_ID_ONBOARD_COMPUTER;

  struct Request {
    uint32_t msgId;
    float hz;
  };

  void handleMessage(const mavlink_message_t& msg);
  void sendIntervalRequests();
  void sendCommandLong(uint16_t command, float p1, float p2);

  HardwareSerial& port_;
  mavlink_status_t status_ = {};
  Request requests_[MAX_REQUESTS] = {};
  uint8_t requestCount_ = 0;
  uint8_t fcSysId_ = 0;
  uint8_t fcCompId_ = 0;
  uint32_t lastHeartbeatMs_ = 0;
  Attitude attitude_ = {};
  Hud hud_ = {};
  MessageCallback callback_ = nullptr;
};