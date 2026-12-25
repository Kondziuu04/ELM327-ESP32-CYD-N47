#pragma once

#include <Arduino.h>

struct UiReading {
    float value;
    bool valid;

    UiReading() : value(0.0f), valid(false) {}
    UiReading(float readingValue, bool isValid) : value(readingValue), valid(isValid) {}
};

struct UiData {
    UiReading coolantTemp;
    UiReading oilTemp;
    UiReading intakeTemp;
    UiReading boost;
    UiReading dpfPressure;
    UiReading oilPressure;
    UiReading railPressure;
    UiReading rpm;
    UiReading vehicleVoltage;
    bool elmConnected = false;
    uint8_t espBatteryPercent = 75;
};

void uiViewInit();
void uiViewSetData(const UiData& data);
void uiViewLoop();
