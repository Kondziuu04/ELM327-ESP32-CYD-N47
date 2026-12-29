#include "elm327.h"
#include <BluetoothSerial.h>
#include "esp_bt_main.h"
#include "esp_gap_bt_api.h"
#include "cpu_load.h"
#include "ui_view.h"

static BluetoothSerial SerialBT;
static uint8_t elmMAC[6] = {0x00, 0x1D, 0xA5, 0x16, 0x1F, 0x40};

static void pumpUi(uint32_t durationMs) {
    const uint32_t t0 = millis();
    while (millis() - t0 < durationMs) {
        uiViewLoop();
        cpuLoadDelay(2);
    }
}

void elmBegin() {
    if (SerialBT.begin("obdDisplay", true)) {
        Serial.println("Start BT Classic success");
    } else {
        Serial.println("Start BT Classic fail");
    }
    esp_bt_gap_set_pin(ESP_BT_PIN_TYPE_FIXED, 4, (uint8_t *)"1234");
}

bool elmIsConnected() {
    return SerialBT.connected();
}

void sendOBDCommand(const char* cmd) {
    SerialBT.print(cmd);
    SerialBT.print("\r");
}

String readELM327(uint32_t timeoutMs) {
    String resp = "";
    resp.reserve(64);
    unsigned long t0 = millis();

    while (SerialBT.available()) {
        SerialBT.read();
    }

    while (millis() - t0 < timeoutMs) {
        while (SerialBT.available()) {
            const char c = SerialBT.read();
            if (c == '>') {
                if (resp.indexOf("SEARCHING...") == -1) {
                    return resp;
                }
                resp = "";
            }
            resp += c;
        }
        uiViewLoop();
        cpuLoadDelay(2);
    }
    return resp;
}

String cleanResp(String resp) {
    resp.replace("\r", " ");
    resp.replace("\n", " ");
    resp.replace(">", " ");
    while (resp.indexOf("  ") != -1) resp.replace("  ", " ");
    resp.trim();
    return resp;
}

bool sendAndVerify(const char* cmd, const char* expected, uint32_t timeoutMs) {
    if (!SerialBT.connected()) {
        Serial.print("Not connected, cannot send: ");
        Serial.println(cmd);
        return false;
    }

    sendOBDCommand(cmd);
    const String resp = cleanResp(readELM327());

    const bool ok = resp.indexOf(expected) != -1;
    if (!ok) {
        Serial.print("Command failed: ");
        Serial.print(cmd);
        Serial.print(" | Response: ");
        Serial.println(resp);
    }
    return ok;
}

bool connectAndInit(const bool fullReset) {
    const uint32_t t0 = millis();
    bool connected = false;

    while ((millis() - t0) < CONNECT_TIMEOUT_MS) {
        Serial.println("Try to connect...");
        cpuLoadBeginWait();
        connected = SerialBT.connect(elmMAC);
        cpuLoadEndWait();
        if (connected) {
            Serial.println("Connect!!!");
            break;
        }
        pumpUi(500);
    }

    if (!connected) {
        Serial.println("Fail to connect to ELM327");
        return false;
    }

    pumpUi(1200);

    while (SerialBT.available()) SerialBT.read();

    if (!SerialBT.connected()) {
        Serial.println("Lost connection to ELM327");
        return false;
    }

    if (fullReset) {
        if (!sendAndVerify("ATZ", "ELM327", ATZ_TIMEOUT_MS)) {
            Serial.println("ATZ failed");
            return false;
        }
        pumpUi(1200);
    }

    const char* atCommands[] = {
        "ATE0",
        "ATL0",
        "ATS0",
        "ATH0",
        "ATH1",
        "ATSP0",
        "ATSP6",
        "ATSH7E0"
    };

    for (const char* cmd : atCommands) {
        if (!sendAndVerify(cmd, "OK")) {
            Serial.println("Failed with atCommands");
            Serial.print(cmd);
            return false;
        }
        pumpUi(200);
    }
    return true;
}