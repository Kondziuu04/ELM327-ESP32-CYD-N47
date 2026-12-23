#include "obd_parser.h"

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

    float parseOilTemp(const String& resp) {
        // for BMW
        if (resp.startsWith("7E8")) {
            String temp = resp;
            temp.remove(0, 4);  // remove "7E8 "
            temp.trim();

            if (temp.length() >= 4) {
                String hexHi = temp.substring(0, 2);
                String hexLo = temp.substring(2, 4);
                int hi = strtol(hexHi.c_str(), NULL, 16);
                int lo = strtol(hexLo.c_str(), NULL, 16);
                int raw = (hi << 8) | lo;
                isBMW = true;
                return static_cast<float>(raw) * 0.01f - 100.0f;// formula
            }
        }
        // for standard pids
        else if (resp.indexOf("41 5C") != -1 || resp.indexOf("415C") != -1) {
            int idx = resp.indexOf("41 5C");
            if (idx == -1) idx = resp.indexOf("415C");

            // format "41 5C XX" or "415CXX"
            String hexVal;
            if (resp[idx + 4] == ' ') {
                hexVal = resp.substring(idx + 5, idx + 7);
            } else {
                hexVal = resp.substring(idx + 4, idx + 6);
            }

            int temp = strtol(hexVal.c_str(), nullptr, 16);
            isBMW = false;
            return static_cast<float>(temp) - 40.0f;// formula
        }
        return -1000.0f;  // if error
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