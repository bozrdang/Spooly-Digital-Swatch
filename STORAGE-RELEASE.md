# Storage locations — 0.24.1-ha.12

Waveshare ESP32-S3-Touch-LCD-7, 800×480. Builds on ha.11, retaining the adaptive AMS layout, direct HTTPS connection and assignment picker.

## Use
1. Tap an assigned slot, then Unassign.
2. Select an existing Spooly storage location, or Unassign only.
3. If the location has numbered places, choose a free place or No numbered place. Positions are paginated. Known occupied positions in the fetched inventory are disabled; Spooly still validates the destination.
4. Confirm Unassign & store. The screen returns to AMS View after success. To load a replacement, tap the cleared slot and assign the new spool separately.

The existing write-enabled key is required; no Home Assistant, MQTT or printer LAN-only mode is required for Spooly Direct.

## API behavior
Read GET /locations (full names and place counts) and GET /slots before writing. Clear via DELETE /slots/{slot_id}; only after verifying its response, POST /spools/{spool_id}/move with location_id and optional place. These are separate operations, not an atomic transaction. A failed or uncertain move after a confirmed clear shows a partial-success warning and permits a store-only retry, with a fresh slot check; check the location in Spooly before retrying an uncertain move. No automatic retries of writes. Only existing locations can be selected.

## Update
Use the included separately delivered firmware-waveshare-spooly-ha.12.bin on the panel's existing web firmware update page. Do not erase flash or change configuration. The source zip is optional.

## Validation
PlatformIO waveshare-s3-lcd7 build succeeded. Native LVGL tests passed for location and position picking, occupied positions, pagination, confirmation, partial-failure handling, destination checks and existing assignment tests. The screenshots use sample locations, not the user's actual Spooly inventory. Live account mutation and physical touchscreen tests have not been performed.

Spooly API reference: https://spooly.eu/api/v1/docs
