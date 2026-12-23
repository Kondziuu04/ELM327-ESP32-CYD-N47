#pragma once
#include <Arduino.h>
#include "config.h"

void elmBegin();
bool elmIsConnected();
bool connectAndInit(bool fullReset);

void sendOBDCommand(const char* cmd);
String readELM327(uint32_t timeoutMs = 1200);
String cleanResp(String resp);
bool sendAndVerify(const char* cmd, const char* expected, uint32_t timeoutMs = DEFAULT_AT_TIMEOUT_MS);