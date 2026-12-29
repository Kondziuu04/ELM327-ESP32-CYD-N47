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
    uint8_t cpuUsagePercent;
    bool elmConnected;

    UiReading vehicleVoltage;
    UiReading coolantTempC;
    UiReading oilTempC;
    UiReading boostBar;
    UiReading boostExpectedBar;
    UiReading intakeTempC;
    UiReading dpfRegenKm;
    UiReading commonRailActualBar;
    UiReading commonRailExpectedBar;
    UiReading fuelPumpFlowLph;
    UiReading actualGear;
    UiReading rpm;

    UiData()
        : batteryPercent(100),
          cpuUsagePercent(0),
          elmConnected(false) {}
};
