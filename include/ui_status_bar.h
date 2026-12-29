#pragma once
#include <lvgl.h>

#include "ui_data.h"

void uiStatusBarCreate(lv_obj_t* parent);
void uiStatusBarUpdate(const UiData& data);