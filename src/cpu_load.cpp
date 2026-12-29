#include "cpu_load.h"

#include <esp_timer.h>

namespace {

constexpr int64_t CPU_LOAD_SAMPLE_INTERVAL_US = 1000000;

int64_t iterationStartUs = 0;
int64_t sampleStartUs = 0;
uint64_t iterationWaitUs = 0;
uint64_t activeTimeUs = 0;
uint8_t cpuLoadPercent = 0;
bool iterationActive = false;
bool waiting = false;
int64_t waitStartUs = 0;

}  // namespace

void cpuLoadBeginIteration() {
    iterationStartUs = esp_timer_get_time();
    iterationWaitUs = 0;
    iterationActive = true;
    waiting = false;
    if (sampleStartUs == 0) {
        sampleStartUs = iterationStartUs;
    }
}

void cpuLoadBeginWait() {
    if (iterationActive && !waiting) {
        waitStartUs = esp_timer_get_time();
        waiting = true;
    }
}

void cpuLoadEndWait() {
    if (iterationActive && waiting) {
        iterationWaitUs +=
            static_cast<uint64_t>(esp_timer_get_time() - waitStartUs);
        waiting = false;
    }
}

void cpuLoadDelay(uint32_t durationMs) {
    cpuLoadBeginWait();
    delay(durationMs);
    cpuLoadEndWait();
}

uint8_t cpuLoadEndIteration() {
    cpuLoadEndWait();
    const int64_t nowUs = esp_timer_get_time();
    const uint64_t elapsedUs =
        static_cast<uint64_t>(nowUs - iterationStartUs);
    activeTimeUs += elapsedUs > iterationWaitUs
        ? elapsedUs - iterationWaitUs
        : 0;
    iterationActive = false;

    const uint64_t sampleDurationUs =
        static_cast<uint64_t>(nowUs - sampleStartUs);
    if (sampleDurationUs >= CPU_LOAD_SAMPLE_INTERVAL_US) {
        uint64_t percentage = activeTimeUs * 100U / sampleDurationUs;
        if (percentage > 100U) {
            percentage = 100U;
        }
        cpuLoadPercent = static_cast<uint8_t>(percentage);
        activeTimeUs = 0;
        sampleStartUs = nowUs;
    }

    return cpuLoadPercent;
}
