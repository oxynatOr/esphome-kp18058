#pragma once
#include <vector>
#include "color_mode.h"
namespace esphome { namespace light {
class LightState;
struct LightTraits {
  void set_supported_color_modes(std::vector<ColorMode> m) { modes = m; }
  void set_min_mireds(float v) { min_mireds = v; }
  void set_max_mireds(float v) { max_mireds = v; }
  std::vector<ColorMode> modes;
  float min_mireds{0}, max_mireds{0};
};
class LightOutput {
 public:
  virtual ~LightOutput() {}
  virtual LightTraits get_traits() = 0;
  virtual void write_state(LightState *state) = 0;
};
}}
