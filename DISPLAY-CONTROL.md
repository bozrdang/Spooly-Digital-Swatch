# Local display on/off control — 0.24.1-ha.13

Waveshare ESP32-S3-Touch-LCD-7. All Spooly Direct features from ha.12 remain.
No Home Assistant token, MQTT broker or printer LAN-only mode is needed.

## Install
Upload the separately provided application firmware via http://192.0.2.10/update
(or your panel's current IP address). Do not erase flash. Keep Spooly Direct enabled.

## Home Assistant
Merge the switch item in home-assistant/waveshare_display_switch.yaml into your
configuration.yaml switch: section, or install the file as a package if packages
are already enabled. Do not create duplicate top-level switch keys.
If the web console is password-protected, set username admin, add the panel's
password to secrets.yaml as waveshare_display_password, and uncomment both lines.
If there is no console password, omit username/password. Keep the panel's HTTP
interface on a trusted local network only. Reserve its IP in DHCP.
Check the configuration and restart Home Assistant. Confirm the switch entity ID
(expected switch.waveshare_display) in Devices & services > Entities.

Create two automations for your chosen room motion/presence sensor:
- Motion detected (on): turn on Waveshare Display.
- No motion (off) for e.g. 5 minutes: turn off Waveshare Display.

Use the existing HA switch actions. Test manual on/off in HA first.

## API
GET /api/display -> {"on":true} or {"on":false}.
POST /api/display with Content-Type: application/json and {"on":true} or
{"on":false} -> reports the resulting backlight state. Existing console
authentication applies. Invalid requests do not change the backlight.
An OTA update in progress rejects writes.

The switch affects only the physical LCD backlight; ESP32 processing, Wi-Fi,
touch, LVGL updates and Spooly polling remain active. On/off commands override
local idle dim/off timers while under external control. A wake tap works while
off and is consumed, so the hidden UI does not receive it. A wake tap holds
the display on until the next off command. Reboot returns to normal local
idle timers until the next HA switch command; changing local full-brightness
settings also returns to automatic timers. The remote hold is deliberately
not written to flash.

## Validation
Native tests of actual backlight.cpp with stubbed clock, panel, and LVGL:
automatic dim/off, actual-state reporting, repeated on/off, remote hold,
held-finger suppression, manual wake, and reboot reset. PlatformIO build
for waveshare-s3-lcd7 succeeded. esptool image header, checksum and hash verified.
Neither physical panel nor live HA endpoint has been tested during this build.
