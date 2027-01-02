# Changelog

All versions below use the `0.24.1-ha.N` version series. **Current release: v0.24.1-ha.47 for Waveshare 7B.** Historical entries describe the firmware at the time of each change, not current installation guidance or guarantees about current behavior. Older published releases remain available; the previous Markdown notes remain available in Git history. For current installation and updates see [INSTALLATION.md](INSTALLATION.md).

## Changes in ha.47 (yellow assignment prompts)
- Loaded, unassigned Spooly slots use a golden-yellow border, subtle tinted glass and swatch, material text matching the muted Empty color, and yellow **Spooly is asking** beneath Unassigned. Explicitly empty and unreported/unknown slots retain their previous subdued styling; assigned cards retain normal and orange printing borders.
- Preserve the enhanced slots API, color data, assignment/NFC flows, critical header alerts, acknowledgment and original salmon critical quantity text. Apply the corresponding compact prompt to grouped layouts beyond nine slots.
- Native tests verify all 1–9 adaptive layouts, prompt geometry, same-text state changes, and no-color/assigned/empty restoration; the 7B build and firmware images are verified. Physical-device testing remains pending.

## Changes in ha.46 (printer-reported unassigned filament)
- Use the enhanced [Spooly slots API](https://spooly.eu/en/docs/api/slots.md) `loaded` and `reported` fields in Spooly Direct. Loaded, unassigned slots show printer-reported material and color swatches with a muted Unassigned label, without fictitious inventory quantities, manufacturer or color names. Explicitly unloaded, unassigned slots show Empty; absent data retains the old Unassigned fallback.
- Assigned inventory and existing assignment/NFC flows remain unchanged. Keep ha.45's normal and printing-only slot borders, salmon critical quantity text, and header alert acknowledgment.
- Enhanced API mapper/filter fixtures, alert acknowledgment, native LVGL adaptive layout and menu tests passed; 7B build and factory-image merge succeeded. Live API behavior on physical hardware still needs verification.

## Changes in ha.45 (simplified slot alerts)
- Restore the original critical grams and percentage text color (`#F9A298`, salmon) across live cards and demo mode; preserve amber warnings, normal text, and thresholds.
- Remove alert-specific card borders: slot outlines indicate printing only (orange while printing, standard otherwise), regardless of alert or acknowledgment state. Keep the dark crimson critical header, Alerts page, and acknowledgment lifecycle. Native alert, page, and adaptive display tests passed; physical display verification is pending.

## Changes in ha.44 (dark crimson slot alerts and critical text)
- Affected slot borders now use the same dark crimson (`#8C2028`) as the critical AMS header background, instead of pastel salmon. The rounded glass card outline is drawn above the glass effect.
- Critical remaining grams and percentage use the same crimson, including demo mode. Amber low-filament warnings, alert priority, acknowledgment and printing badges are unchanged. Native alert tests and the 7B firmware build passed; physical display verification is pending.

## Changes in ha.43 (alert acknowledgment and slot borders)
- Tap a critical banner to open Alerts and acknowledge individual incidents; acknowledged incidents remain in the list but no longer occupy the header. Unacknowledged critical alerts take priority.
- Acknowledgments follow the matching incident across refreshes and reordering; new incidents, changed severity, spool changes, printer switching and restarts re-arm notifications.
- Explicitly slot-linked alerts use a red card border that takes precedence over orange printing, including after acknowledgment, until the alert clears. Printing badges and update notifications remain independent.
- Expanded the alert limit to 12 so nine-slot H3C alerts fit. Native incident lifecycle, slot mapping and LVGL alert interaction tests passed; physical hardware verification is pending.

## Changes in ha.42 (optional printer model fallbacks)
- Spooly Direct sometimes returns a null model. The local web console Status tab now offers an optional model-only fallback for each discovered printer. Save or clear independently without rebooting.
- Fallbacks persist in NVS by full Spooly printer ID and are used across printer labels, including the critical-alert header. Real API models take precedence; names, assignments, slot mapping and printer controls are unchanged.
- Native persistence, identity isolation, precedence, clearing, mapper and actual header/menu regression tests passed. The 7B build passed; physical panel verification is pending.

## Changes in ha.41 (NFC reliability and alert/interface refinements)
- PN532 HSU startup uses the combined firmware-first wake sequence verified on the maintainer's Elechouse PN532 V3, with bounded alternate wake sequences and UART diagnostics. NFC remains opt-in, and uses read-only tag lookup before explicit assignment confirmation.
- Manual and NFC assignment confirmation dialogs display filament color swatches (including multiple colors when reported). Color-mismatch dialogs show printer-reported material and color alongside the selected spool, with an explicit Cancel or Assign anyway choice.
- Show printer model in parentheses after the printer name where supplied, omitting recognizable manufacturer prefixes without changing the underlying printer identifier.
- Show a red critical-alert banner instead of normal status in AMS View; tapping opens Alerts. H3C alert messages use the same 1–9 slot numbering as the cards while preserving original slot IDs and other printer labels.
- Condense Device, Firmware Update and System pages on the 7B; keep settings paged and controls accessible. NFC settings now reside on Device page 2.
- Native mapping, PN532 protocol, assignment and paged-menu tests passed. Maintainer verified the NFC scan and assignment on physical hardware in the diagnostic build; full final-release hardware testing is still pending.

## Changes in ha.40 (optional NFC spool assignment)
- Waveshare 7B only: optional Elechouse PN532 HSU reader on the UART2 connector, disabled by default; enable from Device page 3. I²C is not supported because address 0x24 conflicts with the display expander.
- Tap the target slot, scan a linked ISO14443-A NFC tag or browse the inventory. Scanning uses a bounded on-demand UART state machine and retrieves one active spool by UID via the Spooly API; no inventory download is required for a scan.
- Reuse explicit assignment confirmation, fresh slot preflight and color-mismatch safeguards; cancellation, missing or ambiguous tags, and connection failures never write to Spooly. No tag writing or spool creation.
- Existing manual browse/storage and OTA behavior remain. 7B build, native HSU protocol, simulated assignment and paged menu tests passed. Physical reader, real tags and live Spooly lookup/assignment remain unverified.

## Changes in ha.39 (verified GitHub updates and notification)
- Automatically check this repository for a newer official Waveshare 7B release after Wi-Fi and clock synchronization, then hourly; failures retry after 15 minutes. Checks run separately from printer data requests and do not install anything automatically.
- An orange Update available indicator in AMS View opens a version review page. Installation requires a second confirmation. The existing update progress screen and settings retention are preserved.
- Validate HTTPS certificates and hostnames, exact 7B application asset and allowed download origins, image size, SHA-256 digest and board marker before activation.
- Auto-check is enabled by default and can be turned off in the update menu. Manual web uploads remain supported. No upstream or beta firmware is offered.
- Older firmware requires one manual application update to ha.39. Native tests and 7B compilation passed; live-panel download/installation still needs hardware validation.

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

## ha.19 — Waveshare 7B support
- Added the independent 1024 × 600 board target, RGB timing, touch coordinates, and expander-aware backlight. Original 800 × 480 target retained. Subsequent versions addressed physical display alignment and flicker (see above).

## ha.18 — Fixed-page navigation
- Replaced scrolling settings, printer/Wi-Fi lists, time zones and alerts with fixed pages; full-screen text editor with Done/Cancel. Preserved assignment and storage pagination.

## ha.17 — Dedicated firmware update screen
- Added a themed progress screen and coordinated update display behavior to reduce scanout disturbance during firmware writes.

## ha.16–ha.15 — Rendering and scrolling performance
- Simplified menu painting, deferred busy background work while scrolling, avoided drawing covered dashboard cards, and added draw/flush diagnostics.

## ha.14 — Unified theme and discovery
- Introduced orange active printing indication, white centered printer status, hamburger, Spooly branding, low-weight text colors and independent sleep timers.
- Added the custom Home Assistant Zeroconf companion integration, display switch and diagnostics.

## ha.13 — Remote display control
- Added GET/POST display backlight API and legacy Home Assistant REST switch. Kept Wi-Fi and data polling active while the panel is dark.

## ha.12 — Storage locations
- Added removal-to-storage workflow with existing locations, numbered places, occupied-place checks, confirmation and partial-success handling for separate clear/move requests.

## ha.11 — Connection and display diagnostics
- Added bounded TCP reachability diagnostics after connection timeouts, paced unsuccessful polls and removed periodic background RGB DMA restart in favor of targeted recovery.

## ha.10 — Inventory assignment
- Replaced Direct-mode slot detail navigation with a searchable paginated active spool picker. Added explicit assignment/unassignment confirmations, fresh ID-based target checks, conflict and color-mismatch handling, and refresh after writes.

## ha.9 — Glass swatch cards
- Added rounded brown cards, subtle glass gradient, white text, quarter-height color swatches and separate slot badges; fixed corner clipping.

## ha.8–ha.4 — HTTPS reliability and theme work
- Added TLS PSRAM-first allocation, DNS/HTTP diagnostics, authentication verification and improved timeout reporting; introduced native ESP-IDF HTTPS transport and connection reuse with certificate/hostname verification. Combined the warm-brown palette with the native transport.

## ha.3 — Spooly Direct and adaptive layout
- Added direct Spooly API access and 1–9 equal-card dashboard layouts, including the staggered H3C (even back, odd front). Printer selection, ID-based active-spool highlighting, weights and API pagination; retained the optional HA source.

## ha.2 — H3C layout
- Improved H3C nine-position mapping, slot label containment and odd/even layout tests.

## ha.1 — Home Assistant source port
- Added a read-only HA Spooly sensor snapshot and Waveshare firmware build with REST access; preserved the upstream GPL license.

## Validation
- For ha.41: Waveshare 7B build, native H3C alert numbering, adaptive mapping, PN532 protocol, assignment and paged menu tests; merged/application images and checksums verified. [Published checksums](releases/v0.24.1-ha.41/SHA256SUMS).
- For ha.40: native PN532 HSU, assignment and paged menu tests, 7B build and verified merged/application images. [Published checksums](releases/v0.24.1-ha.40/SHA256SUMS). Real reader and tag tests are pending.
- For ha.39: 7B build, release metadata validation, native update notification/menu tests, and image/checksum verification. [Published checksums](releases/v0.24.1-ha.39/SHA256SUMS). Physical network and OTA testing is pending.
- For ha.38: full PlatformIO 7B build succeeded, the merged factory and application images were checked, and native demo/layout/reuse tests passed. [Published image checksums](releases/v0.24.1-ha.38/SHA256SUMS).
- Earlier native checks covered snapshot mapping, H3C mapping, API responses and stale identities, adaptive widget geometry, assignment/storage, keyboard/pagination, white balance, display-control behavior, simulated expander protocol, and update screen.
- Native tests model the firmware and simulated data, not actual LCD timing, physical touch, live API writes, or a full Home Assistant deployment. Physical hardware testing of the latest changes remains pending.

