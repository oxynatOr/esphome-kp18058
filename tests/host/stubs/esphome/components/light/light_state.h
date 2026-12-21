#pragma once
#include "color_mode.h"
namespace esphome { namespace light {
struct LightColorValues {
  ColorMode mode{ColorMode::UNKNOWN};
  float mireds{0};
  ColorMode get_color_mode() const { return mode; }
  float get_color_temperature() const { return mireds; }
};
class LightState {
 public:
  LightColorValues current_values;
  float brightness{1}, r{0}, g{0}, b{0};
  void current_values_as_brightness(float *v) { *v = brightness; }
  void current_values_as_rgb(float *red, float *green, float *blue) { *red = r * brightness; *green = g * brightness; *blue = b * brightness; }
};
}}
