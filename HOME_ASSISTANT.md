# Optional Home Assistant integration

Spooly Direct works without Home Assistant. Choose either the optional **display control** integration (works with Spooly Direct), or use Home Assistant as the alternative data source. They are independent.

## Discover the panel automatically (recommended for display control)

Install the included custom component once:

1. Copy [home-assistant/custom_components/waveshare_swatches](home-assistant/custom_components/waveshare_swatches/) into your Home Assistant configuration directory so that `/config/custom_components/waveshare_swatches/manifest.json` exists.
2. Restart Home Assistant.
3. Open **Settings → Devices & services**. Under Discovered, configure **Waveshare Digital Swatches**. Enter the panel's web console password if configured; this is not the Spooly API key.
4. Open the device. Use the Display switch in your automations.

The ESP32 advertises `_swatches._tcp.local.` on port 80 via mDNS/Zeroconf. The panel and Home Assistant must be reachable on the LAN with mDNS working. If not discovered, use **Add integration → Waveshare Digital Swatches** and enter the panel IP or hostname. The custom integration is not part of Home Assistant Core. Device identity is based on MAC, not IP. No MQTT or YAML is required for this method.

Entities: Display switch; Online and Spooly connected binary sensors; Wi-Fi signal, firmware version and uptime sensors. Spooly connected reflects a successful poll within the previous three minutes. Actual entity IDs depend on your Home Assistant device registry.

### Motion-based display automation

Test the discovered Display switch manually first. Create two automations using your room's motion/presence sensor and the actual Display switch entity ID:

- Motion/presence detected: turn the Display switch on.
- No motion/presence for your chosen delay (e.g., 5 minutes): turn the Display switch off.

This controls only the LCD backlight. Wi-Fi, ESP32, touch, rendering and Spooly polling keep running. Remote commands hold the display state over local sleep timers. Touching a dark screen wakes it without activating the hidden control. The remote hold is not persisted across reboot. Changing local full-brightness settings returns to automatic timers.

### Legacy REST control (optional)

You may instead install [home-assistant/waveshare_display_switch.yaml](home-assistant/waveshare_display_switch.yaml) as a package or merge its switch entry into your existing `switch:` configuration. Replace the example host, reserve its IP in DHCP, and use `secrets.yaml` for the panel password if configured. Check configuration and restart Home Assistant. Use the actual switch entity ID. Avoid creating duplicate controls when the Zeroconf integration is already installed.

- GET `/api/display` returns the display on/off status.
- POST `/api/display` with JSON `{"on":true}` or `{"on":false}` and Content-Type application/json changes the backlight state. Existing console authentication applies; invalid requests or writes during OTA are rejected.

Use the local HTTP interface only on a trusted network.

## Alternative data source: Home Assistant REST

Only use these instructions if the panel should read data from Home Assistant instead of connecting to Spooly directly. Install the **Spooly** Home Assistant integration separately.

1. Copy [home-assistant/digital_swatches.yaml](home-assistant/digital_swatches.yaml) to `/config/packages/digital_swatches.yaml`.
2. Enable packages under your existing `homeassistant:` key in `configuration.yaml` if required:

   ```yaml
   homeassistant:
     packages: !include_dir_named packages
   ```

   Do not duplicate top-level keys; merge with your existing configuration.
3. Check YAML configuration and restart Home Assistant.
4. In Developer Tools → States, find `sensor.digital_swatches_snapshot`. Its state should be ready; the snapshot attribute should contain source `spooly-ha`, schema 3, and discovered printers. If its entity ID differs, rename it or set the firmware `HA_SNAPSHOT_ENTITY` macro accordingly.
5. Optionally validate the mapping in Developer Tools → Template by rendering [home-assistant/snapshot.jinja](home-assistant/snapshot.jinja).
6. Create a separate non-admin Home Assistant user if practical and a long-lived access token from that user's profile. Keep it secret; HA tokens are not inherently endpoint-scoped.
7. On the panel's Data tab or Data Source menu, select Home Assistant. Enter your HA origin (e.g. `http://homeassistant.local:8123`, replace with your actual origin; do not append /api) and long-lived access token. Save and reboot. Select Printer from the menu. Test connection if needed.

The package only reads entities from `integration_entities('spooly')` and aggregates a snapshot; the firmware queries the snapshot REST endpoint. The HA data source is read-only; it does not perform Spooly inventory writes. Available data depends on the Spooly integration. Entity naming changes/collisions may need template adjustments. Consider excluding the snapshot sensor from the recorder if its frequent attributes increase database size.

HTTP sends the bearer token unencrypted; use it only on a trusted local network. When using verified HTTPS, build with the correct PEM root CA in `firmware/include/secrets.h` using `HA_ROOT_CA`; keep insecure TLS off. Never publish the token, configuration secrets or private entity export. If the sensor is missing, check the package/template logs, exact entity ID and the Spooly integration. If authentication fails, check the HA token, not the Spooly API key.

See [INSTALLATION.md](INSTALLATION.md) for panel firmware installation and direct Spooly operation.
