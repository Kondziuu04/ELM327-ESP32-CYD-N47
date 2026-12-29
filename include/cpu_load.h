#pragma once

#include <Arduino.h>

void cpuLoadBeginIteration();
void cpuLoadBeginWait();
void cpuLoadEndWait();
void cpuLoadDelay(uint32_t durationMs);
uint8_t cpuLoadEndIteration();
