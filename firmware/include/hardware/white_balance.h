#pragma once
#include <stdint.h>

// A display-only RGB565 transform. Leave source colors untouched and combine
// white balance with the existing software dimming in small lookup tables.
namespace white_balance {
constexpr int count = 5;
inline int normalize(int level) { return level >= 0 && level < count ? level : 0; }
inline const char *name(int level) {
  static const char *const names[] = {"Default", "Slightly warm", "Warm", "Warmer", "Very warm"};
  return names[normalize(level)];
}
struct Transform {
  uint16_t red[32]{}, green[64]{}, blue[32]{};
  int level = -1;
  uint8_t brightness = 255;
  bool identity = true;

  void set(int preset, uint8_t duty) {
    preset = normalize(preset);
    if (level == preset && brightness == duty) return;
    level = preset;
    brightness = duty;
    identity = level == 0 && duty == 255;
    // Increasing warmth: keep red and gradually reduce green/blue.
    // The coefficients are starting points, not measured panel profiles.
    static constexpr uint8_t gains[count][3] = {
      {255,255,255}, {255,248,240}, {255,241,224}, {255,237,216}, {255,230,200}
    };
    // Existing dim floor = 25%; use fixed point and round to nearest.
    const uint32_t dim = 255u + 3u * duty;
    constexpr uint32_t denominator = 1020u * 255u;
    auto channel = [&](uint32_t x, int c) {
      return (x * dim * gains[level][c] + denominator / 2u) / denominator;
    };
    for (int i = 0; i < 32; ++i) {
      red[i] = static_cast<uint16_t>(channel(i,0) << 11);
      blue[i] = static_cast<uint16_t>(channel(i,2));
    }
    for (int i = 0; i < 64; ++i)
      green[i] = static_cast<uint16_t>(channel(i,1) << 5);
  }
  inline uint16_t pixel(uint16_t p) const {
    return red[p >> 11] | green[(p >> 5) & 63] | blue[p & 31];
  }
};
}
