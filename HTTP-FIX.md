# Version 0.24.1-ha.5 — Spooly response timeout and authentication diagnostics

On the user's Waveshare, version ha.4 reached Spooly and received HTTP 401; a subsequent attempt timed out waiting for the HTTP response headers. HTTPClient -11 indicates a read timeout. A positive TLS code can be a successful socket descriptor in this Arduino core, not a TLS error. The server-side cause of the timeout remains unconfirmed.

Changes in this version:
- Increase the read timeout to 55 seconds; retain the 12-second TCP connect timeout and 20-second TLS handshake timeout.
- Use HTTP/1.1 with connection reuse disabled. Decode both chunked and ordinary response bodies with HTTPClient, bounding decoded payloads in PSRAM before filtered JSON parsing. Account/error responses are capped at 4 KiB, data responses at 1 MiB.
- Probe GET /me before the first printer-data call, and after an authorization rejection. This verifies authentication independently from /printers. The serial log reports successful verification or known published authentication error codes without logging API keys, account identifiers or arbitrary response bodies.
- Distinguish header timeouts from body errors and report the endpoint. Do not describe positive socket descriptors as TLS errors.
- Preserve TLS CA validation, redirect restrictions, Wi-Fi settings, read-only data access, HA fallback, and the adaptive card layout.

Install only the separately supplied application binary using the running panel's /update page. Allow several minutes for the initial data retrieval. If the panel still fails, send the /me and /printers diagnostic lines (never the API key). The same two endpoints can be tested independently on a computer to distinguish a cloud or key issue from the display's network stack.

PlatformIO waveshare-s3-lcd7 SUCCESS. Application code size 1,819,228 bytes (57.8% of its partition); internal static RAM 103,144 bytes. Application image 1,819,600 bytes. Existing adaptive geometry and Spooly mapping tests passed. esptool image checksum/hash and target header verified. No live authenticated Spooly session or physical display test was available.

SHA-256: 92318d48b6bfa277a1f0a1884cc09d9bad43e76ff09da5293436b512805489d6
