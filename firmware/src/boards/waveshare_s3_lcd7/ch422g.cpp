#include "ch422g.h"

namespace ch422g {

static constexpr uint8_t REG_MODE = 0x24;
static constexpr uint8_t REG_OUTPUTS = 0x38;
static constexpr uint8_t MODE_IO_OUTPUT = 0x01;

static TwoWire *s_wire = nullptr;
static uint8_t s_levels = 0;
#if defined(BOARD_WAVESHARE_S3_LCD7B)
// Type B ships with two known expander variants. The CH422G responds
// at 0x38; the CH32V003 uses register+data writes to address 0x24.
static bool s_pwm = false;
static int s_last_pwm = -1;
static bool probe(uint8_t addr) {
  s_wire->beginTransmission(addr);
  return s_wire->endTransmission() == 0;
}
static bool mcuWrite(uint8_t reg, uint8_t value) {
  s_wire->beginTransmission(0x24);
  s_wire->write(reg);
  s_wire->write(value);
  return s_wire->endTransmission() == 0;
}
bool hasPwm() { return s_pwm; }
bool brightness(uint8_t level) {
  if (!s_pwm) return false;
  // The vendor PWM signal is inverted. Limit the register to 97%
  // as in its demo. The independent DISP line provides true off.
  const uint8_t value = level < 8 ? 247 : 255 - level;
  if (s_last_pwm == value) return true;
  if (!mcuWrite(0x05, value)) return false;
  s_last_pwm = value;
  return true;
}
#endif

static bool writeReg(uint8_t reg, uint8_t value) {
  if (!s_wire) {
    return false;
  }
  s_wire->beginTransmission(reg);
  s_wire->write(value);
  return s_wire->endTransmission() == 0;
}

bool begin(TwoWire &wire, uint8_t initial_levels) {
  s_wire = &wire;
  s_levels = initial_levels;
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  s_pwm = false;
  s_last_pwm = -1;
  if (!probe(REG_OUTPUTS)) {
    // CH32V003: configure only board-owned pins (IO1..6) as outputs.
    // Preload outputs before enabling their drivers, keeping DISP off,
    // USB selected, SD deselected, and resets asserted.
    s_pwm = probe(0x24);
    if (!s_pwm) return false;
    const bool latched = mcuWrite(0x03, s_levels);
    const bool mode = mcuWrite(0x02, 0x7e);
    const bool output = mcuWrite(0x03, s_levels);
    return latched && mode && output && brightness(255);
  }
#endif
  const bool levels_ok = writeReg(REG_OUTPUTS, s_levels);
  const bool mode_ok = writeReg(REG_MODE, MODE_IO_OUTPUT);
  return levels_ok && mode_ok;
}

bool write(uint8_t pin, bool level) {
  if (level) {
    s_levels |= static_cast<uint8_t>(1u << pin);
  } else {
    s_levels &= static_cast<uint8_t>(~(1u << pin));
  }
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  if (s_pwm) return mcuWrite(0x03, s_levels);
#endif
  return writeReg(REG_OUTPUTS, s_levels);
}

}
