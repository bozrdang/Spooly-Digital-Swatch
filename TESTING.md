# Verification — Home Assistant / Waveshare edition

Current 0.24.1-ha.4 release verification: see [TLS-FIX.md](TLS-FIX.md). Previous 0.24.1-ha.3 release verification: see [SPOOLY-DIRECT.md](SPOOLY-DIRECT.md). Earlier checks below are historical.


## Previous version 0.24.1-ha.2 (H3C layout)

- Full Waveshare PlatformIO build: SUCCESS. Program size 1,712,448 bytes (54.4% of 3 MiB application partition), static internal RAM 102,512 bytes (31.3%).
- Application image `firmware-waveshare-ha.2.bin`: 1,712,816 bytes. esptool verified the image checksum and validation hash, confirming ESP32-S3 and 16 MB flash. Version, board marker and HA snapshot entity were verified in the binary.
- SHA-256: `b3e6aa7cde780d31ba92a3c785ceea3a9addea7ec50a2a21b626b06452a85ca2`.
- H3C mapping unit test passed: all nine original slot identities, odd/even ordering, out-of-order source, incomplete/duplicate/extra slot fallback.
- Native LVGL 8.3.11 host test using the actual bay/overview construction code confirmed that the 800×480 layout has two full-width rows, equal card dimensions within each row, separate number/material label rectangles, and in-bounds weight/bar rectangles. This validates widget geometry, not live hardware.
- Install the compiled application image using the working display's local web updater at `http://DISPLAY-IP/update`. If prompted, use username `admin` and the display's own OTA password. No YAML change, USB install, or re-entry of existing saved configuration is expected. The existing version's USB factory image is not the new OTA image.
- Live hardware operation and visual appearance have not been verified on the physical Waveshare; verify after reboot, including tapping cards and checking assignments.

Run the standalone mapping regression test:

```bash
g++ -std=c++17 -I firmware/include tests/test_h3c_mapping.cpp -o /tmp/h3c-mapping-test
/tmp/h3c-mapping-test
```

## Passed

- The native Home Assistant Jinja mapping was rendered against the supplied export of 111 Spooly entities. All five printers were discovered, with the expected assigned spool weights, colors, AMS/nonstandard slot identifiers and low alerts. The private export is not bundled.
- The Home Assistant package YAML parsed and its embedded template matched the standalone Jinja template output.
- All four bundled Python mapping tests passed (discovery/assignments, empty account, printing/active spool, and unknown/unavailable data).
- The native ArduinoJson test passed using ArduinoJson 7.2.1. It verifies the JSON string/native object attribute handling and copy operations.
- The actual Xtensa ESP32-S3 GCC toolchain from the pinned pioarduino platform completed a syntax-only compiler check of all ten changed C++ translation units using Arduino-ESP32 3.1.3, its ESP-IDF headers, LVGL 8.3.11, ArduinoJson 7.2.1 and the Waveshare board flags: app_config.cpp, display_poll.cpp, filaman_client.cpp, main.cpp, web_portal.cpp, ota_update.cpp, ui/menu_ui.cpp, ui/printer_select.cpp, ui/setup_guide.cpp and ui/ui.cpp.

## Previous compiled release (0.24.1-ha.1)

- PlatformIO completed the two-stage custom ESP-IDF + Arduino build using pioarduino 53.3.13, ESP-IDF 5.3.2, Arduino-ESP32 3.1.3, LVGL 8.3.11, ArduinoJson 7.2.1, PubSubClient 2.8.0, and Xtensa GCC 13.2.0.
- The build helper was corrected to locate the standard Arduino framework directory as well as the source-suffixed package form. In the build environment, the missing host build tools were supplied locally from the pinned upstream Python packages; no board target, display driver configuration, or ESP32 toolchain was replaced.
- The final PlatformIO run reported SUCCESS. Program size: 1,710,384 bytes (54.4% of 3 MiB application partition); static internal RAM usage 101,704 bytes (31.0%).
- Application binary: 1,710,752 bytes. esptool verified image checksum/hash, ESP32-S3 chip ID, 16 MB flash setting, 80 MHz and header mode matching the upstream Waveshare image. The exact custom firmware version and board marker and HA endpoint were confirmed in the compiled image.
- Factory image: 1,776,288 bytes. Merged with verified bootloader at offset 0, partition table at 0x8000, OTA seed at 0xe000 and compiled application at 0x10000. Verified each data segment.
- No local secrets.h file was present during the build, so no user credentials were embedded.
- The binaries have not been physically flashed or tested against the user's live Home Assistant.

SHA-256:
- firmware-waveshare-ha.bin: e5395320f7c0ee1fd9bbc3b6987253b1ed2fc967a059598b4690647360c00af4
- factory-waveshare-ha.bin: 598c841776646fa888c058c11005c418b2d755114b4227e6920b47927aed8c1a

## Hardware / integration smoke test still needed

1. Validate the package in your real Home Assistant installation, then verify the sensor's snapshot attribute and known slot assignments.
2. Build using the exact `waveshare-s3-lcd7` environment; confirm PlatformIO reports SUCCESS before attempting upload.
3. Check the hardware model, then flash the build following README.
4. Configure the HA token locally; verify successful connection and printer selection.
5. Compare several spool weights/colors and low alerts to Home Assistant; change an assignment in Spooly and wait for the next update.
6. Verify connection-loss status, screen refresh, touch operation and stable memory use over time. No physical Waveshare or authenticated HA endpoint was available here.


## ha.10
See [ASSIGNMENT-RELEASE.md](ASSIGNMENT-RELEASE.md) for the current test results and physical test limitations.
