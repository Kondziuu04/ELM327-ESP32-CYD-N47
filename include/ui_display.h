#pragma once
#include <Arduino.h>

void uiInit();
void uiUpdateValues(int tempC, int tempOil, float boost, float voltage);
void uiShowNoConnection();