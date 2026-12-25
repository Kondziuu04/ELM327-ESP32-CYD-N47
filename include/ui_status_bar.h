#pragma once
#include <lvgl.h>

#include "ui_data.h"

void uiStatusBarCreate(lv_obj_t* parent);
void uiStatusBarSetTitle(const char* title);
void uiStatusBarUpdate(const UiData& data);