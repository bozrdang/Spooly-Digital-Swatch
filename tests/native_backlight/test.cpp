#include "backlight.h"
#include "app_config.h"
#include "hardware/panel.h"
#include <cassert>
#include <iostream>

static unsigned long clockMs = 0;
static bool lit = false;
static uint8_t duty = 0;
static int cooldowns = 0;
unsigned long millis() { return clockMs; }
void panelBacklightOff() { lit = false; }
void panelBacklightOn(uint8_t brightness) { lit = true; duty = brightness; }
void panelSetBrightness(uint8_t brightness) { duty = brightness; }
#if defined(BOARD_WAVESHARE_S3_LCD7B)
bool panelHasHardwareBrightness() { return true; }
#endif
void panelTouchCooldown(unsigned long) { ++cooldowns; }
AppConfig &config() { static AppConfig c; return c; }

int main() {
  config().displayDimMin = 5;
  config().displayOffMin = 15;
  backlight_begin();
  assert(lit && backlight_is_on() && duty == 255);
  clockMs += 5 * 60000UL;
  backlight_loop();
  assert(lit && backlight_is_on() && duty == 51);
  clockMs += 10 * 60000UL;
  backlight_loop();
  assert(!lit && !backlight_is_on());
  assert(!backlight_filter_touch(true)); // wake tap swallowed
  assert(lit && backlight_is_on() && duty == 255);
  assert(!backlight_filter_touch(false));
  assert(backlight_filter_touch(true));
  backlight_filter_touch(false);

  backlight_set_remote(false); // only the backlight is cut
  assert(!lit && !backlight_is_on() && cooldowns == 1);
  assert(!backlight_filter_touch(true)); // held finger can't wake it
  assert(!backlight_filter_touch(false));
  clockMs += 60 * 60000UL;
  backlight_loop();
  assert(!lit && !backlight_is_on());
  backlight_set_remote(true);
  assert(lit && backlight_is_on() && duty == 255);
  clockMs += 60 * 60000UL;
  backlight_loop(); // motion automation is in charge, not idle timer
  assert(lit && backlight_is_on() && duty == 255);
  backlight_set_remote(false);
  backlight_set_remote(false);
  assert(cooldowns == 2 && !lit && !backlight_is_on());
  assert(!backlight_filter_touch(false));
  assert(!backlight_filter_touch(true)); // if HA offline, tap wakes
  assert(lit && backlight_is_on());
  assert(!backlight_filter_touch(true)); // not delivered to UI
  assert(!backlight_filter_touch(false));
  assert(backlight_filter_touch(true)); // subsequent tap works
  backlight_filter_touch(false);
  clockMs += 60 * 60000UL;
  backlight_loop();
  assert(lit && backlight_is_on()); // manual wake holds until next HA action
  backlight_set_remote(false);
  backlight_begin(); // reboot restores default automatic timers
  assert(lit && backlight_is_on());
  clockMs += 15 * 60000UL;
  backlight_loop();
  assert(!lit && !backlight_is_on());
  backlight_set_remote(true);
  backlight_apply(); // applying brightness restores normal idle timers
  clockMs += 15 * 60000UL;
  backlight_loop();
  assert(!lit && !backlight_is_on());
  config().displayDimMin=0;config().displayOffMin=0;backlight_begin();
  clockMs+=120*60000UL;backlight_loop();assert(lit && duty==255);
  config().displayOffMin=5;clockMs+=5*60000UL;backlight_loop();assert(!lit);
  config().displayDimMin=5;config().displayOffMin=0;backlight_begin();
  clockMs+=60*60000UL;backlight_loop();assert(lit && duty==51);
  backlight_set_remote(false);
  assert(!lit && !backlight_is_on());
  backlight_update_mode(true);
  assert(lit && backlight_is_on() && duty == 255);
  clockMs+=120*60000UL;backlight_loop();assert(lit);
  backlight_update_mode(false);
  assert(!lit && !backlight_is_on());
  backlight_set_remote(true);
  backlight_update_mode(true);backlight_update_mode(false);
  assert(lit && backlight_is_on());
  std::cout << "Independent Never timers and backlight: automatic timers, remote on/off, status, hold, tap-to-wake, held touch, restart passed\n";
}
