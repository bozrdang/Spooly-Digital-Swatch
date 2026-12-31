#pragma once

#include <Arduino.h>

// Dim and off are minutes from the last touch. Off may be kDisplayOffNever,
// which dims and leaves the backlight on. A tap while dim or off restores
// full brightness and is not delivered to LVGL. Hardware PWM vs soft-dim is
// decided by BOARD_BACKLIGHT_PWM in the board panel driver.

void backlight_begin();
void backlight_loop();
void backlight_apply();
// False means this sample must not reach the UI (the wake tap, until release).
bool backlight_filter_touch(bool pressed);

// Local REST control; does not suspend the MCU, Wi-Fi, display polling or touch.
// Explicit on/off holds the requested state until another request or a manual
// wake tap. A reboot or applying local display settings restores idle timers.
void backlight_set_remote(bool on);
bool backlight_is_on();

// Temporarily show the update screen; restore the prior level/hold on abort.
void backlight_update_mode(bool on);
