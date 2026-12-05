#pragma once
#include <cstdint>
namespace esphome {
namespace gpio {
enum Flags : uint8_t { FLAG_NONE = 0, FLAG_INPUT = 1, FLAG_OUTPUT = 2, FLAG_PULLUP = 8 };
inline Flags operator|(Flags a, Flags b) { return Flags(uint8_t(a) | uint8_t(b)); }
}
class GPIOPin {
 public:
  virtual ~GPIOPin() {}
  virtual void setup() = 0;
  virtual void pin_mode(gpio::Flags flags) = 0;
  virtual bool digital_read() = 0;
  virtual void digital_write(bool value) = 0;
};
}
