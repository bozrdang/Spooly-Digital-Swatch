# v0.24.1-ha.9 — rounded smoked-glass swatch cards

Based on ha.8. The native HTTPS transport, API mapper, adaptive slot geometry and polling code are unchanged, including TLS certificate verification and Home Assistant fallback.

The approved original 800x480 swatch design uses a warm chocolate surface, subtle dithered brown gradient, white color names and weights, full-width filament swatches occupying one quarter of card height, and independent dark badges for slot number and active status. Continuous two-pixel borders are drawn after child layers to retain rounded corners. Active and low-weight indicators remain mint and gold; critical weight retains its danger color. Existing multicolor and material swatch effects remain supported. A neutral swatch is used when no filament color is supplied; in particular the current API may return only null for unassigned or empty slots. Preview filament assignments are illustrative, not live.

Two reusable 32x320 RGB565 dither textures require at most 40 KiB of LVGL-allocated memory, normally PSRAM on the Waveshare. A texture-allocation failure falls back to solid brown. Short cards may hide the optional manufacturer line to protect the weight readout.

PlatformIO waveshare-s3-lcd7 SUCCESS; app image 1,859,104 bytes; flash usage 59.1% of partition. esptool ESP32-S3 16 MB header and checksum/hash valid. Native LVGL test passed all 1–9 slot counts at three content heights (356, 388, 422 px) and verified swatch geometry, texture allocations, separate badges/weight labels and border-post flag. Matching 800x480 preview rendered using the actual new card widget implementation. Adaptive geometry and Spooly mapper regression passed. Physical hardware/display behavior remains to be confirmed.

Install the supplied app binary on the existing /update page. Existing settings should remain intact.

SHA-256: 36841a1ea1e297dfd449eb882feb1c76f6081318af8454bc0bb0bc5814063fa2
