#pragma once
#include <cstdint>

namespace ui_theme {

constexpr uint32_t COL_BG      = 0x06080C;
constexpr uint32_t COL_SURFACE = 0x0C1016;
constexpr uint32_t COL_CARD    = 0x131922;
constexpr uint32_t COL_STROKE  = 0x232C39;
constexpr uint32_t COL_TEXT    = 0xE9EEF4;
constexpr uint32_t COL_DIM     = 0x8B97A7;
constexpr uint32_t COL_ACCENT  = 0x1FCBF2;
constexpr uint32_t COL_OK      = 0x2ED47A;
constexpr uint32_t COL_CRIT    = 0xFF4B4B;

constexpr int SCREEN_W     = 320;
constexpr int SCREEN_H     = 240;
constexpr int STATUS_BAR_H = 28;
constexpr int NAV_BAR_H    = 44;
constexpr int CONTENT_Y    = STATUS_BAR_H;
constexpr int CONTENT_H    = SCREEN_H - STATUS_BAR_H - NAV_BAR_H; // 168 px

}