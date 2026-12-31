# Waveshare v0.24.1-ha.14 — UI and Home Assistant discovery

Target: Waveshare ESP32-S3-Touch-LCD-7, 800 x 480, 16 MB flash, 8 MB PSRAM.

## Upgrade
Upload the separately supplied firmware-waveshare-spooly-ha.14.bin at the panel's existing /update web page. Use the application binary, not a merged factory image. Existing saved configuration is retained by the normal OTA update. The source archive is optional and does not need compilation.

## UI changes
- Warm brown palette and orange accents across the views and menus.
- Orange AMS View heading and slot/spool numbers; Spooly branding and hamburger in the main header instead of Wi-Fi and version. Centered white printer status.
- Active filament is identified in orange. Low remaining weight uses colored grams and percentage, not a low-spool border.
- Independent Never options for dim and off timers; keyboard kept within the 800 x 480 display.
- Retains direct Spooly access, equal-card adaptive layout, and assignment/storage functions.

## Native Home Assistant discovery
Install the companion custom integration (one time):
1. Extract Waveshare-Swatches-Home-Assistant.zip into the Home Assistant configuration directory so that /config/custom_components/waveshare_swatches/manifest.json exists. If using the source archive, copy home-assistant/custom_components/waveshare_swatches to /config/custom_components/.
2. Restart Home Assistant.
3. Visit Settings > Devices & services. Under Discovered, configure Waveshare Digital Swatches. Enter the panel's web console password if set; otherwise leave it blank. This is NOT the Spooly API key.
4. Open the device and use the Display switch in automations.

The ESP32 advertises _swatches._tcp.local. on port 80. Home Assistant and the display must be on a reachable local network, with mDNS working between them. If discovery is unavailable, use Add integration > Waveshare Digital Swatches and enter the panel IP or hostname. Device identity is based on the MAC address rather than IP. The integration is custom, not part of Home Assistant Core. No MQTT, printer LAN mode, or YAML is required.

Entities: Display switch (backlight only); Online and Spooly connected binary sensors; Wi-Fi signal, firmware version, and uptime sensors. Spooly connected reflects a successful completed Spooly poll within the preceding three minutes. Entity IDs depend on the registered device name and HA registry; use actual IDs shown in Home Assistant. The previous REST display switch/API remains compatible, and can be replaced with the newly discovered one in automations. Leaving both enabled may produce duplicate display controls.

## Verification
PlatformIO waveshare-s3-lcd7 build succeeded. esptool verified the image checksum and validation hash. Native tests passed for assignment/storage screens, keyboard bounds, timers including Never, and display control. The companion Python client was tested against a simulated local panel and its files passed syntax compilation. No physical display or running Home Assistant installation was available for end-to-end testing.
