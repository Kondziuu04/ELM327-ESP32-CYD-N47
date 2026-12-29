#include "bmw_pids.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

const BmwPid BMW_PIDS[BMW_PID_COUNT] = {
    {"DpfTotalRemainingDistance", "100BA4", 10.0f, 0.0f, "km", 0, 2},
    {"RailPressureActual", "100672", 0.045777f, 0.0f, "bar", 1, 2},
    {"RailPressureExpected", "100641", 0.045777f, 0.0f, "bar", 1, 2},
    {"BoostPressureActual", "10076D", 0.000091554f, 0.0f, "bar", 2, 2},
    {"BoostPressureExpected", "1001F4", 0.000091554f, 0.0f, "bar", 2, 2},
    {"PreSupplyFuelPumpRateActual", "100321", 0.003891f, 0.0f, "l/h", 1, 2},
    {"ActualGear", "100EA6", 1.0f, 0.0f, "", 0, 1},
    {"AirIntakeTemperature", "10076F", 0.01f, -100.0f, "°C", 1, 2},
    {"EngineRPM", "101881", 0.5f, 0.0f, "rpm", 0, 2},
};

namespace {

String tidyResponse(String response) {
    response.replace("SEARCHING...", " ");
    response.replace("\r", " ");
    response.replace("\n", " ");
    response.replace(">", " ");
    while (response.indexOf("  ") != -1) {
        response.replace("  ", " ");
    }
    response.trim();
    response.toUpperCase();
    return response;
}

String hexDigitsOnly(const String& text) {
    String hex;
    hex.reserve(text.length());
    for (unsigned int i = 0; i < text.length(); ++i) {
        const char c = text[i];
        if (isxdigit(static_cast<unsigned char>(c))) {
            hex += c;
        } else if (!isspace(static_cast<unsigned char>(c)) &&
                   c != ':' && c != ',') {
            return "";
        }
    }
    return hex;
}

}  // namespace

BmwPidReading parseBmwPid(const BmwPid& pid, const String& rawResponse) {
    BmwPidReading reading;
    reading.pid = &pid;
    reading.response = tidyResponse(rawResponse);

    if (reading.response.length() == 0) {
        reading.note = "empty response";
        return reading;
    }
    if (reading.response.indexOf("NODATA") >= 0 ||
        reading.response.indexOf("NO DATA") >= 0) {
        reading.note = "ECU returned NO DATA";
        return reading;
    }
    if (reading.response.indexOf("CAN ERROR") >= 0 ||
        reading.response.indexOf("CANERROR") >= 0 ||
        reading.response.indexOf("BUFFER FULL") >= 0 ||
        reading.response.indexOf("UNABLE TO CONNECT") >= 0 ||
        reading.response.indexOf("ERROR") >= 0) {
        reading.note = "ELM adapter reported an error";
        return reading;
    }

    const String hex = hexDigitsOnly(reading.response);
    if (hex.indexOf("7F2C") >= 0) {
        reading.note = "ECU rejected request 2C";
        return reading;
    }

    const int responsePosition = hex.indexOf("6C10");
    if (responsePosition < 0) {
        reading.note = "positive BMW response 6C10 not found";
        return reading;
    }

    const unsigned int dataPosition =
        static_cast<unsigned int>(responsePosition) + 4U;
    const unsigned int dataChars =
        static_cast<unsigned int>(pid.dataBytes) * 2U;
    if (dataPosition + dataChars > hex.length()) {
        reading.note = "response payload is truncated";
        return reading;
    }

    const String rawValueText =
        hex.substring(dataPosition, dataPosition + dataChars);
    reading.rawValue =
        static_cast<uint16_t>(strtoul(rawValueText.c_str(), nullptr, 16));
    reading.value =
        static_cast<float>(reading.rawValue) * pid.multiplier + pid.offset;
    reading.valid = true;
    return reading;
}
