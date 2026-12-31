# 0.24.1-ha.16 — hidden dashboard overdraw fix

Waveshare ESP32-S3-Touch-LCD-7 (800 x 480). Same direct Spooly mode and Home Assistant discovery/control as ha.15. Install the separate application binary through the existing panel web /update page; no HA or Spooly reconfiguration.

## Issue and fix

Reported ha.15 scroll logs indicated 193–200 ms mean LVGL render times, about five frames per second. LVGL 8.3.11 renders the active screen before its top layer, so an opaque menu on lv_layer_top was still painting the entire AMS dashboard underneath every scroll redraw. Deferring dashboard model updates in ha.15 did not stop this render work.

- Move the full-screen menu, printer picker, Wi-Fi and setup screens to opaque active-screen siblings, allowing LVGL's cover check to skip covered drawing.
- Explicitly hide the dashboard while a full-screen page (including the assignment UI) is visible. Restore it on close, even when switching between settings pages. Keep the dashboard's model updates and staged refresh behavior intact. The standalone IP toast is hidden when an overlay opens.
- Preserve existing appearance, card layout, touch protection, LCD timing, framebuffer configuration, network behavior and Home Assistant integration.
- Extend the Scroll log with mean flush time and pixels per frame to separate software rendering cost from framebuffer flushing if further tuning is required.

## Verification

PlatformIO Waveshare build and ESP32-S3 image checksum/hash validated separately. Native LVGL regression tests verify long scrolling list bounds, tapping the final control, no accidental activation while swiping, and hidden dashboard drawing. In a synthetic nine-card dashboard test, 36 scroll redraws invoked 1,944 covered card draw callbacks with the old topology and zero with the updated topology. Dashboard drawing resumed after closing the overlay, and remained disabled while switching overlays. Native 1–9-slot layout, assignment/storage, keyboard bounds and backlight tests passed.

The simulated test is not a benchmark of physical ESP32-S3 speed. Actual menu frame times and scrolling responsiveness must be measured on the device. For comparison, scroll the Display settings menu for around ten seconds and copy the new Scroll log entries (draw, flush, pixels/frame).
