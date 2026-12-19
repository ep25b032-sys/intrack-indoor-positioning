// InTrack - ESP-NOW two-way ranging, RESPONDER (anchor) side
//
// Waits for a 1-byte poll (0x01) from the initiator, answers immediately
// with 0x02, and then sends its own turnaround time (T3 - T2) in CPU
// cycles so the initiator can subtract it from the round trip.
//
// Board: ESP32 Dev Module (Arduino-ESP32 core 3.x)

#include <esp_now.h>
#include <WiFi.h>

// MAC address of the initiator board. Replace with your own
// (print it with WiFi.macAddress() on that board).
uint8_t transmitterAddress[] = {0x20, 0xE7, 0xC8, 0xB4, 0x38, 0x48};

void onDataRecv(const esp_now_recv_info *recv_info, const uint8_t *data, int len) {
  uint32_t T2 = ESP.getCycleCount();          // poll received

  if (len == 1) { // It's a Poll
    uint8_t resp = 0x02;
    // Reply to exactly the device that sent the poll
    esp_now_send(recv_info->src_addr, &resp, 1);
    uint32_t T3 = ESP.getCycleCount();        // response handed to the radio

    uint32_t diff = T3 - T2;                  // responder turnaround, in cycles
    esp_now_send(recv_info->src_addr, (uint8_t *) &diff, 4);
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_register_recv_cb(onDataRecv);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, transmitterAddress, 6);
  esp_now_add_peer(&peerInfo);
}

void loop() {}
