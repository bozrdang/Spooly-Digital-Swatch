#pragma once

#include <stddef.h>

// Independent, non-interactive screen. These functions run on the same task
// that owns LVGL; progress redraws are explicitly requested between writes.
void update_ui_begin();
void update_ui_progress(size_t written, size_t total);
void update_ui_verifying();
void update_ui_restore();
bool update_ui_visible();
