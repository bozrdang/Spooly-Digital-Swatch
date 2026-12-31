# Version 0.24.1-ha.4 — Spooly HTTPS connection troubleshooting

This is the v0.24.1-ha.3 direct/HA firmware with a targeted TLS memory and diagnostics correction. UI, saved settings, and API mapping are unchanged.

- The ESP-IDF prebuilt TLS library was configured to allocate from internal memory; the Waveshare can have less free internal RAM than required for the TLS record buffers. On direct-mode startup, register a PSRAM-first mbedTLS allocator with internal fallback, using the library's supported allocator hook before starting Wi-Fi. Certificate and hostname verification remain enabled using the existing CA bundle; no insecure fallback.
- Explicitly resolve spooly.eu before HTTPS to distinguish DNS failures. The HTTPS request still connects using the hostname, for SNI and certificate identity.
- Report HTTP status, mbedTLS underlying error number and description, elapsed time, internal heap and PSRAM to Diagnostics without logging the API key. Extend connect and TLS handshake timeout.
- A generic HTTPClient connection-refused error could also mean outbound HTTPS blocked, DNS failure, TLS certificate failure, or handshake timeout. The actual root cause is not confirmed until tested on the user's panel.

Install via the running panel's local /update web page. Existing keys, Wi-Fi and source selection should be retained. After reboot, allow up to two minutes for the connection and list of printers. If still failing, open the local web page > Diagnostics and send the lines beginning Spooly TLS, Spooly HTTPS, or Spooly DNS. No need to share the Spooly API key. Use the HA fallback toggle if needed.

PlatformIO waveshare-s3-lcd7 SUCCESS. App size 1,813,828 bytes (57.7% of partition); internal static RAM 103,144 bytes. Application image 1,814,192 bytes. esptool checked the image checksum/hash, 16 MB DIO ESP32-S3 header. Embedded version, board/API markers, TLS allocator/log strings and linked mbedTLS allocator symbol checked. Existing adaptive and API mapping test passed again. No physical hardware or authenticated Spooly API connection was available.

SHA-256: f8fa0425126e1938f39a8c8dc1e56a8590134abe63becae2a6d7d47c089b24ab
