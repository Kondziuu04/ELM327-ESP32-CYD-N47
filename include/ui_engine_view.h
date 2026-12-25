#pragma once
#include <lvgl.h>

#include "ui_data.h"

void uiEngineViewCreate(lv_obj_t* parent);
void uiEngineViewUpdate(const UiData& data);