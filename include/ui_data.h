#pragma once

#include <cstdint>

struct UiReading {
    float value;
    bool valid;

    UiReading(float reading = 0.0f, bool isValid = false)
        : value(reading), valid(isValid) {}
};

struct UiData {
    uint8_t batteryPercent;
    bool elmConnected;

    UiReading vehicleVoltage;
    UiReading coolantTempC;
    UiReading oilTempC;
    UiReading boostBar;
    UiReading boostActualHpa;
    UiReading boostExpectedHpa;
    UiReading intakeTempC;
    UiReading dpfRegenKm;
    UiReading commonRailActualBar;
    UiReading commonRailExpectedBar;
    UiReading fuelPumpFlowLph;
    UiReading rpm;

    UiData()
        : batteryPercent(100),
          elmConnected(false) {}
};
