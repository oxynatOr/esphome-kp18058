#pragma once
#include <cstdint>
namespace esphome {
extern uint64_t g_now_us;
inline uint32_t millis() { return (uint32_t)(g_now_us / 1000); }
inline void delayMicroseconds(uint32_t us) { g_now_us += us; }
}
