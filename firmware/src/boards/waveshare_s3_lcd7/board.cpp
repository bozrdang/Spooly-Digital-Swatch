#include "boards/board.h"

#include <Arduino.h>
#include <Wire.h>

#include "ch422g.h"
#include "device_log.h"

// Panel and touch held in reset, backlight off, SD selected, USB on GPIO19/20.
#if defined(BOARD_WAVESHARE_S3_LCD7B)
static constexpr uint8_t EXIO_AT_BOOT = 1u << hw_pins::EXIO_SD_CS;
#else
static constexpr uint8_t EXIO_AT_BOOT = 0x00;
#endif
static constexpr uint32_t BOARD_I2C_HZ = 400000;

void boardEarlyInit() {
  Wire.begin(hw_pins::BOARD_SDA, hw_pins::BOARD_SCL, BOARD_I2C_HZ);
  if (ch422g::begin(Wire, EXIO_AT_BOOT)) {
#if defined(BOARD_WAVESHARE_S3_LCD7B)
    device_log(ch422g::hasPwm() ? "Board: 7B CH32V003 PWM expander ready" :
                                  "Board: 7B CH422G expander ready (soft dim)");
#else
    device_log("Board: CH422G expander ready");
#endif
  } else {
    device_log("Board: I/O expander initialization failed");
  }
}
