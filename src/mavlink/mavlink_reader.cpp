#include "mavlink_reader.h"

MavlinkReader::MavlinkReader(HardwareSerial& port) : port_(port) {}

void MavlinkReader::begin(uint32_t baud, int rxPin, int txPin) {
  port_.begin(baud, SERIAL_8N1, rxPin, txPin);
}

void MavlinkReader::update() {
  mavlink_message_t msg;
  while (port_.available()) {
    uint8_t c = port_.read();
    if (mavlink_parse_char(MAVLINK_COMM_0, c, &msg, &status_)) {
      handleMessage(msg);
    }
  }
}

bool MavlinkReader::requestInterval(uint32_t msgId, float hz) {
  if (requestCount_ >= MAX_REQUESTS) return false;
  requests_[requestCount_++] = {msgId, hz};
  if (isConnected()) sendIntervalRequests();  // apply immediately if already linked
  return true;
}

bool MavlinkReader::isConnected(uint32_t timeoutMs) const {
  return lastHeartbeatMs_ != 0 && (millis() - lastHeartbeatMs_) < timeoutMs;
}

uint32_t MavlinkReader::droppedPackets() const {
  return mavlink_get_channel_status(MAVLINK_COMM_0)->packet_rx_drop_count;
}

void MavlinkReader::handleMessage(const mavlink_message_t& msg) {
  switch (msg.msgid) {
    case MAVLINK_MSG_ID_HEARTBEAT: {
      mavlink_heartbeat_t hb;
      mavlink_msg_heartbeat_decode(&msg, &hb);
      if (hb.autopilot == MAV_AUTOPILOT_INVALID) break;  // ignore GCS / companions

      bool reconnect = !isConnected();  // first link or FC rebooted
      fcSysId_ = msg.sysid;
      fcCompId_ = msg.compid;
      lastHeartbeatMs_ = millis();
      if (reconnect) sendIntervalRequests();
      break;
    }

    case MAVLINK_MSG_ID_ATTITUDE: {
      mavlink_attitude_t a;
      mavlink_msg_attitude_decode(&msg, &a);
      attitude_.rollDeg  = degrees(a.roll);
      attitude_.pitchDeg = degrees(a.pitch);
      float yaw = degrees(a.yaw);  // -180..180 -> 0..360
      attitude_.yawDeg = (yaw < 0) ? yaw + 360.0f : yaw;
      attitude_.updatedMs = millis();
      break;
    }

    case MAVLINK_MSG_ID_VFR_HUD: {
      mavlink_vfr_hud_t h;
      mavlink_msg_vfr_hud_decode(&msg, &h);
      hud_.headingDeg  = h.heading;
      hud_.altM        = h.alt;
      hud_.groundSpeed = h.groundspeed;
      hud_.climb       = h.climb;
      hud_.updatedMs   = millis();
      break;
    }

    default:
      break;
  }

  if (callback_) callback_(msg);  // raw access to any other message
}

void MavlinkReader::sendIntervalRequests() {
  for (uint8_t i = 0; i < requestCount_; i++) {
    float hz = requests_[i].hz;
    float intervalUs = (hz > 0) ? 1e6f / hz : -1.0f;  // -1 disables the stream
    sendCommandLong(MAV_CMD_SET_MESSAGE_INTERVAL, (float)requests_[i].msgId, intervalUs);
  }
}

void MavlinkReader::sendCommandLong(uint16_t command, float p1, float p2) {
  if (fcSysId_ == 0) return;  // target unknown until first heartbeat

  mavlink_message_t msg;
  uint8_t buf[MAVLINK_MAX_PACKET_LEN];
  mavlink_msg_command_long_pack(fcSysId_, OWN_COMP_ID, &msg,
                                fcSysId_, fcCompId_, command, 0,
                                p1, p2, 0, 0, 0, 0, 0);
  uint16_t len = mavlink_msg_to_send_buffer(buf, &msg);
  port_.write(buf, len);
}