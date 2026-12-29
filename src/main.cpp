#include <Arduino.h>

#include "config.h"
#include "elm327.h"
#include "bmw_pids.h"
#include "cpu_load.h"
#include "obd_parser.h"
#include "ui_view.h"

#include <cstdio>

namespace {

constexpr uint32_t CONNECTION_RETRY_INTERVAL = 10000;
constexpr uint8_t ESP_BATTERY_PLACEHOLDER_PERCENT = 75;
constexpr uint32_t BMW_PID_UPDATE_INTERVAL = 100;

UiData uiData;
bool elmInitialized = false;
bool connectionAttempted = false;
uint32_t lastConnectionAttempt = 0;
uint32_t lastUiUpdate = 0;
uint32_t lastTempUpdate = 0;
uint32_t lastBoostUpdate = 0;
uint32_t lastVoltageUpdate = 0;
uint32_t lastBmwPidUpdate = 0;
uint8_t nextBmwPid = 0;

void invalidateVehicleReadings() {
    uiData.coolantTempC = {};
    uiData.oilTempC = {};
    uiData.intakeTempC = {};
    uiData.boostBar = {};
    uiData.boostExpectedBar = {};
    uiData.dpfRegenKm = {};
    uiData.commonRailActualBar = {};
    uiData.commonRailExpectedBar = {};
    uiData.fuelPumpFlowLph = {};
    uiData.actualGear = {};
    uiData.rpm = {};
    uiData.vehicleVoltage = {};
}

void invalidateBmwOnlyReadings() {
    uiData.intakeTempC = {};
    uiData.boostExpectedBar = {};
    uiData.dpfRegenKm = {};
    uiData.commonRailActualBar = {};
    uiData.commonRailExpectedBar = {};
    uiData.fuelPumpFlowLph = {};
    uiData.actualGear = {};
    uiData.rpm = {};
}

void applyBmwPidReading(uint8_t index, const BmwPidReading& reading) {
    const UiReading value = reading.valid
        ? UiReading{reading.value, true}
        : UiReading{};

    switch (index) {
        case BMW_PID_DPF_REMAINING_DISTANCE:
            uiData.dpfRegenKm = value;
            break;
        case BMW_PID_RAIL_PRESSURE_ACTUAL:
            uiData.commonRailActualBar = value;
            break;
        case BMW_PID_RAIL_PRESSURE_EXPECTED:
            uiData.commonRailExpectedBar = value;
            break;
        case BMW_PID_BOOST_PRESSURE_ACTUAL:
            uiData.boostBar = value;
            break;
        case BMW_PID_BOOST_PRESSURE_EXPECTED:
            uiData.boostExpectedBar = value;
            break;
        case BMW_PID_FUEL_PUMP_RATE:
            uiData.fuelPumpFlowLph = value;
            break;
        case BMW_PID_ACTUAL_GEAR:
            uiData.actualGear = value;
            break;
        case BMW_PID_INTAKE_TEMPERATURE:
            uiData.intakeTempC = value;
            break;
        case BMW_PID_ENGINE_RPM:
            uiData.rpm = value;
            break;
        default:
            break;
    }
}

void readTemperatures(uint32_t now) {
    if (now - lastTempUpdate < TEMP_UPDATE_INTERVAL) {
        return;
    }
    lastTempUpdate = now;

    sendOBDCommand("0105");
    const int coolant = parseCoolantTemp(cleanResp(readELM327()));
    uiData.coolantTempC = coolant >= -40 && coolant <= 200
        ? UiReading{static_cast<float>(coolant), true}
        : UiReading{};

    sendOBDCommand(isBMW ? "2C100458" : "015C");
    const String oilResponse = readELM327();
    const float oil = parseOilTemp(oilResponse);
    uiData.oilTempC = oil >= -40.0f && oil <= 200.0f
        ? UiReading{oil, true}
        : UiReading{};
    if (!uiData.oilTempC.valid) {
        String diagnosticResponse = oilResponse;
        diagnosticResponse.replace("\r", " ");
        diagnosticResponse.replace("\n", " ");
        diagnosticResponse.replace(">", " ");
        diagnosticResponse.trim();
        const bool responseTruncated = diagnosticResponse.length() > 160;
        if (responseTruncated) {
            diagnosticResponse = diagnosticResponse.substring(0, 160);
        }
        Serial.print("[OIL] invalid; raw=\"");
        Serial.print(diagnosticResponse);
        if (responseTruncated) {
            Serial.print("...");
        }
        Serial.print("\" reason=");
        if (oil > 200.0f) {
            Serial.println("parsed value exceeds UI range (-40..200 C)");
        } else {
            Serial.println(oilTempParseDiagnostic());
        }
    }
}

void readBoost(uint32_t now) {
    if (now - lastBoostUpdate < BOOST_UPDATE_INTERVAL) {
        return;
    }
    lastBoostUpdate = now;

    sendOBDCommand("010B");
    const float map = parseMAP(cleanResp(readELM327()));
    sendOBDCommand("0133");
    const float barometricPressure = parseBARO(cleanResp(readELM327()));
    const float boostHpa = (map - barometricPressure) * 10.0f;
    uiData.boostBar = map > 0.0f && barometricPressure > 0.0f &&
                   boostHpa >= 0.0f && boostHpa <= 10000.0f
        ? UiReading{boostHpa / 1000.0f, true}
        : UiReading{};
}

void readBmwPid(uint32_t now) {
    if (!isBMW) {
        invalidateBmwOnlyReadings();
        return;
    }
    if (now - lastBmwPidUpdate < BMW_PID_UPDATE_INTERVAL) {
        return;
    }
    lastBmwPidUpdate = now;

    const BmwPid& pid = BMW_PIDS[nextBmwPid];
    char command[11];
    std::snprintf(command, sizeof(command), "2C%s", pid.identifier);
    sendOBDCommand(command);
    const BmwPidReading reading = parseBmwPid(pid, readELM327());
    applyBmwPidReading(nextBmwPid, reading);

    if (nextBmwPid == BMW_PID_ENGINE_RPM) {
        Serial.print("[RPM] ");
        if (reading.valid) {
            Serial.print(reading.value, pid.displayPrecision);
            Serial.print(" rpm | raw=0x");
            Serial.print(reading.rawValue, HEX);
        } else {
            Serial.print("--- (");
            Serial.print(reading.note);
            Serial.print(')');
        }
        Serial.print(" | response: ");
        Serial.println(reading.response.length() > 0
                           ? reading.response
                           : String("<empty>"));
    }

    nextBmwPid =
        static_cast<uint8_t>((nextBmwPid + 1U) % BMW_PID_COUNT);
}

void readVehicleVoltage(uint32_t now) {
    if (now - lastVoltageUpdate < VOLTAGE_UPDATE_INTERVAL) {
        return;
    }
    lastVoltageUpdate = now;

    sendOBDCommand("0142");
    const float voltage = parseVoltage(cleanResp(readELM327()));
    uiData.vehicleVoltage = voltage >= 0.0f && voltage <= 30.0f
        ? UiReading{voltage, true}
        : UiReading{};
}

}  // namespace

void setup() {
    Serial.begin(115200);
    uiData.batteryPercent = ESP_BATTERY_PLACEHOLDER_PERCENT;
    uiViewInit();
    uiViewLoop();
    elmBegin();
}

void loop() {
    cpuLoadBeginIteration();
    uint32_t now = millis();
    bool connected = elmIsConnected();

    if (!connected) {
        elmInitialized = false;
        invalidateVehicleReadings();
    }

    if ((!connected || !elmInitialized) &&
        (!connectionAttempted || now - lastConnectionAttempt >= CONNECTION_RETRY_INTERVAL)) {
        connectionAttempted = true;
        elmInitialized = connectAndInit(true);
        lastConnectionAttempt = millis();
        connected = elmIsConnected();
    }

    uiData.elmConnected = connected;
    if (connected && elmInitialized) {
        readTemperatures(now);
        if (isBMW) {
            readBmwPid(now);
        } else {
            invalidateBmwOnlyReadings();
            readBoost(now);
        }
        readVehicleVoltage(now);
    } else {
        invalidateVehicleReadings();
    }

    now = millis();
    uiViewLoop();
    cpuLoadDelay(5);
    uiData.cpuUsagePercent = cpuLoadEndIteration();

    if (now - lastUiUpdate >= UI_UPDATE_INTERVAL) {
        lastUiUpdate = now;
        uiViewSetData(uiData);
    }
}
