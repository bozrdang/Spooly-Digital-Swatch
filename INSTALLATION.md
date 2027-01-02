# Installation and usage

This guide is for the **Waveshare ESP32-S3-Touch-LCD-7B (1024 × 600)**. The original 800 × 480 model needs a different image; do not cross-flash. You do not need to compile the prebuilt firmware.

## 1. First installation on a new 7B

1. Download [factory-waveshare-7b-spooly-ha.47.bin](releases/v0.24.1-ha.47/factory-waveshare-7b-spooly-ha.47.bin).
2. Use a USB data cable and the board's USB-to-UART port. Launch the [Espressif web flasher](https://espressif.github.io/esptool-js/) in Chrome/Edge, or use esptool locally.
3. If needed, hold BOOT, tap RESET, then release BOOT to enter download mode. Select the serial port, with 115200 baud for initial flashing if necessary.
4. Flash the merged factory image at offset **0x0**. Restart the board.

The factory image installs the bootloader, partition table, initial OTA selection and application. First-time installation can replace existing firmware and settings. Back up the original flash if you need to restore it. Do not use the stock Filaman web installer for this fork.

Command-line example (esptool 4.x syntax):

```sh
python -m esptool --chip esp32s3 --port YOUR_PORT --baud 115200 write_flash 0x0 factory-waveshare-7b-spooly-ha.47.bin
```

Replace YOUR_PORT with the actual serial port. Hardware reference: [Waveshare 7B documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-7B).

## 2. Update an existing installation

Download [firmware-waveshare-7b-spooly-ha.47.bin](releases/v0.24.1-ha.47/firmware-waveshare-7b-spooly-ha.47.bin). Open `http://PANEL-IP/update` (replace PANEL-IP with the panel's current address) or the web configuration Firmware tab. Upload the **application image**, not the factory image, then let the update finish and the panel reboot. Normal application updates retain the saved settings; do not erase flash.

The firmware's dedicated update screen shows progress. Do not interrupt power during flashing. Use this manual method if you are on firmware older than ha.39; ha.39 and newer can also use the touchscreen update menu. Thereafter, the panel checks this repository's latest stable release after Wi-Fi and network time are ready (first check after approximately 90 seconds, then hourly; network failures retry after 15 minutes). Tap the orange **Update available** indicator in AMS View or open **Menu → Firmware Update**. Review the versions, tap Install update, then confirm installation and reboot. Automatic checking is on by default; it can be disabled in the Firmware Update menu. Installing always requires confirmation. The download uses HTTPS certificate and hostname validation, checks the exact 7B application filename, byte count, SHA-256 digest, and board marker before switching boot partitions. A rejected image does not activate the new partition. The web updater remains available. [SHA-256 checksums](releases/v0.24.1-ha.47/SHA256SUMS) are provided.

## 3. Connect directly to Spooly

1. Complete Wi-Fi setup. Open the panel's IP in a browser on the same trusted LAN. Set a strong unique web console/OTA admin password.
2. In Spooly, create an API key under its Devices & keys settings. For monitoring, use a read-only Other API key. To assign or move spools, enable **May also change** for the key and enable **Slot Autopilot** in Spooly.
3. Select **Menu → Data Source → Spooly Direct**, or the local web console's **Data** tab. Enable Spooly Direct, enter the API key, then Save & reboot.
4. Select the desired printer in the panel menu. Allow time for the first Spooly snapshot to arrive.

No printer LAN-only/Developer Mode, MQTT broker, Bambuddy, or Home Assistant is needed. The panel uses the public HTTPS Spooly API. Keep keys private; a blank saved-key field retains the current credential. Credentials are stored locally in NVS, not guaranteed hardware-encrypted. Configure the HTTP portal only on a trusted local network, never expose it directly to the internet.

### Optional printer model fallbacks (ha.42+)

Open the Waveshare's local web console and select **Status → Printer model fallbacks**. Enter the model only (for example, `H3C`, `H2D`, or `P2S`) beside each printer and click its **Save** button. Leave blank and save to remove a fallback. The local setting persists across reboots and ordinary firmware updates, is keyed by the full Spooly printer ID (not the printer nickname), and appears on the AMS header, critical alert banner, printer picker and new assignment screens. No reboot or Spooly write is required. A model supplied by Spooly always takes precedence. Fallbacks are available in Spooly Direct mode only and affect presentation, not slot mapping or printer behavior. Each panel stores its own values.

## 4. Dashboard and inventory

The 1–9 slot layout uses equal cards and centers shorter rows. A complete H3C nine-slot set shows even numbers in the back and odd numbers in front. The actual Spooly slot IDs are preserved internally. Starting in ha.46, Spooly Direct uses the enhanced [`/slots` API](https://spooly.eu/en/docs/api/slots.md): an assigned spool displays its inventory data as before; an unassigned but printer-reported loaded slot shows its reported material and color swatch and the muted **Unassigned** label, without inventing manufacturer, color name or remaining weight. **Empty** is shown only when the API explicitly reports that the unassigned slot is not loaded. Missing metadata falls back to the previous **Unassigned** presentation; a missing or unknown loading state is not proof that the tray is empty. From ha.47, loaded/reported unassigned slots use a golden-yellow border and subtle tinted glass, a muted material heading, and yellow **Spooly is asking** below **Unassigned**. Confirmed empty and unknown/unreported slots remain subdued. Once assigned, the card returns to the standard or orange printing appearance.

During a print, the matching active spool is indicated by an orange border and **printing**. Low weights change the weight and percentage text color: amber for low, and salmon for critical. When a critical alert is reported, the red AMS View header shows the printer name/model and alert. Tap it to open Alerts. H3C alert messages use the same slot numbers as the cards.

### Acknowledge alerts (ha.43+)

Tap the alert banner to open Alerts, then tap **Acknowledge** beside the incident. Acknowledged alerts remain listed but no longer appear in the notification banners. If several critical alerts are active, the next unacknowledged critical alert takes over the AMS header. Alerts do not change slot borders (ha.45+). The actively printing slot retains its orange outline and printing badge; loaded-but-unassigned slots have a yellow assignment outline (ha.47+) and other slots retain their standard outlines. Critical remaining grams and percentage still change color according to the configured thresholds. Acknowledgments are local to the current panel and selected printer session, survive repeated data refreshes for the same incident, and reset after the incident clears, a different spool triggers the alert, severity changes, the printer is switched, or the panel reboots. This does not resolve a printer fault, modify Spooly inventory, or acknowledge an alert on other devices.

 Print progress, filament details and remaining weight depend on what the public API returns and may lag the Spooly web UI. Do not treat a missing or stale value as a physical measurement.

### Assign a spool

With a write-enabled key, tap a slot on the Direct dashboard. Search by color, material, manufacturer or spool number, or browse eight rows per page on the 7B. Tap a spool, review the target printer, slot and color swatch, and confirm. Use the correct physically loaded spool. An already assigned spool must be unassigned from its other slot first. A reported color mismatch shows the printer-reported and selected spool colors side by side (when provided), and requires a second explicit confirmation. Only Spooly's inventory is changed, not the printer's hardware settings.

### Optional NFC reader

**7B only.** NFC tag lookup and assignment were tested successfully on the maintainer’s PN532 setup; other hardware configurations may vary. NFC scanning is off by default and never scans in the background. The supported external reader is the Elechouse PN532 V3 in HSU (UART) mode. Do not connect its I²C pins to the LCD I²C connector: the PN532 address 0x24 conflicts with the display-control expander.

Disconnect USB power and any battery before making connections. On the PN532, set DIP switches 1 and 2 to OFF (HSU). On the 7B, set SW1 to UART2. Use the four-pin H3 connector labeled UART2 and the PN532 pads labeled on the rear:

| 7B UART2 (H3) | PN532 HSU |
| --- | --- |
| 3V3 | VCC |
| GND | GND |
| TX | RXD |
| RX | TXD |

Verify labels before powering up; TX and RX cross. Use 3.3 V logic, not the RS-485 connector. Keep the reader away from metal and the display's Wi-Fi antenna. SW1 routes the shared console pins to UART2; if you subsequently need USB-to-UART flashing, power down, disconnect the reader and switch SW1 back to UART1. Web OTA does not need that switch change. See the [Waveshare schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-7B/ESP32-S3-Touch-LCD-7B-Schematic.pdf) and [Elechouse PN532 V3 manual](https://www.elechouse.com/elechouse/images/product/PN532_module_V3/PN532_%20Manual_V3.pdf).

1. Update to ha.41 or newer for the improved PN532 initialization. Enable Spooly Direct and keep the existing write-enabled Other API key with Slot Autopilot.
2. Open **Menu → Device → page 2** and turn on **Enable NFC scanning**. It saves immediately without reboot.
3. Tap the intended printer slot and choose **Scan NFC**. Hold an ISO14443-A NFC tag near the reader (up to 30 seconds).
4. The panel reads the UID and requests the matching active spool from [Spooly's tag lookup](https://spooly.eu/en/docs/api/spools), without downloading the inventory. Review its name, number, color swatch, material, manufacturer and remaining weight, then confirm **Assign spool**. The existing fresh slot checks and color-mismatch confirmation still apply.
5. **Browse spools** remains available; choose Unassign to use the existing removal/storage workflow.

Tags already linked to Spooly by SpoolmanScale should work without rewriting. A tag whose UID is not linked to an active spool will not be assigned; link it at the scale first. NFC does not create spools, write tags, unlock any permissions, or change printer hardware settings. Cancel or Scan again on an error. If the PN532 does not respond, check power, HSU mode, the UART2 selector and crossed TX/RX wires; the Device page shows the last reader status.

### Remove and store a spool

1. Tap an assigned slot, choose **Unassign**, then select an existing storage location or **Unassign only**.
2. If a numbered location is chosen, select an available place or no numbered place.
3. Confirm **Unassign & store**. To load a replacement, assign the replacement separately.

Clearing the slot and moving the spool are separate API operations, not an atomic transaction. If the move fails after the slot clears, the panel reports partial success and permits a store-only retry. Verify the actual location in Spooly before retrying an uncertain write. Writes are not automatically retried.

## 5. Display settings

- **Display → page 2 → White balance:** select one of five presets using the panel's white, gray and color samples; Save persists the correction. Cancel, Back or Close discards the preview. The correction also affects filament swatches.
- **Display → page 2 → Demo mode:** five synthetic 1-, 4-, 5-, 8- and 9-slot dashboards shuffle every eight seconds. Demo is off at boot, does not write to inventory, and is labeled DEMO. Disable Demo or select a live printer to exit.
- **Display:** dim and off timers have independent Never options.
- Home Assistant can control just the display backlight. See [HOME_ASSISTANT.md](HOME_ASSISTANT.md).

## 6. Troubleshooting

- **No USB connection:** check the model, data cable, correct USB port, BOOT/RESET sequence and 115200 baud.
- **401/403 or rejected key:** confirm API access, subscription/account permissions and the saved key. If reads work but assignment is denied, check May also change and Slot Autopilot.
- **Connection refused or read/HTTPS timeout:** confirm Wi-Fi, DNS, and allow clock synchronization. Check the console diagnostics for the failing endpoint, HTTP/TLS errors and Wi-Fi RSSI. The connection uses certificate and hostname checks; timeout before receiving an HTTP status does not establish a bad key. Do not share API keys in logs.
- A computer on the same Wi-Fi can test HTTPS reachability without a key: `curl -sS -o /dev/null --connect-timeout 10 --max-time 20 -w 'HTTP %{http_code}\n' https://spooly.eu/api/v1/me`. An authentication HTTP error still confirms reachability from that computer; it does not prove the panel can connect. Honor any service rate limits.
- **LCD wrapping, alignment or flicker:** capture the local `/screenshot.png` and compare with a photo of the physical screen. A normal screenshot with shifted physical output suggests panel scanout rather than widget layout. Test on the actual board.
- **Remaining weight not changing:** check whether the public API's spool inventory returns the updated weight. The site may have information not exposed by the public API. The panel cannot invent missing live data.

## 7. Build from source (optional)

Install Python 3 and PlatformIO. From the cloned repository root:

```sh
python3 -m venv .venv
.venv/bin/python -m pip install --upgrade pip
.venv/bin/python -m pip install platformio jinja2 esptool
.venv/bin/pio run -d firmware -e waveshare-s3-lcd7b
```

A successful build writes `firmware/.pio/build/waveshare-s3-lcd7b/firmware.bin`. USB upload from a successful build: `.venv/bin/pio run -d firmware -e waveshare-s3-lcd7b -t upload`. Use the correct board and port. The original 7 source remains available but current binaries target 7B only.

The GitHub Actions **Build Waveshare 7B firmware** workflow can build an application artifact. Local tests include `python3 tests/test_snapshot.py`, native mapper tests and simulated LVGL layout/assignment/backlight/white-balance tests in [tests/](tests/). These checks do not replace real-device validation. See [CHANGELOG.md](CHANGELOG.md) for release history.

API references: [printers](https://spooly.eu/en/docs/api/printers), [slots](https://spooly.eu/en/docs/api/slots), [spools](https://spooly.eu/en/docs/api/spools), [limits](https://spooly.eu/en/docs/limits).
