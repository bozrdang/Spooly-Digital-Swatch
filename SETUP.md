# Digital Swatches — Home Assistant / Spooly edition

Experimental source port for **Waveshare ESP32-S3-Touch-LCD-7** (800×480) and
**ESP32-S3-Touch-LCD-7B** (1024×600), both 16 MB flash / 8 MB PSRAM. Based on
Filaman Digital Swatches commit `9fea7b059efae7ba3ff97bb8226e001d35fd4cd2`.
The original GPL license is retained.

**Current firmware: 0.24.1-ha.38 (Waveshare 7B only; original 7 source retained).** See [WAVESHARE-7B-RELEASE.md](WAVESHARE-7B-RELEASE.md)
for matching board builds, update instructions, and hardware validation limitations.

For a showroom-style preview on the 7B, use **Menu → Display → page 2 → Demo mode**.
Five synthetic dashboards shuffle every eight seconds without writing to Spooly.
Demo mode is off at boot; disable it in the same menu or select a live dashboard to exit.

To compensate for a cool/blue white point, open **Menu → Display → page 2 → White balance**.
Choose one of five presets, compare white/gray and color samples on the actual panel, then
Save. Cancel, Back, or Close discards a pending preview. The default preserves the prior
white point; the saved correction applies at scanout to the entire UI including filament
swatches and is stored per device.

Select **Menu → Data Source → Spooly Direct** for direct access to spooly.eu using
your Spooly API key. No Home Assistant, MQTT broker, Python bridge, Bambuddy,
Spoolman or Bambu LAN Only/Developer Mode is required for this mode. Alternatively,
select Home Assistant and use the optional HA REST integration described below.
The original HA setup instructions apply only to the HA data source.

## 1. Add the Home Assistant sensor

The included `home-assistant/digital_swatches.yaml` is a Home Assistant **package**. It does not modify the existing Spooly integration.

1. In your Home Assistant configuration directory (normally `/config`), create `packages` if needed.
2. Copy the YAML file into `/config/packages/digital_swatches.yaml`.
3. If packages aren't already enabled, edit `configuration.yaml`. Under your **existing** `homeassistant:` key add `packages: !include_dir_named packages`. If no such key exists, add:

   ```yaml
   homeassistant:
     packages: !include_dir_named packages
   ```

   Do not add a duplicate `homeassistant:` key. If your installation already uses another package directory, put the file there instead. Alternatively merge the sensor definition under your existing `template:` configuration.
4. Check the configuration using **Developer Tools → YAML → Check configuration** (or your installation's equivalent), then restart Home Assistant.
5. In **Developer Tools → States**, find `sensor.digital_swatches_snapshot`. Its state should be `ready`, and the `snapshot` attribute should contain `source: spooly-ha`, schema version 3, and the discovered printers. If HA creates a suffixed entity ID, rename it to `sensor.digital_swatches_snapshot` or set the build macro `HA_SNAPSHOT_ENTITY` to the actual entity ID.
6. Optional validation: paste `home-assistant/snapshot.jinja` in **Developer Tools → Template**. The rendered result should be JSON containing your printers and their assignments. This is also useful when troubleshooting.

The attribute refreshes when the tracked entities change, with a minute-clock dependency for rediscovery. To avoid unnecessary recorder database growth, optionally exclude `sensor.digital_swatches_snapshot` in your existing recorder settings.

The template only inspects integration entities from `integration_entities('spooly')`. It reads the actual sensor names/attributes seen in the supplied HA entity dump, and only polls HA—not Spooly separately. No HA helpers are changed by the display.

## 2. Build and install the Waveshare firmware

**On your Mac** (or another computer with internet access and Python 3), extract this ZIP, open Terminal and `cd` into the extracted project directory. A USB data cable is needed for first installation.

```bash
python3 -m venv .venv
.venv/bin/python -m pip install --upgrade pip
.venv/bin/python -m pip install platformio esptool
cd firmware
../.venv/bin/pio run -e waveshare-s3-lcd7
```

A successful build writes `firmware/.pio/build/waveshare-s3-lcd7/firmware.bin` (relative to the project root). PlatformIO downloads the original pinned pioarduino ESP32 platform and libraries; expect the first build to take a while.

To install over USB (after a successful build):

```bash
../.venv/bin/pio run -e waveshare-s3-lcd7 -t upload
```

If the port must be selected explicitly, run `../.venv/bin/pio device list`, then repeat the upload command with `--upload-port /dev/cu.usbmodemXXXXXXXX` using the actual Waveshare USB device listed on your Mac. Follow the original Waveshare BOOT/RESET procedure if required. Do not use another board target.

If the original compatible Waveshare firmware is already running and its web configuration offers firmware upload, the compiled **application firmware.bin** may instead be uploaded through that interface. First-time USB is preferred. Do not use an upstream factory image or upstream web flasher to install this fork. The original board-specific instructions are preserved in `firmware/FLASHING.md` for physical USB details; its public updater/release instructions are not applicable to this fork.

Optional: a GitHub Actions workflow (`.github/workflows/build-waveshare.yml`) is included. If you put this source in your own private GitHub repository with Actions enabled, manually run **Build Waveshare HA firmware** and download the generated application binary. No credentials should be committed.

## 3. Configure Home Assistant access on the panel

Create a separate **non-admin** Home Assistant account for the panel if practical, and create a long-lived access token under that account's user profile (Security / Long-lived access tokens). The firmware makes only authenticated **GET** requests to `/api/states/sensor.digital_swatches_snapshot`. HA tokens are not inherently endpoint-scoped; the token may grant access to additional entities and actions permitted to that account. Keep it private and revoke it if the panel is lost.

1. On the Waveshare, complete Wi-Fi setup. Open the IP address displayed on the panel in a local browser.
2. Set a strong unique **Admin / OTA password** under Device/Network settings to protect the panel configuration; this is not the HA token.
3. On the **Data** tab or **Menu → Home Assistant**, enter the HA origin (e.g. `http://192.168.1.50:8123`; replace with your real local IP). Do not append `/api`.
4. Paste the HA long-lived access token into **Home Assistant access token**. A blank field keeps the previously saved token.
5. Leave MQTT settings blank. Save and reboot. The header should show a successful Home Assistant connection; **Menu → Select Printer** lets you switch among discovered printers.
6. You can use **Test connection** on the Home Assistant settings screen to verify the sensor and token.

The example HTTP configuration is intended for a trusted private LAN only: HTTP transmits the bearer token without TLS. Don't expose the display portal or HA's HTTP port to the internet. For verified HTTPS, compile with the appropriate PEM root CA in `firmware/include/secrets.h` using the `HA_ROOT_CA` macro and keep insecure TLS off. Unverified HTTPS is provided only as an explicit testing option; do not use it across untrusted networks. The device's configuration portal remains local HTTP; configure it on a trusted network. The token is stored in the device's NVS (not guaranteed hardware-encrypted), just like the upstream credential storage. No token is included in this ZIP.

## Supported data and limitations

- Spooly inventory: name, manufacturer, material, color, finish (where the original renderer recognizes it), remaining grams and percentage. Number-based joins prevent matching two same-colored spools incorrectly.
- Printer discovery uses the integration's `sensor.<printer>_state` entity and online/offline options. A stable hash of the entity ID preserves the chosen printer across discoveries.
- Assigned slots use the Spooly `slot_id`, `spool_id`, and `number` attributes. Conventional AMS labels retain their source numbers (1-1, 2-3, etc.). A slot reported as unknown without any assignment is shown as unassigned/empty in the original UI; that does **not** confirm the physical tray is empty. Unavailable entities or missing positions inside a group are represented as no data.
- Nonstandard 33-x slots are displayed in four-column groups: 33-1 through 33-4, 33-5 through 33-8, then 33-9. This is a display pagination scheme, not a claim that those are real four-slot AMS devices. The final partial group has empty placeholder columns on its detail page. Original source labels remain visible in the overview and detail pages.
- External slot EXT is shown in the overview; the original interface has no external detail page. The original panel supports up to four regular detail groups and 12 selectable printers. Additional groups beyond four are not represented; the uploaded HA export fits those limits. Other unconventional slot formats and a distinct AMS-HT layout have not been verified.
- Printer telemetry comes only from Spooly’s HA sensors. Online/idle/printing, progress, remaining time, layer, AMS humidity and AMS temperature (converted from °F when necessary) are supported when present. Active spool highlighting is used only if the active sensor exposes a matching spool ID or number; a name alone is ambiguous. Nozzle/bed/chamber temperatures, job name, queue, HMS codes, total layers, and any other telemetry not supplied by your Spooly entities remain blank/unknown. It does not invent those values.
- Low alerts come from Spooly's per-spool low binary sensors. The original display's remaining-percentage colors use its local thresholds. The panel polls every 10 seconds after success, slower on failure; stale values may remain visible following a lost connection, with connection status indicating the problem. Live printer readouts depend on Spooly's own refresh rate.
- If you rename Spooly entity IDs away from their standard patterns, adapt the template. It does not guess based solely on similarly named colors. Multiple Spooly config entries with colliding entity prefixes/numbers need additional mapping.
- Legacy MQTT mode survives for users who explicitly configure a broker without HA settings, but the HA mode does not need or fall back to it. Upstream GitHub check/install is disabled in this fork to prevent overwriting the integration. Local build and USB/local firmware uploads remain available.
- For verified HTTPS, certificate selection and ESP32 heap usage need physical hardware testing. The default recommendation here is local trusted-network HA access.

## Tests

```bash
python3 -m pip install jinja2
python3 tests/test_snapshot.py
```

The provided tests render the actual template in a sandboxed Jinja environment and check printer discovery, number-based spool matching, 33-x grouping, regular AMS assignments, external slot, low alerts, Celsius conversion, live active spool, unavailable states, and empty account behavior. In addition, the full uploaded Home Assistant export (111 entities) was rendered locally and matched the known Harvey and Livi assignments. The export itself is not included; tests contain a reduced example fixture. YAML was parsed and its embedded template was checked to return the same output.

These tests do not substitute for compiling and flashing physical firmware or testing the template in your actual Home Assistant. See `TESTING.md` for the current build result and troubleshooting notes.

## Troubleshooting

- **HA snapshot sensor missing:** confirm the exact entity ID and package installation. Check HA logs for template errors, and that your Spooly integration is still enabled.
- **HA token rejected:** use the HA long-lived access token, not the Spooly API key. Verify HA account permissions; do not make a token public.
- **HA JSON / snapshot error:** check the sensor attribute in HA Developer Tools. The attribute may be a JSON string or native object; both are accepted.
- **No printer in Home Assistant:** check that `integration_entities('spooly')` reports your printer state sensors. The template is tailored to the supplied entity naming and attributes.
- **Unexpected slot data:** compare the panel slot label to the matching Spooly HA slot entity. Assign a spool in Spooly and wait for the integration to update; no write commands are sent by the panel.
- **No firmware build:** check the PlatformIO error log before attempting to flash. Do not substitute the upstream binary.

Original project: https://github.com/wolfrage76/Filaman-Digital-Swatches
HA REST API: https://developers.home-assistant.io/docs/api/rest/
