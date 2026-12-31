# Waveshare 7 / 7B support — 0.24.1-ha.38

Two independent builds from one source tree:

| Board | PlatformIO environment | Native resolution |
| --- | --- | --- |
| ESP32-S3-Touch-LCD-7 | waveshare-s3-lcd7 | 800 × 480 |
| ESP32-S3-Touch-LCD-7B | waveshare-s3-lcd7b | 1024 × 600 |

Do not cross-flash. The board markers differ; the existing web upload checks them.
## Changes in ha.38 (italic colors, demo mode, sleep timer order)
- Keep the approved quarter-height color swatches and quiet unassigned cards.
  Assigned color names use Montserrat Regular Italic (16/18 px); non-ASCII
  glyphs outside the embedded font fall back to LVGL's regular font.
- Menu → Display → page 2 → Demo mode. Off by default at every reboot.
  Five synthetic 1-, 4-, 5-, 8- and 9-slot dashboards cycle in shuffled
  order at eight-second intervals, labeled DEMO. No repeats within a round.
- The demo is a passive, separate screen; live printer polling and Spooly
  inventory remain untouched. It pauses under settings and while the
  backlight is off, releases its widgets on exit, and returns to live AMS View.
  Explicit live dashboard navigation also exits the demo.
- Both web sleep timer rows now use Never, 5m, 10m, 15m, 30m, matching the
  touchscreen ordering and preserving saved timeout values.
- Native layout, timing, passive demo touch targets and reuse tests;
  Waveshare 7B only. Physical display testing still pending.

## Changes in ha.37 (quieter unassigned slots)
- Empty and unassigned cards use regular, muted warm taupe labels and
  continuous brown glass instead of an empty color banner and separator.
- Slot numbers retain their badge position and shape, with a thin muted
  outline and no fill, orange ink, glint or raised shadow.
- If an unassigned slot reports filament information, its description
  remains visible in muted text; the unassigned status is muted too.
- Assigned cards retain the exact existing typography, color/effects,
  raised orange badge, logos, weights, and printing indicator. Every slot
  remains the same size and touch target; reassignment restores full styling.
- Native card-reuse and layout tests; Waveshare 7B only. Physical testing pending.

## Changes in ha.36 (32 manufacturer logos, optical lettering sizing)
- Adds the 16 user-supplied logos: Atomic Filament, Cookiecad, ERYONE,
  FilaCube, FilaZoo, Geeetech, HATCHBOX, Insignia, Kingroon, MatterHackers,
  Nobufil, Panchroma, Protopasta, Siraya Tech, Snapmaker and TECBEARS.
- Replaces the TINMORRY logo with the supplied artwork, retaining its symbol.
- Applies the approved optical lettering sizes across all 32 brands,
  approximately 14 px main lettering height instead of a uniform 18 px
  bounding box. Snapmaker uses a 27 px full-height image to compensate for
  its long ascender and descender. Taller symbols retain their proportions.
- The same white alpha-mask styling, aspect ratios and bottom-anchored
  position are preserved. Width/height-constrained layouts choose a smaller
  proportional variant rather than clipping or stretching wide artwork.
- Existing dashboard geometry, connectivity, settings, and modal-prompt
  behavior remain unchanged. Waveshare 7B only; hardware testing pending.

## Changes in ha.35 (modal prompt attention pulse)
- Spool assignment, removal, storage and filament-color mismatch confirmations
  block all touches outside the prompt until answered.
- Each outside tap brings the prompt to the foreground and triggers one
  short warm highlight (140 ms up, 240 ms down), with a Spooly-orange border.
  The dialog returns to its ordinary appearance; the LCD backlight is unchanged.
- Cancel and confirm retain their existing behavior, and closing the prompt
  cancels any in-progress pulse. Waveshare 7B only; physical hardware test pending.

## Changes in ha.34 (horizontal Bambu Lab wordmark)
- Replaces the stacked Bambu Lab mark with the flattened horizontal
  wordmark based on the user-supplied image. Converts it to a white
  alpha mask, preserving the generated front-facing lettering and the original
  straight-divider emblem.
- The same 18 px height and compact 14/11 px alternatives remain,
  and the logo stays left-aligned above remaining weight.
- No other functional changes. Built for Waveshare 7B only;
  physical screen appearance requires the user's hardware test.

## Changes in ha.33 (Anycubic wordmark)
- Replaces only the Anycubic mark with the user-supplied angular wordmark.
  Converts both original ink colors to white, removes the background and
  preserves the cropped wordmark's aspect ratio. Common 18 px height
  and compact 14/11 px alternatives remain. No other functional changes.
- Waveshare 7B only. Native layout and firmware image validation; physical
  screen appearance requires the user's hardware test.

## Changes in ha.32 (uniform-height manufacturer marks)
- All 16 monochrome manufacturer logos have a common 18 px height on
  the normal 7B 1–9-slot screens. Width is proportional to the source
  aspect ratio instead of being capped to a narrow common box.
- The widest mark is 144 px, which fits the padded nine-slot card.
  Embedded 14 px and 11 px alternatives remain for constrained layouts.
  The logos stay left-aligned immediately above remaining weight;
  unknown manufacturers retain the previous text fallback.
- No other UI, connectivity, Spooly, or panel timing changes.
  Compiled for Waveshare 7B only; hardware validation remains with the user.

## Changes in ha.31 (bold materials and raised glass badges)
- Montserrat Bold 28/22/18 material headings on the 7B: wrap up to two
  lines, reduce font size only when needed, ellipsis as a last resort.
  Color names automatically move below the heading. Reflow on slot
  contents or layout change; keep the grams, percentage and progress
  bar anchored, with the manufacturer row immediately above grams.
- The slot numbers are orange, on compact pill-shaped smoked-glass
  badges with a highlight, thin warm rim and subtle raised shadow.
  The active slot's existing orange indicator now reads "printing".
- Keeps all existing Spooly inventory, assignment, connectivity, display
  timing, white balance and Home Assistant behavior. Only the 7B is built.
- Native LVGL regression tests exercise 1–9 slots at three content heights,
  including long text, switching to short text and empty slots, and logo
  positioning. Physical panel testing is still required.
- Font bitmap assets are embedded; Montserrat Bold and its SIL Open Font
  License are in assets/fonts/.

## Changes in ha.30 (smaller manufacturer marks)
- Uniformly reduces each of the 16 manufacturer logos by a further 15%
  from ha.29, preserving its aspect ratio to the nearest display pixel.
- Fallback manufacturer text, weight-row alignment, card geometry,
  black page backgrounds and all other UI and data behavior are unchanged.
- Built for Waveshare 7B only.

## Changes in ha.29 (manufacturer layout and black pages)
- Adds JAYO, Tinmorry, Inland, iSANMATE, 3D-Fuel and Amolen (16 supported
  manufacturers). Inland uses the user-supplied wordmark. The remaining
  marks are embedded white monochrome masks; no network image downloads.
- Logo bounds are reduced to 115 × 23 px (largest tier), with medium and
  small variants for tighter layouts. Unknown manufacturer names are
  rendered in white Montserrat 18 where space allows. Both marks and text
  sit directly above the grams/percentage row, leaving room for color names.
- All touchscreen page backgrounds are true black (including printer
  selection, assignment, settings, setup and update); brown cards and
  controls, orange accents, and filament colors remain. The web setup
  portal is unchanged.
- Built and released for the Waveshare 7B only.

## Changes in ha.28 (manufacturer logos)
- On the 1–9-slot AMS View cards, white monochrome brand logos replace the
  manufacturer name when a supported match fits the layout. The logo masks
  are embedded; no network fetching, dynamic image decoding, or data-source
  changes. Names remain as a fallback for unknown manufacturers or small
  layouts. Empty/unassigned slots do not display stale marks.
- Includes Bambu Lab, ELEGOO, eSUN, SUNLU, Polymaker, Overture, Creality,
  Prusament, Anycubic, and Flashforge. Artwork sources and build instructions
  are under assets/manufacturer-logos/.
- The 7B firmware alone is built and released. Native LVGL tests cover
  the 1–9 card layouts at three heights, brand matching, fallback, and reused
  cards. Physical screen testing is still required.

## Changes in ha.27 (startup status)
- The AMS View header displays "Connecting to printer" until receiving the
  first actual printer status. Removed the original fictitious H2C name
  and status-page name fallback. Once a snapshot arrives, the real name,
  state and progress are shown (including an actual offline status).
- The existing printer switching message and all ha.26 features, including
  saved white balance, remain. No network, timing, or polling changes.
- Native header regression tests cover pre-snapshot, printing, offline,
  nameless state and printer switching.

## Changes in ha.26 (adjustable white balance)
- Menu → Display → page 2 → White balance. Five progressively warmer presets
  with live white, gray, and color samples. Save persists the setting in NVS;
  Cancel, Back, Close or leaving the menu restores the saved value.
- Calibration is applied to final RGB565 strips (including filament swatches),
  not to the source colors, data, or theme. Default at full brightness uses
  the original memcpy path. Warm modes and software dimming use small channel
  lookup tables instead of per-pixel floating point.
- The preset values are approximate; use the actual display to choose one.
  No changes to pixel clocks, DMA, Wi-Fi, backlight hardware, or APIs.
- Native tests verify the transform, unmodified default, dimming, layout for
  both resolutions, and Save/Cancel/Back/Close behavior. Physical color
  accuracy and warmed-mode frame performance are not measured.

## Changes in ha.25 (material-first UI)
- AMS cards now present filament type as the largest white heading, with
  the smaller white color name immediately beneath it (up to two lines).
  Manufacturer, remaining weight, percentage, top-quarter swatch, active
  border and slot ordering remain. Missing data falls back gracefully.
- Both boards' assignment pickers show material as the primary row label
  and color name, manufacturer and location as the subtitle. Search,
  confirmation and pagination are unchanged (eight rows on 7B; five on 7).
- Both boards compiled successfully. Native LVGL tests cover all 1–9 slot
  counts at multiple heights, label containment, material-first chooser,
  missing metadata, pagination, search, confirmation and storage.
- Both display drivers, including 26 MHz / DMA bounce buffers on 7B and
  14 MHz on original 7, are unchanged. Physical validation is still needed.
- Separate merged factory (USB first-flash) and app (web OTA) binaries
  are supplied for both boards. Select your board by exact model/resolution.

## Changes in ha.24 (7B peripheral flicker test)
- The user reports residual peripheral flicker at the 24 MHz clock after
  extended use. Test a 26 MHz normal pixel clock with the same DMA staging
  buffers, porches, frame recovery, 16 MHz direct fallback, and 12 MHz OTA
  timing. With the existing 1,386×661 total timing, nominal refresh rises
  from 26.2 to 28.4 Hz (subject to hardware clock rounding).
- The 26 MHz ha.19 release used direct PSRAM scanout and suffered image
  drift; ha.24 retains the bounce buffers introduced in ha.20. The higher
  clock may still cause instability. If drift or connectivity issues return,
  reinstall ha.23, which retains the compact spool picker at 24 MHz.
- No changes to spool selection, menus, API, Wi-Fi, configuration, or the
  original 800×480 display driver. Requires physical display validation.

## Changes in ha.23 (compact spool selection)
- The 1024×600 7B's spool picker displays eight spools per page instead of
  five, using 44px high rows, 34×34px swatches, and the same name, detail,
  number and weight font sizes. Text is centered vertically and long fields
  are ellipsized to keep both lines within each row. We retain the search,
  previous/next controls, and the status line. The original 800×480 screen
  retains five spools per page; storage locations retain five per page.
- Native LVGL tests at both resolutions cover full and partial page navigation,
  row containment, long labels, search, selection and assignment confirmation,
  conflict handling and storage selection. Hardware touch accessibility
  requires user validation.
- The 7B display driver, 24 MHz pixel clock, DMA buffers, networking, source
  configuration and AMS overview are unchanged from ha.22.

## Changes in ha.22 (7B flicker test)
- User reports ha.21 reduced flicker, but a little remains. Increase the
  normal 7B pixel clock from 22 MHz to 24 MHz, keeping both DMA buffers,
  the timing porches, recovery behavior, direct-DMA fallback and OTA clock.
  This is a single-variable experiment; a faster clock can reintroduce
  image drift. If that happens, reinstall the ha.21 7B application.
- No changes to the 800x480 board, data source, configuration or UI.

## Changes in ha.21 (7B flicker test)
- User reports ha.20 corrected the image alignment, but the screen flickers
  even when idle at full brightness. Increase the normal 7B pixel clock from
  18 MHz to 22 MHz, leaving the two 10-line DMA buffers, frame recovery,
  16 MHz direct fallback and 12 MHz OTA timing unchanged. This isolates the
  normal display timing change. Actual flicker and alignment require a test
  on physical hardware; if the drift returns, reinstall the ha.20 7B app.
- This is a 7B test build only. The previous 800x480 ha.20 release remains
  current for that board. No data source, configuration or UI changes.

## Changes in ha.20
- The ha.19 Type B image could shift or wrap during touch-triggered redraws.
  ha.20 reduces the pixel clock, uses two 10-row internal-RAM DMA staging buffers
  to reduce pressure on PSRAM scanout, and schedules frame recovery at VSYNC
  following redraws, including before the first successful Spooly request.
  If the driver cannot allocate the staging buffers, it falls back to 16 MHz
  direct DMA. This is a targeted stability change, not a physical panel test.
- The Type B LVGL draw buffer is reduced to twelve rows to leave room for
  the new staging buffers. The original 800×480 board keeps its prior RGB settings.
- First-run setup and Menu → Data Source now expose Spooly Direct. Enter the
  masked API key, enable Direct, and choose Save & reboot. The Home Assistant
  settings button remains available. Switching sources retains each source's
  selected printer and saved credentials. The web portal Data tab also works.

The 7B uses its own RGB timing (26 MHz normal, 12 MHz while updating), supply enable
(EXIO6), GT911 coordinate mapping to full native resolution, and expander-aware
backlight. The MCU protocol enables true hardware dimming on CH32V003 boards;
the CH422G-compatible variant uses the existing software dim plus hardware on/off.
The address probe distinguishes the two expected variants. Physical validation is by the user. ha.20 stopped the reported frame drift and ha.21 reduced flicker; ha.22 requires a new flicker and alignment test.

The 7B has larger card typography, navigation controls and keyboard. The adaptive
1–9-slot geometry and 9-slot centered staggered arrangement remain. Its RGB565
framebuffer needs 1,228,800 bytes of PSRAM, compared to 768,000 on the 7.
The direct Spooly integration, assignments, storage, mDNS discovery and HA remote
backlight, fixed pages, and dedicated update display are retained.

## First-time installation (stock 7 or 7B)
- For 1024×600 7B, use **factory-waveshare-7b-spooly-ha.38.bin**. For original 800×480 7, use its earlier **factory-waveshare-spooly-ha.26.bin**. Use the correct merged factory image, a USB data cable,
  and esptool (or the Espressif esptool-js web flasher: https://espressif.github.io/esptool-js/).
- Connect the USB-to-UART port, select 115200 baud, hold BOOT, tap RESET, then release BOOT
  if needed for connection. If using the USB flasher, enter flash offset **0x0**.
  Do not use a stock Filaman web installer; that would load the upstream firmware.
- This factory image writes the bootloader, partition table, initial OTA selection and
  application. It resets device settings; back up the stock flash first if you need to restore it.
- With command-line esptool (4.x syntax): 
  `python -m esptool --chip esp32s3 --port YOUR_PORT --baud 115200 write_flash 0x0 factory-waveshare-7b-spooly-ha.38.bin`
- Restart, join Wi-Fi and select Spooly Direct from the touchscreen Data Source menu or the panel's local portal Data tab.
  The 7B receives a different hostname/IP from your existing 800 × 480 panel.
  Keep the API key private.

## Later updates
Use **firmware-waveshare-7b-spooly-ha.38.bin** in the installed 7B local web
console at http://PANEL-IP/update. The original display uses
**firmware-waveshare-spooly-ha.26.bin** instead (earlier release). Normal application updates
preserve settings. The merged factory image is not an OTA update.

## Build and test
From firmware/: `pio run -e waveshare-s3-lcd7b` or `pio run -e waveshare-s3-lcd7`.
Both are built with 16 MB flash, 8 MB octal PSRAM and the existing ESP-IDF/XIP config.
Native LVGL tests cover all slot counts (both resolutions), first-run Direct selection, secret masking, credential and printer selection retention, settings/navigation,
printer and Wi-Fi selection, keyboards, assignments/storage and the update screen.
Native I2C protocol tests cover expected 7B expander register transactions, VDD,
brightness, true backlight off, and failure handling; they mock the hardware.
These validate code and layout, not physical display signal integrity or performance.

Hardware reference: https://docs.waveshare.com/ESP32-S3-Touch-LCD-7B
Vendor-derived timing and IO references:
https://github.com/pablodambrosio/ESP32-s3-touch-lcd-7B/blob/main/doc/hardware-pinout.md
https://community.home-assistant.io/t/new-esp32-based-lcd-screen-waveshare-esp32-s3-touch-lcd-7b/917295
https://github.com/esphome/feature-requests/issues/3202
https://github.com/chipguyhere/ESP32-S3-Touch-LCD-7-7B_board/blob/main/schematic-description-7B.md
