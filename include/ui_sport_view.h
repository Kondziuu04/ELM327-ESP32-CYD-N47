#pragma once
#include <lvgl.h>
#include <cstdint>

#include "ui_data.h"
#include "ui_settings_view.h"

void uiSportViewCreate(lv_obj_t* parent);
void uiSportViewUpdate(const UiData& data,
                       UiShiftThresholds thresholds);