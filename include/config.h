#pragma once
#include <Arduino.h>

constexpr uint32_t DEFAULT_AT_TIMEOUT_MS = 2000;
constexpr uint32_t ATZ_TIMEOUT_MS = 5000;
constexpr uint32_t CONNECT_TIMEOUT_MS = 10000;

constexpr unsigned long UI_UPDATE_INTERVAL = 500;
constexpr unsigned long TEMP_UPDATE_INTERVAL = 10000;
constexpr unsigned long BOOST_UPDATE_INTERVAL = 1000;
constexpr unsigned long VOLTAGE_UPDATE_INTERVAL = 2000;