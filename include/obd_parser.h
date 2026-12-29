#pragma once
#include <Arduino.h>

extern bool isBMW;

int parseCoolantTemp(const String& resp);
float parseOilTemp(const String& resp);
const char* oilTempParseDiagnostic();
float parseVoltage(const String& resp);
float parseMAP(const String& resp);
float parseBARO(const String& resp);