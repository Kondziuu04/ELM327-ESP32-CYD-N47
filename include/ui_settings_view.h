#pragma once

#include <cstdint>
#include <lvgl.h>

enum class UiDriveMode : uint8_t {
    Eco,
    Sport
};

struct UiShiftThresholds {
    uint16_t downRpm;
    uint16_t upRpm;
};

void uiSettingsViewCreate(lv_obj_t* parent);
UiDriveMode uiSettingsViewGetMode();
UiShiftThresholds uiSettingsViewGetThresholds(UiDriveMode mode);