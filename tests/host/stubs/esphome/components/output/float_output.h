#pragma once
namespace esphome { namespace output {
class FloatOutput {
 public:
  virtual ~FloatOutput() {}
  void set_level(float v) { write_state(v); }
 protected:
  virtual void write_state(float state) = 0;
};
}}
