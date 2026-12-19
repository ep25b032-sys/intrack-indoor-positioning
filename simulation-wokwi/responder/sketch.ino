#include <WiFi.h>
#include <WiFiUdp.h>

const char* ssid = "Wokwi-GUEST";
const char* pass = "";

WiFiUDP udp;
const int udpPort = 8888;

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, pass);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n=== RESPONDER READY ===");
  Serial.println("My IP: " + WiFi.localIP().toString());
  udp.begin(udpPort);
  Serial.println("UDP listening on port 8888");
}

void loop() {
  int packetSize = udp.parsePacket();
  if (packetSize > 0) {
    Serial.printf("Packet received! Size: %d bytes from %s\n", packetSize, udp.remoteIP().toString().c_str());

    // Read the entire packet
    uint8_t buffer[64];
    int len = udp.read(buffer, sizeof(buffer));
    buffer[len] = '\0';

    // Check if it contains FTM_PING
    if (strstr((char*)buffer, "FTM_PING") != nullptr) {
      // Find the t1 value (it's sent as 4 bytes before or after the string)
      uint32_t t1 = 0;
      // Try to read t1 from the beginning
      if (len >= 4) {
        memcpy(&t1, buffer, 4);
      }

      uint32_t t2 = micros();

      // Simulate processing + "distance" delay
      delayMicroseconds(1500);   // Change this number to simulate different distances

      uint32_t t3 = micros();

      // Send reply
      udp.beginPacket(udp.remoteIP(), udpPort);
      udp.write((uint8_t*)&t1, sizeof(t1));
      udp.write((uint8_t*)&t2, sizeof(t2));
      udp.write((uint8_t*)&t3, sizeof(t3));
      udp.print("FTM_REPLY");
      udp.endPacket();

      Serial.printf("✅ Replied to FTM_PING | t1=%u | delay=%u us\n", t1, t3 - t2);
    } else {
      Serial.println("Received unknown packet: " + String((char*)buffer));
    }
  }
}
