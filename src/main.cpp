#include <Arduino.h>

#include "config.h"
#include "elm327.h"
#include "obd_parser.h"
#include "ui_view.h"

namespace {

constexpr uint32_t CONNECTION_RETRY_INTERVAL = 10000;
constexpr uint8_t ESP_BATTERY_PLACEHOLDER_PERCENT = 75;

UiData uiData;
bool elmInitialized = false;
bool connectionAttempted = false;
uint32_t lastConnectionAttempt = 0;
uint32_t lastUiUpdate = 0;
uint32_t lastTempUpdate = 0;
uint32_t lastBoostUpdate = 0;
uint32_t lastVoltageUpdate = 0;

void invalidateVehicleReadings() {
    uiData.coolantTempC = {};
    uiData.oilTempC = {};
    uiData.intakeTempC = {};
    uiData.boostBar = {};
    uiData.boostActualHpa = {};
    uiData.boostExpectedHpa = {};
    uiData.dpfRegenKm = {};
    uiData.commonRailActualBar = {};
    uiData.commonRailExpectedBar = {};
    uiData.fuelPumpFlowLph = {};
    uiData.rpm = {};
    uiData.vehicleVoltage = {};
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
    uiData.boostActualHpa = uiData.boostBar.valid
        ? UiReading{uiData.boostBar.value * 1000.0f, true}
        : UiReading{};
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
        readBoost(now);
        readVehicleVoltage(now);
    } else {
        invalidateVehicleReadings();
    }

    now = millis();
    if (now - lastUiUpdate >= UI_UPDATE_INTERVAL) {
        lastUiUpdate = now;
        uiViewSetData(uiData);
    }

    uiViewLoop();
    delay(5);
}
