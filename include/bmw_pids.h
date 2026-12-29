#pragma once

#include <Arduino.h>

struct BmwPid {
    const char* name;
    const char* identifier;
    float multiplier;
    float offset;
    const char* unit;
    uint8_t displayPrecision;
    uint8_t dataBytes;
};

struct BmwPidReading {
    const BmwPid* pid = nullptr;
    bool valid = false;
    uint16_t rawValue = 0;
    float value = 0.0f;
    String response;
    String note;
};

enum BmwPidIndex : uint8_t {
    BMW_PID_DPF_REMAINING_DISTANCE,
    BMW_PID_RAIL_PRESSURE_ACTUAL,
    BMW_PID_RAIL_PRESSURE_EXPECTED,
    BMW_PID_BOOST_PRESSURE_ACTUAL,
    BMW_PID_BOOST_PRESSURE_EXPECTED,
    BMW_PID_FUEL_PUMP_RATE,
    BMW_PID_ACTUAL_GEAR,
    BMW_PID_INTAKE_TEMPERATURE,
    BMW_PID_ENGINE_RPM,
    BMW_PID_COUNT
};

extern const BmwPid BMW_PIDS[BMW_PID_COUNT];

BmwPidReading parseBmwPid(const BmwPid& pid, const String& rawResponse);
