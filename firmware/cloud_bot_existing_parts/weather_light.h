#pragma once

#include <Arduino.h>
#include "esp32-hal-rmt.h"

namespace WeatherLight {

// AI Thinker ESP32-CAM. GPIO13 is shared with microSD; this sketch leaves SD unused.
constexpr int dataPin = 13;
constexpr size_t groups = 10;  // 30 LEDs / 3 LEDs per WS2811, pending bench confirmation.
constexpr uint32_t maxRefreshGapMs = 500;
constexpr size_t frameSize = groups * 24 + 1;
static_assert(frameSize + 1 <= 4 * RMT_SYMBOLS_PER_CHANNEL_BLOCK,
              "Reserve enough RMT symbols for a whole frame and its end marker");

constexpr uint32_t off = 0x000000;
constexpr uint32_t sunny = 0x20180B;  // Warm white
constexpr uint32_t cloudy = 0x0E1011; // Soft cool white
constexpr uint32_t rainy = 0x07090C;  // Dim blue-grey

class Strip {
 public:
  bool enabled = false;
  bool fault = false;

  void update(uint32_t rgb, uint32_t now) {
    if (attempted && rgb == lastColor && uint32_t(now - lastAttempt) < maxRefreshGapMs) return;
    attempted = true;
    lastAttempt = now;
    lastColor = rgb;
    if (!ready) {
      ready = rmtInit(dataPin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_4, 20000000);
    }
    if (!ready || !rmtTransmitCompleted(dataPin)) {
      fault = true;
      return;
    }

    // WS2811 high-speed mode, MSB first, 50 ns ticks. This strip is assumed RGB.
    // If the bench test shows GRB, swap the first two channel shifts here.
    constexpr int channelShifts[] = {16, 8, 0};
    size_t index = 0;
    for (size_t group = 0; group < groups; ++group) {
      for (int shift : channelShifts) {
        for (int bit = 7; bit >= 0; --bit) {
          const bool one = (rgb >> (shift + bit)) & 1;
          auto &symbol = frame[index++];
          symbol.level0 = 1;
          symbol.duration0 = one ? 12 : 5;
          symbol.level1 = 0;
          symbol.duration1 = 25 - symbol.duration0;
        }
      }
    }
    frame[index].level0 = frame[index].level1 = 0;
    frame[index].duration0 = frame[index].duration1 = 3000;  // 300 us latch.
    fault = !rmtWrite(dataPin, frame, frameSize, 20);
  }

 private:
  bool ready = false;
  bool attempted = false;
  uint32_t lastAttempt = 0;
  uint32_t lastColor = off;
  rmt_data_t frame[frameSize]{};
};

}  // namespace WeatherLight
