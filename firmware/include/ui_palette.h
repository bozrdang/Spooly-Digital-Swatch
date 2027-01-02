#pragma once
#include <stdint.h>

// Warm walnut theme, with enough contrast to work on the backlit RGB panel.
// Keep the status colors distinct from the surface colors and filament swatches.
namespace ui_palette {
constexpr uint32_t COL_ORANGE = 0xF4812A;
constexpr uint32_t COL_MENU_SURFACE = 0x352B24;
constexpr uint32_t COL_MENU_CONTROL = 0x42362C;
constexpr uint32_t COL_MENU_BORDER = 0x58483C;
constexpr uint32_t COL_MENU_SELECTED = 0x492A17;
constexpr uint32_t COL_MENU_MUTED = 0xB9B4AA;
constexpr uint32_t COL_BG            = 0x000000;  // true black page background
constexpr uint32_t COL_SURFACE       = 0x50372A;  // walnut cards
constexpr uint32_t COL_SURFACE_2     = 0x594233;  // raised brown controls
constexpr uint32_t COL_INSET         = 0x302219;
constexpr uint32_t COL_BORDER        = 0x6A5748;
constexpr uint32_t COL_BORDER_SOFT   = 0x5C4737;
constexpr uint32_t COL_TEXT          = 0xFFFFFF;
constexpr uint32_t COL_MUTED         = 0xCAB5A0;
constexpr uint32_t COL_DIM           = 0xC2AA90;
constexpr uint32_t COL_ACCENT        = 0x9CDEAE;  // active and healthy
constexpr uint32_t COL_ACCENT_DIM    = 0x614931;
constexpr uint32_t COL_ACTIVE_CARD   = 0x5C3D2A;  // active stays brown, not green
constexpr uint32_t COL_WARN          = 0xEAC36A;
constexpr uint32_t COL_DANGER        = 0xF9A298;
constexpr uint32_t COL_ALERT_CRIMSON = 0x8C2028;  // critical AMS header only
constexpr uint32_t COL_INFO          = 0xA7C6D5;
constexpr uint32_t COL_AMS_CARD      = COL_SURFACE;
constexpr uint32_t COL_AMS_SOFT      = 0x503C30;
constexpr uint32_t COL_AMS_INK_DARK  = 0x0B0F0D;  // ink over light filament
constexpr uint32_t COL_GLOW_FRAME    = 0xD6FF3A;  // special filament effect
constexpr uint32_t COL_SLOT_NUMBER   = 0xF4812A;
constexpr uint32_t COL_EMPTY_SPOOL   = 0x665040;
constexpr uint32_t COL_GLASS_BOTTOM = 0x35241B;
constexpr uint32_t COL_ACTIVE_GLASS_BOTTOM = 0x3E2B20;
constexpr uint32_t COL_SWATCH_BADGE = 0x21160F;
constexpr uint32_t COL_SWATCH_EMPTY = 0x302015;
constexpr uint32_t COL_EMPTY_LABEL  = 0xB1A092;  // unassigned slot text
// Printer-reported, loaded spools still awaiting inventory assignment.
constexpr uint32_t COL_ASK_BORDER = 0xC6AE56;
constexpr uint32_t COL_ASK_TINT = 0xB6AD4A;
constexpr uint32_t COL_ASK_TEXT = 0xE4CA64;
constexpr uint32_t COL_ASK_GROUP_BG = 0x625034;
constexpr uint8_t ASK_GLASS_OPACITY = 46;
constexpr uint8_t ASK_SWATCH_OPACITY = 20;
constexpr uint32_t COL_EMPTY_BADGE_BORDER = 0x917B69;
constexpr uint32_t COL_SPOOL_HUB     = 0x80654D;
// Slot outlines indicate printing or an outstanding assignment, never an alert/weight threshold.
constexpr uint32_t slotBorderInk(bool printing,uint32_t normal=COL_BORDER) {
  return printing ? COL_ORANGE : normal;
}
constexpr uint32_t assignmentBorderInk(bool printing,bool asking,uint32_t normal=COL_BORDER) {
  return asking ? COL_ASK_BORDER : slotBorderInk(printing,normal);
}
constexpr uint32_t spoolAmountInk(int percent,int critical,int low,uint32_t normal=COL_TEXT) {
  return percent>=0&&percent<critical ? COL_DANGER :
         percent>=0&&percent<low ? COL_WARN : normal;
}
}
