#pragma once
#include <cstdint>
namespace esphome { namespace light {
// Same bit values as ESPHome's color_mode.h
enum class ColorCapability : uint8_t { ON_OFF = 1, BRIGHTNESS = 2, WHITE = 4, COLOR_TEMPERATURE = 8, COLD_WARM_WHITE = 16, RGB = 32 };
enum class ColorMode : uint8_t { UNKNOWN = 0, COLOR_TEMPERATURE = 1 | 2 | 8, RGB = 1 | 2 | 32 };
inline bool operator&(ColorMode a, ColorCapability b) { return (uint8_t(a) & uint8_t(b)) != 0; }
}}
