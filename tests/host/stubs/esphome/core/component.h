#pragma once
#include <cstdint>
#include <cmath>
#include <functional>
namespace esphome {
namespace setup_priority { constexpr float IO = 900.0f; constexpr float HARDWARE = 800.0f; constexpr float DATA = 600.0f; }
template<typename T> T clamp(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }
class Component {
 public:
  virtual ~Component() {}
  virtual void setup() {}
  virtual void loop() {}
  virtual void dump_config() {}
  virtual float get_setup_priority() const { return 0; }
  void enable_loop() { loop_enabled = true; }
  void disable_loop() { loop_enabled = false; }
  void status_set_warning() { warning = true; }
  void status_clear_warning() { warning = false; }
  void set_interval(const char *, uint32_t ms, std::function<void()> f) { interval_ms = ms; interval_fn = f; }
  uint32_t interval_ms{0};
  std::function<void()> interval_fn;
  bool loop_enabled{true};
  bool warning{false};
};
}
