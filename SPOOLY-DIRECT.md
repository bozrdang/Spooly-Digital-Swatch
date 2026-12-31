# Version 0.24.1-ha.3 — Spooly Direct and adaptive overview

For the newer ha.4 HTTPS connection fix, see [TLS-FIX.md](TLS-FIX.md). Installation and setup remain the same.

This is an application OTA image for the same Waveshare ESP32-S3-Touch-LCD-7 running ha.2. The existing HA and Wi-Fi configuration remain separate from the new direct connection. The original HA YAML needs no changes.

## Update

1. Open the already working display's local IP address followed by /update. If prompted, use admin and your display's own OTA password.
2. Upload the compiled application .bin (not a factory merged image). Allow the display to reboot.
3. The new look is available in Home Assistant mode immediately.
4. To use Spooly directly, open the display's web configuration at its local IP and choose Data. In Spooly (Settings / Devices & keys), create a fresh read-only Other API key with permission to read, not write. Do not reuse a key publicly shared before; revoke it if it is no longer needed.
5. Enter the key in Spooly Direct, enable the toggle, save and reboot. The panel connects to https://spooly.eu/api/v1 and obtains its printer list. Select the desired printer. If direct mode has trouble, turn off the toggle to return to the old HA setup. For security, configure the local HTTP portal only on a trusted LAN, use the local admin password, and do not expose it to the internet. Credentials are saved in NVS; not guaranteed hardware-encrypted.

## Direct data source

Read-only requests: GET /printers, GET /slots, GET /spools (paginated). The API key is sent only in the Authorization header to the fixed HTTPS origin. The firmware uses the embedded ESP-IDF CA bundle, verifies certificates and hostnames, requires a synced clock, disables redirects, and never uses insecure TLS in direct mode. No key is compiled into the image.

The public API exposes the active spool by opaque spool ID. Match the assigned spool to that ID on the selected printer while printing. If an ID occurs in multiple slots or is not supplied, do not highlight a guessed slot. Printer and slot data refresh no more often than about 30 and 60 seconds; weights/details are cached about 180 seconds. Multiple inventory pages are fetched if required, with a 10,000-spool safety ceiling. Follow Retry-After on 429; the service limit is shared across connections. New assignments may show limited weight details until the next inventory refresh. Cloud state may be delayed or missing. Unassigned/null slots are shown as Unassigned because the public slots API cannot distinguish physically empty vs a spool Spooly does not recognize. The direct API gives slots, weights, material, colors, active spool, progress, remaining time, layer count and unit climate when available; it does not give every internal app or printer field. No printer control or slot write is performed. The Home Assistant source remains available. No MQTT, Bambuddy or change to LAN Only Mode is necessary for printers already integrated into Spooly.

References: https://spooly.eu/en/docs/api/printers ; https://spooly.eu/en/docs/api/slots ; https://spooly.eu/en/docs/api/spools ; https://spooly.eu/en/docs/limits .

## Adaptive UI

Original warm charcoal/brown style with circular filament swatches; orange slot labels, ivory text, mint active border and IN USE marker, amber low weight. Cards use a single row at 1–4 slots and a balanced two-row arrangement at 5–9 slots, with identical card sizes and centered incomplete rows. For a complete H3C 33-1..33-9 set the back row is 2,4,6,8 and the front row is 1,3,5,7,9. A complete A1..A9 style set reported for model H3C is normalized for the same visual layout. Slot identities stay bound to their original detail group. More than nine positions retain the legacy group overview. A null API slot is rendered as Unassigned. The native test preview uses illustrative values and a simulated swatch fill, not an authenticated connection or physical display capture.

## Verification

- PlatformIO waveshare-s3-lcd7 build SUCCESS. App size 1,812,304 bytes (57.6% of 3 MiB partition), RAM 103,144 bytes (31.5%). Binary 1,812,672 bytes.
- esptool ESP32-S3, 16 MB, 80 MHz DIO, valid checksum and validation hash. The version, board marker, direct API host, HA endpoint and IN USE label were verified in the compiled image. Linked root CA bundle symbols verified.
- Native ArduinoJson test passed API mapping, stable slot grouping, ID-based active highlighting, idle and duplicate-ID suppression, H3C label normalization, multi-color extraction, weights and matching.
- Existing H3C mapping test passed; native LVGL 8.3.11 test checked exact new widget rectangles for 1–9 cards at normal and reduced alert height. Verified equal sizes, row centering, label/card extents, and no overlaps.
- No physical touchscreen or authenticated Spooly API access was available to test. If HTTPS connection does not work, wait for network time synchronization, confirm API key/account access, and use the display's status diagnostics. Revert to HA using the toggle or roll back to previously working ha.2 OTA binary if needed.

SHA-256: 8d3dffd64cf911a53c4767e1ee8ba747bb886ec875790e0525115296ba159084

## Reproduce desktop checks

From project root after PlatformIO downloaded ArduinoJson and LVGL:

```sh
g++ -std=c++17 -I firmware/include -I firmware/.pio/libdeps/waveshare-s3-lcd7/ArduinoJson/src tests/test_adaptive_spooly.cpp -o /tmp/test_adaptive_spooly
/tmp/test_adaptive_spooly
g++ -std=c++17 -I firmware/include tests/test_h3c_mapping.cpp -o /tmp/test_h3c
/tmp/test_h3c
cmake -S tests/native_lvgl -B /tmp/swatches-native
cmake --build /tmp/swatches-native
(cd /tmp/swatches-native && ./adaptive-test)
```

The last test produces a PPM preview using native LVGL and representative sample data. It does not exercise Wi-Fi or actual LCD hardware.
