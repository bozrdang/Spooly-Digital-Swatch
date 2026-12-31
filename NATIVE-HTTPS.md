# Version 0.24.1-ha.6 — native ESP-IDF HTTPS transport

The user confirmed GET /me and GET /printers both returned HTTP 200 in about 0.475 seconds from a computer. The Waveshare on ha.5 also succeeded on /me but timed out during the next TLS handshake, before /printers returned an HTTP status. This points to a display-specific connection problem rather than an invalid API key or a generally unavailable API. A panic reset was also observed; its cause has not been established without a backtrace.

Changes:
- Use the ESP-IDF native esp_http_client HTTPS implementation for direct Spooly requests. Reuse a single handle within each snapshot fetch so that multiple endpoints can share one validated connection if the server allows it.
- When a subsequent transport request fails before obtaining an HTTP status, retry once using a fresh connection, with a brief recovery delay if the previous connection has closed. No automatic retry on a completed HTTP error response.
- Use the ESP-IDF trusted X.509 bundle and hostname verification. Disable redirects and automatic authorization retries. All requests are read-only and sent only to the fixed Spooly API hostname.
- Decode response bodies using native HTTP events, storing bounded responses in PSRAM. Require complete data before parsing. Preserve filtered fields, rate-limit handling, /me check, existing UI, printer cache and Home Assistant fallback.
- Log TLS connection events, socket and TLS error codes, whether request headers were sent, elapsed time, and task stack high-water mark. No API key or account identifier is logged.

Install via the existing /update page using the separately supplied application binary. Verify the display shows 0.24.1-ha.6. Send the diagnostic lines beginning 'Spooly native' if the request still fails. Allow several minutes for the initial snapshot. Settings should be retained.

PlatformIO waveshare-s3-lcd7 SUCCESS. Application code size 1,857,416 bytes (59.0% of partition); internal static RAM 103,160 bytes. Application image 1,857,776 bytes. esptool validated checksum, hash, ESP32-S3 and 16 MB flash header. Adaptive geometry and Spooly mapping test passed. The new native transport was compiled but has not yet been run on physical hardware.

SHA-256: 9b019394d6d01f266fb3c283913c15c2ebdbc333083e1ac5bc370ab195101c67
