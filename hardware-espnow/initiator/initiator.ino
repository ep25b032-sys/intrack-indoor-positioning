// InTrack - ESP-NOW two-way ranging, INITIATOR (tag) side
//
// Sends a 1-byte poll to the responder every 500 ms and timestamps it (t1).
// When the 0x02 reply arrives it timestamps that too (t4). The responder
// then sends its own turnaround time (T3 - T2), so
//
//   round trip in the air = (t4 - t1) - (T3 - T2)
//   time of flight        = round trip / 2
//   distance              = time of flight * speed of light
//
// Board: ESP32 Dev Module (Arduino-ESP32 core 3.x)
//
// Timestamps are named t1/t4 (lower case) because T0-T9 are already
// defined as touch-pin constants on ESP32 boards.
//
// NOTE: the receive callback and the distance calculation in loop() were
// filled in when this sketch was put on GitHub, because the saved copy
// declared t4 and diff_T3_T2 but did not include them.

#include <esp_now.h>
#include <WiFi.h>

// MAC address of the responder board (read from its Serial Monitor)
uint8_t receiverAddress[] = {0xD4, 0xE9, 0xF4, 0xA4, 0xF8, 0xC0};

uint32_t t1, t4;
volatile bool responseReceived = false;
volatile uint32_t diff_T3_T2 = 0;

void onDataRecv(const esp_now_recv_info *recv_info, const uint8_t *data, int len) {
  if (len == 1 && data[0] == 0x02) {      // reply to our poll
    t4 = ESP.getCycleCount();
  } else if (len == 4) {                  // responder's turnaround time
    uint32_t d;
    memcpy(&d, data, 4);
    diff_T3_T2 = d;
    responseReceived = true;
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_register_recv_cb(onDataRecv);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, receiverAddress, 6);
  esp_now_add_peer(&peerInfo);
}

void loop() {
  responseReceived = false;
  uint8_t poll = 0x01;
  t1 = ESP.getCycleCount();
  esp_now_send(receiverAddress, &poll, 1);

  // wait up to 100 ms for the reply and the turnaround time
  uint32_t start = millis();
  while (!responseReceived && millis() - start < 100) {
    delay(1);
  }

  if (responseReceived) {
    uint32_t roundTrip = (t4 - t1) - diff_T3_T2;            // CPU cycles
    double cyclesPerSecond = getCpuFrequencyMhz() * 1e6;
    double tof_ns = (roundTrip / 2.0) / cyclesPerSecond * 1e9;
    double distance_m = tof_ns * 1e-9 * 299792458.0;
    Serial.printf("t4-t1=%u  T3-T2=%u  air=%u cycles  ToF=%.1f ns  d=%.1f m\n",
                  t4 - t1, (uint32_t)diff_T3_T2, roundTrip, tof_ns, distance_m);
  } else {
    Serial.println("no reply");
  }

  delay(500); // Wait for next measurement
}
