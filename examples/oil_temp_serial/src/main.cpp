/*
 * ELM327 -> ESP32: temperatura oleju BMW na Serial Monitor
 * ---------------------------------------------------------------------------
 * Uproszczona wersja projektu ELM327-ESP32-CYD-N47: bez ekranu, bez LVGL.
 * Laczy sie z adapterem ELM327 po Bluetooth Classic (SPP), konfiguruje go
 * i cyklicznie odczytuje temperature oleju silnika, wypisujac wynik na
 * Serial Monitor.
 *
 * Zrodlo odczytu (jak w projekcie glownym):
 *   - BMW (N47 / E-series, D-CAN): rozszerzony PID 2C 10 04 58
 *     (service 0x2C "read data by local identifier", lokalne ID 0x1004,
 *      parametr 0x58 = temperatura oleju), wzor: raw * 0.01 - 100 [C]
 *   - fallback: standardowy PID OBD-II 01 5C (Engine oil temperature),
 *     wzor: A - 40 [C]
 *
 * Konfiguracja sprzetu (MAC adaptera, PIN) jest w sekcji "USER CONFIG".
 *
 * Uruchomienie (PlatformIO):
 *   pio run -t upload -t monitor
 * lub recznie:
 *   pio run -t upload && pio device monitor -b 115200
 * ---------------------------------------------------------------------------
 */

#include <Arduino.h>
#include <BluetoothSerial.h>

#include "esp_bt_main.h"
#include "esp_gap_bt_api.h"

// ------------------------------- USER CONFIG -------------------------------
// Adres MAC Twojego adaptera ELM327 (ten sam, co w src/elm327.cpp).
uint8_t ELM_MAC[6] = {0x00, 0x1D, 0xA5, 0x16, 0x1F, 0x40};

// PIN parowania, ktory ESP32 narzuca adapterowi (zwykle 1234 lub 0000).
char BT_PIN[] = "1234";

// Co ile milisekund odpytywac ECU.
constexpr uint32_t SAMPLE_INTERVAL_MS = 1000;

// Timeout pojedynczej komendy AT / OBD.
constexpr uint32_t COMMAND_TIMEOUT_MS = 1200;

// Timeout resetu adaptera (ATZ) - adaptery potrzebuja nawet 3-4 s.
constexpr uint32_t RESET_TIMEOUT_MS = 5000;

// Ile czasu probujemy nawiazac polaczenie BT.
constexpr uint32_t CONNECT_TIMEOUT_MS = 10000;

// Przesuniecie (w bajtach) danych temperatury za echem "6C 10 04 58".
// Na N47 dane sa od razu za echem (0). Jesli na Twoim ECU wartosc wychodzi
// bzdurna, porownaj wydrukowana surowa odpowiedz i skoryguj te wartosc.
constexpr int BMW_OIL_DATA_OFFSET = 0;

// Po dwoch nieudanych odczytach BMW sprobuj standardowego PID 01 5C
// (i odwrotnie). Wylacz, jesli chcesz trzymac sie tylko jednego trybu.
constexpr bool USE_STANDARD_PID_FALLBACK = true;
// ---------------------------------------------------------------------------

namespace {

BluetoothSerial SerialBT;

const char* const BMW_OIL_COMMAND = "2C100458";
const char* const STANDARD_OIL_COMMAND = "015C";

// Tryb odpytywania ECU.
enum class SetupMode { Bmw, Standard };

const char* modeName(SetupMode mode) {
    return mode == SetupMode::Bmw ? "BMW 2C100458" : "OBD 015C";
}

// Wynik pojedynczego odczytu.
struct OilReading {
    bool valid = false;
    float celsius = 0.0f;
    String raw;   // surowa odpowiedz adaptera (do diagnostyki)
    String note;  // powod bledu, gdy valid == false
};

// ----------------------------- ELM327 helpers ------------------------------

void flushRx() {
    while (SerialBT.available()) {
        SerialBT.read();
    }
}

// Czyta odpowiedz az do znaku zachety '>' albo do uplywu timeoutu.
String readUntilPrompt(uint32_t timeoutMs) {
    String resp;
    resp.reserve(64);

    const uint32_t t0 = millis();
    while (millis() - t0 < timeoutMs) {
        while (SerialBT.available()) {
            const char c = static_cast<char>(SerialBT.read());
            if (c == '>') {
                return resp;
            }
            resp += c;
        }
        delay(1);
    }
    return resp;
}

String sendCommand(const char* command, uint32_t timeoutMs = COMMAND_TIMEOUT_MS) {
    flushRx();
    SerialBT.print(command);
    SerialBT.print('\r');
    return readUntilPrompt(timeoutMs);
}

// Usuwa CR/LF/'>' i podwojne spacje, zamienia na wielkie litery.
String tidyResponse(String resp) {
    resp.replace("SEARCHING...", " ");
    resp.replace("\r", " ");
    resp.replace("\n", " ");
    resp.replace(">", " ");
    while (resp.indexOf("  ") != -1) {
        resp.replace("  ", " ");
    }
    resp.trim();
    resp.toUpperCase();
    return resp;
}

// Zostawia same znaki hex - ulatwia parsowanie odpowiedzi z/bez spacji.
String hexDigitsOnly(const String& text) {
    String hex;
    hex.reserve(text.length());
    for (unsigned int i = 0; i < text.length(); ++i) {
        const char c = text[i];
        if (isxdigit(static_cast<unsigned char>(c))) {
            hex += c;
        }
    }
    return hex;
}

// Wartosc bajtu na pozycji pos (w znakach hex), -1 gdy brak danych.
int hexByteAt(const String& hex, unsigned int pos) {
    if (pos + 2 > hex.length()) {
        return -1;
    }
    const String byteText = hex.substring(pos, pos + 2);
    return static_cast<int>(strtol(byteText.c_str(), nullptr, 16));
}

bool plausibleTemperature(float celsius) {
    return celsius > -40.0f && celsius < 250.0f;
}

// Wspolna weryfikacja: puste odpowiedzi, NO DATA, bledy magistrali.
bool failIfNoData(const String& resp, OilReading* out) {
    if (resp.length() == 0) {
        out->note = "brak odpowiedzi (timeout)";
        return true;
    }
    if (resp.indexOf("NODATA") != -1 || resp.indexOf("NO DATA") != -1) {
        out->note = "NO DATA - ECU nie odpowiedzial";
        return true;
    }
    if (resp.indexOf("CAN ERROR") != -1 || resp.indexOf("CANERROR") != -1) {
        out->note = "CAN ERROR";
        return true;
    }
    if (resp.indexOf("BUFFER FULL") != -1) {
        out->note = "BUFFER FULL";
        return true;
    }
    if (resp.indexOf("UNABLE TO CONNECT") != -1 || resp.indexOf("ERROR") != -1) {
        out->note = "adapter zglosil blad (" + resp + ")";
        return true;
    }
    return false;
}

// ------------------------------- parsowanie --------------------------------

// BMW: odpowiedz zawiera echo "6C 10 04 58", za nim 2 bajty temperatury.
// Przyklad: "612 07 6C 10 04 58 2D 5A" -> raw = 0x2D5A = 11610 -> 16.1 C
OilReading parseBmwOilTemp(const String& rawResponse) {
    OilReading reading;
    reading.raw = tidyResponse(rawResponse);
    const String& resp = reading.raw;

    if (failIfNoData(resp, &reading)) {
        return reading;
    }

    const String hex = hexDigitsOnly(resp);

    // Pozytywne potwierdzenie uslugi 0x2C (2C + 0x40 = 6C) i echa parametru.
    int dataPos = -1;
    const int fullEcho = hex.indexOf("6C100458");
    if (fullEcho >= 0) {
        dataPos = fullEcho + 8;
    } else {
        const int shortEcho = hex.indexOf("6C10");
        if (shortEcho >= 0) {
            dataPos = shortEcho + 4;
        }
    }

    if (dataPos >= 0) {
        dataPos += BMW_OIL_DATA_OFFSET * 2;
        const int hi = hexByteAt(hex, static_cast<unsigned int>(dataPos));
        const int lo = hexByteAt(hex, static_cast<unsigned int>(dataPos + 2));

        if (hi >= 0 && lo >= 0) {
            const int raw16 = (hi << 8) | lo;
            reading.celsius = static_cast<float>(raw16) * 0.01f - 100.0f;
            reading.valid = plausibleTemperature(reading.celsius);
            if (!reading.valid) {
                reading.note = "odczyt poza zakresem - sprawdz surowa odpowiedz";
            }
            return reading;
        }
    }

    if (hex.indexOf("7F2C") >= 0) {
        reading.note = "ECU odrzucil zadanie 2C (7F 2C xx) - zly adres/tryb";
    } else if (hex.indexOf("7F") == 0) {
        reading.note = "negative response (" + hex + ")";
    } else {
        reading.note = "nieznany format odpowiedzi";
    }
    return reading;
}

// Standardowy PID 01 5C: odpowiedz "41 5C XX", temperatura = XX - 40.
OilReading parseStandardOilTemp(const String& rawResponse) {
    OilReading reading;
    reading.raw = tidyResponse(rawResponse);
    const String& resp = reading.raw;

    if (failIfNoData(resp, &reading)) {
        return reading;
    }

    const String hex = hexDigitsOnly(resp);
    const int idx = hex.indexOf("415C");
    if (idx >= 0) {
        const int value = hexByteAt(hex, static_cast<unsigned int>(idx + 4));
        if (value >= 0) {
            reading.celsius = static_cast<float>(value) - 40.0f;
            reading.valid = plausibleTemperature(reading.celsius);
            if (!reading.valid) {
                reading.note = "odczyt poza zakresem";
            }
            return reading;
        }
    }

    reading.note = "PID 01 5C niedostepny w tym ECU";
    return reading;
}

// ----------------------------- konfiguracja ELM ----------------------------

bool sendAndCheck(const char* command, const char* expected,
                  uint32_t timeoutMs = COMMAND_TIMEOUT_MS) {
    const String resp = tidyResponse(sendCommand(command, timeoutMs));

    Serial.print(F("  "));
    Serial.print(command);
    Serial.print(F("  ->  "));
    Serial.println(resp.length() > 0 ? resp : String("<timeout>"));

    return resp.indexOf(expected) != -1;
}

bool configureAdapter(SetupMode mode) {
    Serial.print(F("[ELM] Konfiguracja adaptera, tryb: "));
    Serial.println(modeName(mode));

    if (!sendAndCheck("ATZ", "ELM", RESET_TIMEOUT_MS)) {
        Serial.println(F("[ELM] Brak odpowiedzi na ATZ - zly adapter lub PIN"));
        return false;
    }
    delay(300);

    const char* const common[] = {"ATE0", "ATL0", "ATS0", "ATH1", "ATSP6"};
    for (const char* cmd : common) {
        if (!sendAndCheck(cmd, "OK")) {
            Serial.print(F("[ELM] Komenda nie powiodla sie: "));
            Serial.println(cmd);
            return false;
        }
    }

    if (mode == SetupMode::Bmw) {
        // Rozszerzone adresowanie BMW (D-CAN): nadawanie 6F1, odbior 612,
        // adres rozszerzony 0x12 i wlasna ramka flow-control.
        const char* const bmw[] = {"ATSH6F1", "ATFCSH6F1", "ATFCSD12300F02",
                                   "ATFCSM1", "ATCEA12", "ATCRA612"};
        for (const char* cmd : bmw) {
            if (!sendAndCheck(cmd, "OK")) {
                Serial.print(F("[ELM] Komenda nie powiodla sie: "));
                Serial.println(cmd);
                return false;
            }
        }
    } else {
        // Standardowy naglowek 11-bit dla PID-ow OBD-II (7E0 / odpowiedz 7E8).
        const char* const obd[] = {"ATSH7E0", "ATCRA7E8"};
        for (const char* cmd : obd) {
            if (!sendAndCheck(cmd, "OK")) {
                Serial.print(F("[ELM] Komenda nie powiodla sie: "));
                Serial.println(cmd);
                return false;
            }
        }
    }

    Serial.println(F("[ELM] Adapter gotowy"));
    return true;
}

// ---------------------------------- loop -----------------------------------

SetupMode currentMode = SetupMode::Bmw;
bool adapterReady = false;
uint32_t lastSampleMs = 0;
uint8_t failedReads = 0;

bool connectToAdapter() {
    if (SerialBT.connected()) {
        return true;
    }

    Serial.print(F("[BT] Laczenie z ELM327 "));
    for (int i = 0; i < 6; ++i) {
        Serial.printf("%02X", ELM_MAC[i]);
        if (i < 5) {
            Serial.print(':');
        }
    }
    Serial.println();

    const uint32_t t0 = millis();
    while (millis() - t0 < CONNECT_TIMEOUT_MS) {
        if (SerialBT.connect(ELM_MAC)) {
            Serial.println(F("[BT] Polaczono"));
            return true;
        }
        delay(500);
    }

    Serial.println(F("[BT] Nie udalo sie polaczyc (sprawdz MAC i PIN)"));
    return false;
}

OilReading queryOilTemperature(SetupMode mode) {
    if (mode == SetupMode::Bmw) {
        return parseBmwOilTemp(sendCommand(BMW_OIL_COMMAND));
    }
    return parseStandardOilTemp(sendCommand(STANDARD_OIL_COMMAND));
}

void printReading(const OilReading& reading, SetupMode mode) {
    Serial.print(mode == SetupMode::Bmw ? F("[OIL] BMW  ") : F("[OIL] STD  "));

    if (reading.valid) {
        Serial.print(reading.celsius, 1);
        Serial.print(F(" C"));
    } else {
        Serial.print(F("--- ("));
        Serial.print(reading.note);
        Serial.print(F(")"));
    }

    Serial.print(F("   | resp: "));
    Serial.println(reading.raw.length() > 0 ? reading.raw : String("<brak>"));
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(1500);  // czas na otwarcie Serial Monitora

    Serial.println();
    Serial.println(F("=== ESP32 + ELM327: temperatura oleju BMW (N47) ==="));

    if (SerialBT.begin("ESP32_OilTemp", true)) {
        Serial.println(F("[BT] Bluetooth Classic uruchomiony"));
    } else {
        Serial.println(F("[BT] Nie udalo sie uruchomic Bluetooth"));
    }
    esp_bt_gap_set_pin(ESP_BT_PIN_TYPE_FIXED, sizeof(BT_PIN) - 1,
                       reinterpret_cast<uint8_t*>(BT_PIN));
}

void loop() {
    if (!connectToAdapter()) {
        adapterReady = false;
        delay(2000);
        return;
    }

    if (!adapterReady) {
        adapterReady = configureAdapter(currentMode);
        failedReads = 0;
        if (!adapterReady) {
            Serial.println(F("[ELM] Konfiguracja nieudana - ponawiam za 2 s"));
            delay(2000);
            return;
        }
    }

    const uint32_t now = millis();
    if (now - lastSampleMs < SAMPLE_INTERVAL_MS) {
        delay(5);
        return;
    }
    lastSampleMs = now;

    const OilReading reading = queryOilTemperature(currentMode);
    printReading(reading, currentMode);

    if (reading.valid) {
        failedReads = 0;
        return;
    }

    ++failedReads;
    if (USE_STANDARD_PID_FALLBACK && failedReads >= 2) {
        currentMode = (currentMode == SetupMode::Bmw) ? SetupMode::Standard
                                                      : SetupMode::Bmw;
        failedReads = 0;
        adapterReady = false;  // wymusza ATZ + rekonfiguracje nowego trybu
        Serial.print(F("[MODE] Przelaczam na tryb: "));
        Serial.println(modeName(currentMode));
    }
}
