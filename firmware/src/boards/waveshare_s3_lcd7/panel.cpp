#include "hardware/panel.h"
#include "hardware/white_balance.h"

#include "boards/board.h"
#include "config.h"
#include "device_log.h"
#include "display_poll.h"

#include <Arduino.h>
#include <Wire.h>
#include <esp_cache.h>
#include <esp_heap_caps.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>
#include <esp_system.h>
#include <cstring>

#include "ch422g.h"
#include "gt911.h"

namespace {

constexpr int PANEL_W = SCREEN_WIDTH;
constexpr int PANEL_H = SCREEN_HEIGHT;

#if defined(BOARD_WAVESHARE_S3_LCD7B)
// Type B timings from vendor-derived working 1024x600 configurations.
// The 26 MHz direct-PSRAM ha.19 build drifted during touch redraws.
// Raising PCLK trades scanout bandwidth for panel refresh rate.
// Stage ten rows in each of two internal DMA buffers instead of allowing
// LCD FIFO starvation when LVGL and Wi-Fi contend for PSRAM.
// ha.20 stopped frame drift; 22 and 24 MHz progressively improved flicker.
// ha.24 tests 26 MHz with the newer bounce buffers; keep the prior timing
// porches, recovery behavior, direct fallback, and OTA clock.
constexpr uint32_t LCD_PCLK_HZ = 26000000;
constexpr uint32_t LCD_DIRECT_FALLBACK_HZ = 16000000;
constexpr size_t LCD_BOUNCE_LINES = 10;
static_assert(PANEL_H % LCD_BOUNCE_LINES == 0, "bounce buffers must divide the frame");
bool s_bounce = false;
uint32_t s_normalClock=LCD_PCLK_HZ;
constexpr uint32_t LCD_HSYNC_PULSE = 162;
constexpr uint32_t LCD_HSYNC_BACK = 152;
constexpr uint32_t LCD_HSYNC_FRONT = 48;
constexpr uint32_t LCD_VSYNC_PULSE = 45;
constexpr uint32_t LCD_VSYNC_BACK = 13;
constexpr uint32_t LCD_VSYNC_FRONT = 3;
constexpr uint32_t LCD_UPDATE_PCLK_HZ = 12000000;
#else

// Proven SpoolmanScale timings: 14 MHz over 820x500 clocks ~34 fps.
// Direct PSRAM scanout. Bounce buffers left this glass black while the
// framebuffer still held a full picture; the DMA reads PSRAM, not the cache.
constexpr uint32_t LCD_PCLK_HZ = 14000000;
constexpr uint32_t LCD_HSYNC_PULSE = 4;
constexpr uint32_t LCD_HSYNC_BACK = 8;
constexpr uint32_t LCD_HSYNC_FRONT = 8;
constexpr uint32_t LCD_VSYNC_PULSE = 4;
constexpr uint32_t LCD_VSYNC_BACK = 8;
constexpr uint32_t LCD_VSYNC_FRONT = 8;
constexpr uint32_t LCD_UPDATE_PCLK_HZ = LCD_PCLK_HZ / 2;
#endif
constexpr size_t LCD_DMA_BURST_BYTES = 64;

constexpr unsigned long RELEASE_HOLD_MS = 45;
constexpr unsigned long REPRESS_COOLDOWN_MS = 240;
constexpr unsigned long SCROLL_REPRESS_COOLDOWN_MS = 45;

esp_lcd_panel_handle_t s_panel = nullptr;
uint16_t *s_fb = nullptr;
bool s_touch_ok = false;
white_balance::Transform color_transform;
int white_balance_level = 0;
uint8_t soft_dim = 255;
unsigned long lastLargeDraw=0;
size_t pixelsSincePresent=0;
bool resyncAfterRedraw=false;

bool scrollGesture = false;
bool rawPressed = false;
bool reportedPressed = false;
bool waitForFullRelease = false;
int16_t lastX = 0;
int16_t lastY = 0;
unsigned long lastRawTouchMs = 0;
unsigned long blockPressUntilMs = 0;

void panelStop() {
  ch422g::write(hw_pins::EXIO_BACKLIGHT, false);
  if (!s_panel) {
    return;
  }
  s_fb = nullptr;
  esp_lcd_panel_del(s_panel);
  s_panel = nullptr;
}

bool rgbBegin() {
  esp_lcd_rgb_panel_config_t cfg = {};
  cfg.clk_src = LCD_CLK_SRC_DEFAULT;
  cfg.timings.pclk_hz = LCD_PCLK_HZ;
  cfg.timings.h_res = PANEL_W;
  cfg.timings.v_res = PANEL_H;
  cfg.timings.hsync_pulse_width = LCD_HSYNC_PULSE;
  cfg.timings.hsync_back_porch = LCD_HSYNC_BACK;
  cfg.timings.hsync_front_porch = LCD_HSYNC_FRONT;
  cfg.timings.vsync_pulse_width = LCD_VSYNC_PULSE;
  cfg.timings.vsync_back_porch = LCD_VSYNC_BACK;
  cfg.timings.vsync_front_porch = LCD_VSYNC_FRONT;
  cfg.timings.flags.pclk_active_neg = 1;
  cfg.data_width = 16;
  cfg.bits_per_pixel = 16;
  cfg.num_fbs = 1;
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  cfg.bounce_buffer_size_px = PANEL_W * LCD_BOUNCE_LINES;
  cfg.flags.bb_invalidate_cache = 0;
#else
  cfg.bounce_buffer_size_px = 0;
#endif
  cfg.dma_burst_size = LCD_DMA_BURST_BYTES;
  cfg.hsync_gpio_num = hw_pins::LCD_HSYNC;
  cfg.vsync_gpio_num = hw_pins::LCD_VSYNC;
  cfg.de_gpio_num = hw_pins::LCD_DE;
  cfg.pclk_gpio_num = hw_pins::LCD_PCLK;
  cfg.disp_gpio_num = -1;
  for (int i = 0; i < 16; i++) {
    cfg.data_gpio_nums[i] = hw_pins::LCD_DATA[i];
  }
  cfg.flags.fb_in_psram = 1;

  esp_err_t err = esp_lcd_new_rgb_panel(&cfg, &s_panel);
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  if (err == ESP_OK) {
    s_bounce = true;
    s_normalClock = LCD_PCLK_HZ;
  } else {
    // An allocation failure must not strand a newly flashed panel. Fall
    // back to a much lower direct-DMA clock and explicit frame recovery.
    device_logf("Panel: 7B bounce allocation failed 0x%x; direct fallback", static_cast<unsigned>(err));
    s_panel = nullptr;
    cfg.bounce_buffer_size_px = 0;
    cfg.timings.pclk_hz = LCD_DIRECT_FALLBACK_HZ;
    s_bounce = false;
    s_normalClock = LCD_DIRECT_FALLBACK_HZ;
    err = esp_lcd_new_rgb_panel(&cfg, &s_panel);
  }
#endif
  if (err == ESP_OK) {
    err = esp_lcd_panel_reset(s_panel);
  }
  if (err == ESP_OK) {
    err = esp_lcd_panel_init(s_panel);
  }
  if (err != ESP_OK) {
    device_logf("Panel: RGB driver refused, error 0x%x", static_cast<unsigned>(err));
    return false;
  }
  void *fb = nullptr;
  if (esp_lcd_rgb_panel_get_frame_buffer(s_panel, 1, &fb) != ESP_OK || !fb) {
    device_log("Panel: no frame buffer");
    return false;
  }
  s_fb = static_cast<uint16_t *>(fb);
  memset(s_fb, 0, static_cast<size_t>(PANEL_W) * PANEL_H * sizeof(uint16_t));
  esp_cache_msync(s_fb, static_cast<size_t>(PANEL_W) * PANEL_H * sizeof(uint16_t),
                  ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
  esp_register_shutdown_handler(panelStop);
  return true;
}

void touchBegin() {
  static constexpr uint32_t RESET_HOLD_MS = 10;
  static constexpr uint32_t ADDR_HOLD_MS = 10;
  static constexpr uint32_t BOOT_MS = 60;
  pinMode(hw_pins::TOUCH_INT, OUTPUT);
  digitalWrite(hw_pins::TOUCH_INT, LOW);
  ch422g::write(hw_pins::EXIO_TOUCH_RST, false);
  delay(RESET_HOLD_MS);
  ch422g::write(hw_pins::EXIO_TOUCH_RST, true);
  delay(ADDR_HOLD_MS);
  pinMode(hw_pins::TOUCH_INT, INPUT);
  delay(BOOT_MS);
  s_touch_ok = gt911::begin(Wire);
  if (s_touch_ok) {
    device_logf("Touch: GT911 ready (%u x %u)", static_cast<unsigned>(gt911::maxX()),
                static_cast<unsigned>(gt911::maxY()));
  } else {
    device_log("Touch: GT911 does not answer");
  }
}

int16_t clampTo(int32_t v, int32_t maxv) {
  if (v < 0) {
    return 0;
  }
  if (v > maxv) {
    return static_cast<int16_t>(maxv);
  }
  return static_cast<int16_t>(v);
}

}  // namespace

bool panelBegin() {
  static constexpr uint32_t LCD_RESET_SETTLE_MS = 20;
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  // Enable the 7B's panel supply before releasing LCD reset.
  if (!ch422g::write(hw_pins::EXIO_LCD_VDD, true)) {
    device_log("Panel: 7B VDD enable failed");
    return false;
  }
  delay(50);
#endif
  ch422g::write(hw_pins::EXIO_LCD_RST, true);
  delay(LCD_RESET_SETTLE_MS);
  const bool lcd_ok = rgbBegin();
  if (!lcd_ok) {
    device_log("Panel: RGB driver did not start");
  } else {
#if defined(BOARD_WAVESHARE_S3_LCD7B)
    device_logf("Panel: %d x %d at %u MHz, %s", PANEL_W, PANEL_H,
                static_cast<unsigned>(s_normalClock / 1000000),
                s_bounce ? "10-line DMA bounce buffers" : "direct fallback");
#else
    device_logf("Panel: %d x %d at %u MHz", PANEL_W, PANEL_H,
                static_cast<unsigned>(LCD_PCLK_HZ / 1000000));
#endif
  }
  touchBegin();
  if (lcd_ok && !ch422g::write(hw_pins::EXIO_BACKLIGHT, true)) {
    device_log("Panel: backlight expander write failed");
  }
  return lcd_ok;
}

const uint16_t *panelFramebuffer() { return s_fb; }

void panelSetUpdateMode(bool on) {
  if (!s_panel) {
    return;
  }
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  const uint32_t hz = on ? LCD_UPDATE_PCLK_HZ : s_normalClock;
#else
  const uint32_t hz = on ? LCD_UPDATE_PCLK_HZ : LCD_PCLK_HZ;
#endif
  const esp_err_t err = esp_lcd_rgb_panel_set_pclk(s_panel, hz);
  device_logf("Pixel clock %u Hz (%s): 0x%x", static_cast<unsigned>(hz),
              on ? "update" : "normal", static_cast<unsigned>(err));
}

void panelRefreshUpdateFrame() {
  if (!s_panel) return;
  resyncAfterRedraw = false;
  const esp_err_t err = esp_lcd_rgb_panel_restart(s_panel);
  if (err != ESP_OK) device_logf("OTA RGB resync failed 0x%x", static_cast<unsigned>(err));
}

void panelStopScanout() { panelStop(); }

void panelPresent() {
  // Request a single recovery after a large redraw; coalesce repaint bursts.
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  // The bounce driver also detects incomplete frames at VSYNC. Request one
  // extra alignment after each redraw (including first-run setup), without
  // waiting for a successful Spooly response.
  if(pixelsSincePresent>0) {
#else
  if(pixelsSincePresent>=static_cast<size_t>(PANEL_W)*PANEL_H/4) {
#endif
    resyncAfterRedraw=true;
    lastLargeDraw=millis();
  }
  pixelsSincePresent=0;
}

void panelPoll() {
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  // esp_lcd_rgb_panel_restart schedules a VSYNC-boundary restart; do not
  // hold the first-run display in a shifted state until the API works.
  if(!s_panel || !resyncAfterRedraw || millis()-lastLargeDraw<35UL) return;
#else
  if(!s_panel || !resyncAfterRedraw || millis()-lastLargeDraw<250UL ||
     !display_poll_safe_rgb_resync()) return;
#endif
  // Avoid the ha.10 background 500ms restart while diagnosing TLS timeouts.
  // The re-sync occurs only after a large redraw, after the first successful
  // Direct snapshot, and outside the network worker's in-flight operations.
  resyncAfterRedraw=false;
  const esp_err_t err=esp_lcd_rgb_panel_restart(s_panel);
  if(err!=ESP_OK) device_logf("Panel: RGB resync failed 0x%x",static_cast<unsigned>(err));
}

void panelBlitStrip(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t *px) {
  if (!s_fb || !px || w <= 0 || h <= 0) {
    return;
  }
  if (x < 0 || y < 0 || x >= PANEL_W || y >= PANEL_H) {
    return;
  }
  const int32_t stride = w;
  if (x + w > PANEL_W) {
    w = PANEL_W - x;
  }
  if (y + h > PANEL_H) {
    h = PANEL_H - y;
  }
  pixelsSincePresent += static_cast<size_t>(w)*h;
  uint16_t *first = s_fb + y * PANEL_W + x;
  for (int32_t row = 0; row < h; ++row) {
    uint16_t *dst = s_fb + (y + row) * PANEL_W + x;
    const uint16_t *src = px + row * stride;
    if (color_transform.identity) {
      memcpy(dst, src, static_cast<size_t>(w) * sizeof(uint16_t));
    } else {
      for (int32_t col = 0; col < w; ++col) {
        dst[col] = color_transform.pixel(src[col]);
      }
    }
  }
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  // Bounce mode copies the framebuffer through the CPU cache from the
  // display-owning core; only direct PSRAM DMA requires a writeback.
  if(s_bounce) return;
#endif
  const uint16_t *last = s_fb + (y + h - 1) * PANEL_W + x + w;
  esp_cache_msync(first, static_cast<size_t>(last - first) * sizeof(uint16_t),
                  ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
}

uint8_t panelTouchRead(PanelTouchPoint *points, uint8_t max_points) {
  if (!s_touch_ok || !points || max_points == 0) {
    return 0;
  }

  const unsigned long now = millis();
  gt911::Point raw[5];
  const uint8_t n = gt911::read(raw, 1);
  rawPressed = n > 0;
  if (rawPressed) {
    const int32_t chip_w = gt911::maxX() ? gt911::maxX() : PANEL_W;
    const int32_t chip_h = gt911::maxY() ? gt911::maxY() : PANEL_H;
    lastX = clampTo(static_cast<int32_t>(raw[0].x) * PANEL_W / chip_w, PANEL_W - 1);
    lastY = clampTo(static_cast<int32_t>(raw[0].y) * PANEL_H / chip_h, PANEL_H - 1);
    lastRawTouchMs = now;
  }

  const bool debouncedDown =
      rawPressed || (reportedPressed && (now - lastRawTouchMs < RELEASE_HOLD_MS));

  if (waitForFullRelease) {
    if (!debouncedDown) {
      waitForFullRelease = false;
    }
    return 0;
  }

  if (reportedPressed) {
    if (!debouncedDown) {
      reportedPressed = false;
      const unsigned long until = now + (scrollGesture ? SCROLL_REPRESS_COOLDOWN_MS : REPRESS_COOLDOWN_MS);
      if (static_cast<long>(until - blockPressUntilMs) > 0) {
        blockPressUntilMs = until;
      }
    }
  } else if (debouncedDown) {
    if (static_cast<long>(now - blockPressUntilMs) >= 0) {
      reportedPressed = true;
    } else {
      waitForFullRelease = true;
    }
  }

  if (!reportedPressed) {
    return 0;
  }
  points[0].x = lastX;
  points[0].y = lastY;
  return 1;
}

void panelTouchSetScrolling(bool scrolling) { scrollGesture = scrolling; }

void panelTouchCooldown(unsigned long ms) {
  const unsigned long until = millis() + ms;
  if (static_cast<long>(until - blockPressUntilMs) > 0) {
    blockPressUntilMs = until;
  }
  reportedPressed = false;
  waitForFullRelease = true;
}

#if defined(BOARD_WAVESHARE_S3_LCD7B)
bool panelHasHardwareBrightness() { return ch422g::hasPwm(); }
#endif
void panelSetBrightness(uint8_t brightness) {
#if defined(BOARD_WAVESHARE_S3_LCD7B)
  if (ch422g::hasPwm()) {
    if (!ch422g::brightness(brightness)) device_log("Panel: 7B PWM write failed");
    soft_dim = 255;
    color_transform.set(white_balance_level, soft_dim);
    return;
  }
#endif
  soft_dim = brightness;
  color_transform.set(white_balance_level, soft_dim);
}

void panelSetWhiteBalance(int level) {
  white_balance_level = white_balance::normalize(level);
  color_transform.set(white_balance_level, soft_dim);
}

void panelBacklightOff() { ch422g::write(hw_pins::EXIO_BACKLIGHT, false); }

void panelBacklightOn(uint8_t brightness) {
  panelSetBrightness(brightness ? brightness : 255);
  ch422g::write(hw_pins::EXIO_BACKLIGHT, true);
}
