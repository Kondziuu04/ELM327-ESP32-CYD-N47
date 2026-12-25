#pragma once

#include "ui_data.h"

void uiViewInit();
void uiViewUpdate(const UiData& data);

void uiViewSetData(const UiData& data);
void uiViewLoop();