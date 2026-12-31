# Firmware update screen — 0.24.1-ha.17

Target: Waveshare ESP32-S3-Touch-LCD-7, 800 × 480.

- Both the local web firmware uploader (`/update`) and ArduinoOTA now use a dedicated update screen: warm espresso background, orange progress bar, white percentage, and a keep-powered-on reminder. The underlying AMS dashboard and menus are hidden, and touch input is suspended.
- Progress comes from received firmware bytes (the browser supplies the selected file's exact size; clients without that parameter use multipart Content-Length as an estimate). The screen refreshes at most four times per second. At 100% it displays the verification phase before the existing scanout shutdown and restart.
- The RGB pixel clock is reduced from 14 to 7 MHz before writes and the driver is re-aligned between writes to reduce shared flash/PSRAM bus contention. Normal dashboard timing is unchanged. A brief blank screen as the boot partition is verified and the display restarts is normal.
- Temporarily wakes a sleeping or remotely switched-off display so the progress is visible. A failed or cancelled upload restores the original screen and backlight/hold state unless the final boot-switch wrapper already stopped scanout; that wrapper reboots on verification failure.
- The web updater accepts only application firmware .bin files for the matching board, writes the inactive OTA partition, retains password authentication and activates only after the entire HTTP POST completes. The old filesystem-update option is intentionally removed. Home Assistant, Spooly, settings, assignments and normal menu scrolling are unchanged.

## Installation
Upload the separately supplied ha.17 application binary by visiting the Waveshare at `http://DISPLAY-IP/update`. Do not upload the source ZIP. No erase, USB flash, or new HA configuration needed. The first upload from ha.16 still runs under the old update code; the new progress screen appears on subsequent updates from ha.17 onward.

## Validation
- PlatformIO waveshare-s3-lcd7 build succeeded (1,959,460 bytes of 3 MB application partition used; 34.5% static RAM).
- Native LVGL 800 × 480 test rendered the progress screen and confirmed screen isolation, actual progress, verifying phase, touch suspension, and restoration.
- Native backlight tests cover independent sleep timers, remote control and transient update brightness.
- Host-faked real upload callback tests cover authorization, exact and fallback progress, committing only after POST, abort, wrong-board rejection, size mismatch, duplicate parts, flash failures and competing updates.
- No live Waveshare hardware or Wi-Fi upload test was performed. The reduced-clock mode is intended to mitigate RGB scanout distortion, but the device's shared PSRAM/flash bus can still cause momentary artifacts during erases. Actual behavior must be verified on the panel.
