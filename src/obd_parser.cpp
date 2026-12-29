#include "obd_parser.h"
#include "config.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

int parseCoolantTemp(const String& resp) {
    int idx = resp.indexOf("41 05");
    if (idx == -1) idx = resp.indexOf("4105"); // format for 41 05 XX or 4105XX
    if (idx != -1 && idx + 4 <= resp.length()) {

        String hexByte;
        if (resp[idx + 4] == ' ') hexByte = resp.substring(idx + 5, idx + 7);
        else hexByte = resp.substring(idx + 4, idx + 6);
        int val = strtol(hexByte.c_str(), nullptr, 16);
        return val - 40;// formula
    }
    return -1000;
}

bool isBMW = true;

namespace {

const char* lastOilTempDiagnostic = "not parsed";

bool oilTemperatureFromBmwLine(String line,
                               float* temperature,
                               const char** diagnostic) {
    line.replace("SEARCHING...", " ");
    line.replace(">", " ");
    line.trim();
    line.toUpperCase();
    if (line.length() == 0) {
        return false;
    }
    if (line.indexOf("NO DATA") >= 0 || line.indexOf("NODATA") >= 0 ||
        line.indexOf("ERROR") >= 0 || line.indexOf("BUFFER FULL") >= 0 ||
        line.indexOf("UNABLE TO CONNECT") >= 0) {
        *diagnostic = "ELM reported no data or an adapter error";
        return false;
    }

    String hex;
    hex.reserve(line.length());
    for (unsigned int i = 0; i < line.length(); ++i) {
        const char c = line[i];
        if (isxdigit(static_cast<unsigned char>(c))) {
            hex += c;
        } else if (!isspace(static_cast<unsigned char>(c)) &&
                   c != ':' && c != ',') {
            *diagnostic = "response contains unexpected non-hex characters";
            return false;
        }
    }

    if (hex.indexOf("7F2C") >= 0) {
        *diagnostic = "BMW ECU returned negative response 7F 2C";
        return false;
    }

    constexpr char BMW_FULL_POSITIVE_RESPONSE[] = "6C100458";
    constexpr char BMW_SHORT_POSITIVE_RESPONSE[] = "6C10";
    const char* responseMarker = BMW_FULL_POSITIVE_RESPONSE;
    int echoIndex = hex.indexOf(BMW_FULL_POSITIVE_RESPONSE);
    if (echoIndex < 0) {
        responseMarker = BMW_SHORT_POSITIVE_RESPONSE;
        echoIndex = hex.indexOf(BMW_SHORT_POSITIVE_RESPONSE);
    }
    if (echoIndex < 0) {
        *diagnostic = "BMW positive response 6C100458 or 6C10 not found";
        return false;
    }

    const unsigned int dataIndex =
        static_cast<unsigned int>(echoIndex) +
        strlen(responseMarker) +
        BMW_OIL_DATA_OFFSET * 2U;
    if (dataIndex + 4U > hex.length()) {
        *diagnostic = "BMW positive response truncated before temperature data";
        return false;
    }

    char rawText[5] = {
        hex[dataIndex], hex[dataIndex + 1],
        hex[dataIndex + 2], hex[dataIndex + 3], '\0'
    };
    const long raw = strtol(rawText, nullptr, 16);
    const float decoded = static_cast<float>(raw) * 0.01f - 100.0f;
    if (decoded <= -40.0f || decoded >= 250.0f) {
        *diagnostic = "decoded BMW temperature is outside plausible range";
        return false;
    }

    *temperature = decoded;
    *diagnostic = responseMarker == BMW_FULL_POSITIVE_RESPONSE
        ? "valid BMW response with full echo"
        : "valid BMW response with short 6C10 echo";
    return true;
}

bool oilTemperatureFromBmwResponse(const String& response,
                                   float* temperature,
                                   const char** diagnostic) {
    unsigned int lineStart = 0;
    for (unsigned int i = 0; i <= response.length(); ++i) {
        if (i == response.length() || response[i] == '\r' ||
            response[i] == '\n') {
            const String line = response.substring(lineStart, i);
            if (oilTemperatureFromBmwLine(line, temperature, diagnostic)) {
                return true;
            }
            lineStart = i + 1;
        }
    }
    return false;
}

}  // namespace

float parseOilTemp(const String& resp) {
    float bmwTemperature = 0.0f;
    lastOilTempDiagnostic = "invalid BMW response";
    if (oilTemperatureFromBmwResponse(
            resp, &bmwTemperature, &lastOilTempDiagnostic)) {
        isBMW = true;
        return bmwTemperature;
    }

    const int spacedPidIndex = resp.indexOf("41 5C");
    const int compactPidIndex = resp.indexOf("415C");
    const bool spacedPid = spacedPidIndex >= 0;
    const int idx = spacedPid ? spacedPidIndex : compactPidIndex;
    if (idx != -1) {
        unsigned int payloadIndex = static_cast<unsigned int>(idx) +
            (spacedPid ? 5U : 4U);
        if (payloadIndex < resp.length() && isspace(
                static_cast<unsigned char>(resp[payloadIndex]))) {
            ++payloadIndex;
        }
        const String hexValue = resp.substring(payloadIndex, payloadIndex + 2U);

        if (hexValue.length() == 2 &&
            isxdigit(static_cast<unsigned char>(hexValue[0])) &&
            isxdigit(static_cast<unsigned char>(hexValue[1]))) {
            const int temp = strtol(hexValue.c_str(), nullptr, 16);
            isBMW = false;
            lastOilTempDiagnostic = "valid standard PID 015C response";
            return static_cast<float>(temp) - 40.0f;
        }
        lastOilTempDiagnostic = "standard PID 015C response truncated or malformed";
    } else if (resp.length() == 0) {
        lastOilTempDiagnostic = "empty ELM response";
    }
    return -1000.0f;
}

const char* oilTempParseDiagnostic() {
    return lastOilTempDiagnostic;
}

float parseVoltage(const String& resp) {
    int idx = resp.indexOf("41 42");
    if (idx == -1) idx = resp.indexOf("4142");
    if (idx == -1) return -1.0f;  // error

    // format "41 42 XX YY" or "4142XXYY"
    String hexByte1, hexByte2;
    if (resp[idx + 4] == ' ') {
        hexByte1 = resp.substring(idx + 5, idx + 7);
        hexByte2 = resp.substring(idx + 8, idx + 10);
    } else {
        hexByte1 = resp.substring(idx + 4, idx + 6);
        hexByte2 = resp.substring(idx + 6, idx + 8);
    }

    int A = strtol(hexByte1.c_str(), nullptr, 16);
    int B = strtol(hexByte2.c_str(), nullptr, 16);

    return (256.0f * static_cast<float>(A) + static_cast<float>(B)) / 1000.0f;
}

float parseMAP(const String& resp) {
    int idx = resp.indexOf("41 0B");
    if (idx == -1) idx = resp.indexOf("410B");
    if (idx == -1) return -1.0f;

    String hexByte;
    if (resp[idx + 4] == ' ') {
        hexByte = resp.substring(idx + 5, idx + 7);
    } else {
        hexByte = resp.substring(idx + 4, idx + 6);
    }

    return static_cast<float>(strtol(hexByte.c_str(), nullptr, 16));  // kPa
}

float parseBARO(const String& resp) {
    int idx = resp.indexOf("41 33");
    if (idx == -1) idx = resp.indexOf("4133");
    if (idx == -1) return -1.0f;

    String hexByte;
    if (resp[idx + 4] == ' ') {
        hexByte = resp.substring(idx + 5, idx + 7);
    } else {
        hexByte = resp.substring(idx + 4, idx + 6);
    }

    return static_cast<float>(strtol(hexByte.c_str(), nullptr, 16));  // kPa
}