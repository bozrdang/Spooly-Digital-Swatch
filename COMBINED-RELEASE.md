# v0.24.1-ha.8 — warm brown theme + native HTTPS

The ha.7 panel authenticated to /me with HTTP 200 but failed opening the following connection for /printers with Arduino HTTP=-1/TLS=-1 after ~20 seconds. The key was accepted, and both endpoints previously returned HTTP 200 rapidly on the user's Mac. The exact reason for the intermittent TLS failure remains unconfirmed.

This release retains the ha.7 palette, adaptive 1–9-slot layout, and in-use highlight without alteration. It substitutes the ha.6 direct Spooly networking implementation, using the native ESP-IDF HTTP client and reuse of a validated TLS connection when the server allows it; retries a failed subsequent transport request once on a fresh connection. Verified certificate chain and hostname checks, read-only requests, redirect restrictions and API authentication remain enabled. Detailed phase and TLS diagnostics begin with 'Spooly native'. Home Assistant fallback is unaffected.

PlatformIO waveshare-s3-lcd7 SUCCESS. Image 1,857,600 bytes; ESP32-S3 16 MB header and image checksum/hash checked. Adaptive geometry and Spooly mapper regression passed. The UI is unchanged from the tested ha.7 renderer. The native transport has not yet been confirmed on the actual panel. If it still fails on ha.8, collect the 'Spooly native' lines before further firmware changes.

Install with the existing /update page. Existing settings should remain intact.

SHA-256: 719d2e4d11c92f2899e5988f89097c9c96eb5e246f0ee5d29d1a9c9066e988f5
