# InTrack: Indoor Positioning with ESP32

GPS doesn't work indoors. InTrack measures the distance between ESP32 boards from the time a radio packet takes to travel between them. With the distance from a device to three or more fixed boards (anchors), you can work out where the device is (trilateration).

This repo covers the first step: measuring the distance between two boards with **two-way ranging**, on real hardware over ESP-NOW and in a Wokwi simulation.

## How two-way ranging works

```
 Initiator (tag)                      Responder (anchor)
 T1  ──── poll (0x01) ───────────────▶  T2
                                        │ turnaround
 T4  ◀─────────────── reply (0x02) ────  T3
     ◀────────── value of (T3 - T2) ───
```

The responder's turnaround time is subtracted, so only time in the air is left:

```
time of flight = ((T4 - T1) - (T3 - T2)) / 2
distance       = time of flight × speed of light
```

Each board uses its own clock, so the two boards never need to be synchronised.

## Two versions

### 1. Hardware: ESP-NOW on two ESP32 boards (`hardware-espnow/`)

- **Boards:** 2 × ESP32 Dev Module, Arduino IDE 2.x, Arduino-ESP32 core 3.x
- **Link:** ESP-NOW, Espressif's connectionless peer-to-peer protocol (no router needed)
- **Timestamps:** the CPU cycle counter (`ESP.getCycleCount()`). At 240 MHz one cycle is about 4.17 ns.

Setup:
1. Flash any sketch that prints `WiFi.macAddress()` to each board and note both MAC addresses.
2. Put the responder's MAC in `receiverAddress[]` in `initiator.ino`, and the initiator's MAC in `transmitterAddress[]` in `responder.ino`.
3. Flash both boards and open the initiator's Serial Monitor at 115200 baud.

In the code the timestamps are called `t1`/`t4` in lower case, because `T0`–`T9` are already defined as touch-pin constants on ESP32 boards and `uint32_t T1` won't compile.

| ![Responder sketch in Arduino IDE](docs/images/responder-sketch-arduino-ide.jpeg) | ![Reading the board's MAC address](docs/images/serial-monitor-mac-address.jpeg) |
|---|---|
| Responder sketch on an ESP32 Dev Module | Reading the responder's MAC address over serial |

### 2. Simulation: UDP responder in Wokwi (`simulation-wokwi/`)

**[Open in Wokwi](https://wokwi.com/projects/461079027070532609)**

An ESP32-C3 joins Wokwi's virtual Wi-Fi and answers `FTM_PING` packets over UDP with its timestamps and an `FTM_REPLY` marker. It adds a fixed `delayMicroseconds()` to stand in for distance. This let us test the message format and the arithmetic before using real boards.

## What we learned

- **Light travels about 30 cm per nanosecond.** Across a 10 m room the time of flight is about 33 ns, which is roughly 8 CPU cycles at 240 MHz.
- **These timestamps are taken in software**, inside ESP-NOW callbacks. So they include the time each packet spends in the Wi-Fi stack on both boards. That time varies by microseconds, which is thousands of cycles, and it buries the few nanoseconds of real flight time.
- **T3 is not the moment the packet leaves the antenna.** It is recorded when `esp_now_send()` returns, which only means the packet has been queued.

In short, two-way ranging with software timestamps can't resolve distances at room scale. The timestamps have to come from the radio hardware.

## Next steps

- **Wi-Fi FTM (IEEE 802.11mc):** the ESP32-S2, S3, C3 and C6 timestamp frames in radio hardware, and Espressif provides FTM examples for both ESP-IDF and Arduino. The original ESP32 used here doesn't support FTM, so this needs new boards. The Wokwi simulation already names its packets after FTM.
- **UWB modules** (e.g. Qorvo DW1000/DW3000) if better accuracy is needed.
- **Trilateration:** range against three or more anchors and solve for position.

## Repo layout

```
hardware-espnow/
  initiator/initiator.ino    tag: sends polls, computes distance
  responder/responder.ino    anchor: replies and reports its turnaround time
simulation-wokwi/
  responder/sketch.ino       UDP "FTM_PING" responder (ESP32-C3)
  responder/diagram.json
docs/images/                 photos from hardware testing
```

## Team

Saishree Taluri, M Madhan
