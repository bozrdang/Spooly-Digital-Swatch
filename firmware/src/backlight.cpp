#include "backlight.h"

#include <lvgl.h>

#include "app_config.h"
#include "boards/board.h"
#include "hardware/panel.h"

namespace {

enum class Level : uint8_t { Full, Dim, Off };

Level level = Level::Full;
unsigned long lastActivityMs = 0;
bool swallowing = false;
bool remoteHold = false;
bool updating = false;
#if !BOARD_BACKLIGHT_PWM
uint8_t lastSoftDuty = 0xFF;
#endif

uint8_t dutyForPct(int pct) {
  if (pct <= 0) {
    return 0;
  }
  if (pct >= 100) {
    return 255;
  }
  return static_cast<uint8_t>((pct * 255 + 50) / 100);
}

void applyLevelDuty(Level lv) {
  if (lv == Level::Off) {
    panelBacklightOff();
    return;
  }
  const uint8_t duty = dutyForPct(lv == Level::Full ? config().displayFullBrightPct
                                                    : config().displayDimBrightPct);
  panelBacklightOn(duty);
  panelSetBrightness(duty);
#if !BOARD_BACKLIGHT_PWM
  // Soft-dim is applied only on LVGL flush. Force a full redraw so every
  // pixel picks up the new factor (otherwise stale strips stay bright).
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  if (!panelHasHardwareBrightness() && duty != lastSoftDuty) {
#else
  if (duty != lastSoftDuty) {
#endif
    lastSoftDuty = duty;
    if (lv_disp_get_default()) {
      lv_obj_invalidate(lv_scr_act());
    }
  }
#endif
}

void setLevel(Level next) {
  if (next == level) {
    return;
  }
  level = next;
  applyLevelDuty(level);
}

}  // namespace

void backlight_begin() {
  updating = false;
  remoteHold = false;
  swallowing = false;
  level = Level::Full;
  applyLevelDuty(level);
  lastActivityMs = millis();
}

void backlight_apply() {
  remoteHold = false;
  lastActivityMs = millis();
  level = Level::Full;
  applyLevelDuty(level);
}

void backlight_loop() {
  if (updating || remoteHold || swallowing || level == Level::Off) {
    return;
  }
  const unsigned long idle = millis() - lastActivityMs;
  const unsigned long dimMs = static_cast<unsigned long>(config().displayDimMin) * 60000UL;
  const int offMin = config().displayOffMin;
  if (offMin != kDisplayOffNever) {
    const unsigned long offMs = static_cast<unsigned long>(offMin) * 60000UL;
    if (idle >= offMs) {
      setLevel(Level::Off);
      return;
    }
  }
  if (config().displayDimMin != kDisplayOffNever && idle >= dimMs) {
    setLevel(Level::Dim);
  } else {
    setLevel(Level::Full);
  }
}

bool backlight_filter_touch(bool pressed) {
  if (swallowing) {
    if (!pressed) {
      swallowing = false;
    }
    return false;
  }
  if (pressed && level != Level::Full) {
    setLevel(Level::Full);
    lastActivityMs = millis();
    swallowing = true;
    return false;
  }
  if (pressed) {
    lastActivityMs = millis();
  }
  return true;
}

void backlight_set_remote(bool on) {
  remoteHold = true;
  lastActivityMs = millis();
  if (!on && level != Level::Off) {
    // A finger already held down when an automation switches off must not
    // immediately wake the screen or activate a hidden card.
    panelTouchCooldown();
    swallowing = true;
  }
  setLevel(on ? Level::Full : Level::Off);
}

bool backlight_is_on() { return updating || level != Level::Off; }

void backlight_update_mode(bool on) {
  if (updating == on) return;
  updating = on;
  applyLevelDuty(on ? Level::Full : level);
}
