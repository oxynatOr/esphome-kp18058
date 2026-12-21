// rgbw_ct_table: table lookup, brightness, gains and traits of the real light class.
#include <cmath>
#include <cstdio>
#include "rgbw_ct_table_light.h"
using namespace esphome;

static int fails = 0;
#define CHECK(cond, ...) do { if (!(cond)) { fails++; printf("  FAIL line %d: %s  ", __LINE__, #cond); printf(__VA_ARGS__); printf("\n"); } } while (0)

struct Out : output::FloatOutput {
  float v{-1};
  void write_state(float s) override { v = s; }
};

struct Rig {
  Out r, g, b, w;
  rgbw_ct_table::RgbwCtTableLight light;
  light::LightState state;
  Rig() {
    light.set_red(&r); light.set_green(&g); light.set_blue(&b); light.set_white(&w);
    light.set_red_gain(0.5f); light.set_green_gain(0.25f); light.set_blue_gain(0.125f);
  }
  void table() {
    light.add_table_point(2000, 0.0f, 0.0f, 0.0f, 1.0f);
    light.add_table_point(4000, 0.4f, 0.8f, 0.2f, 0.6f);
    light.add_table_point(5000, 0.2f, 0.6f, 0.4f, 0.4f);
  }
  void ct(float mireds, float brightness = 1.0f) {
    state.current_values.mode = light::ColorMode::COLOR_TEMPERATURE;
    state.current_values.mireds = mireds;
    state.brightness = brightness;
    light.write_state(&state);
  }
  bool is(float er, float eg, float eb, float ew) const {
    auto eq = [](float a, float e) { return std::fabs(a - e) < 1e-4f; };
    return eq(r.v, er) && eq(g.v, eg) && eq(b.v, eb) && eq(w.v, ew);
  }
};
#define EXPECT(rig, ...) CHECK((rig).is(__VA_ARGS__), "got %.4f %.4f %.4f %.4f", (rig).r.v, (rig).g.v, (rig).b.v, (rig).w.v)

int main() {
  Rig t; t.table();
  printf("== 1. table rows, gains not applied\n");
  t.ct(1e6f / 2000); EXPECT(t, 0.0f, 0.0f, 0.0f, 1.0f);
  t.ct(1e6f / 4000); EXPECT(t, 0.4f, 0.8f, 0.2f, 0.6f);
  t.ct(1e6f / 5000); EXPECT(t, 0.2f, 0.6f, 0.4f, 0.4f);
  printf("== 2. linear in kelvin between rows\n");
  t.ct(1e6f / 3000); EXPECT(t, 0.2f, 0.4f, 0.1f, 0.8f);
  t.ct(1e6f / 4500); EXPECT(t, 0.3f, 0.7f, 0.3f, 0.5f);
  printf("== 3. clamped outside the table, 0 mireds = warmest row\n");
  t.ct(1e6f / 1000); EXPECT(t, 0.0f, 0.0f, 0.0f, 1.0f);
  t.ct(1e6f / 9000); EXPECT(t, 0.2f, 0.6f, 0.4f, 0.4f);
  t.ct(0.0f); EXPECT(t, 0.0f, 0.0f, 0.0f, 1.0f);
  printf("== 4. brightness scales all channels\n");
  t.ct(1e6f / 4000, 0.5f); EXPECT(t, 0.2f, 0.4f, 0.1f, 0.3f);
  t.ct(1e6f / 4000, 0.0f); EXPECT(t, 0.0f, 0.0f, 0.0f, 0.0f);
  printf("== 5. RGB mode: gains applied, white off\n");
  t.state.current_values.mode = light::ColorMode::RGB;
  t.state.brightness = 1.0f; t.state.r = 1.0f; t.state.g = 1.0f; t.state.b = 0.8f;
  t.light.write_state(&t.state); EXPECT(t, 0.5f, 0.25f, 0.1f, 0.0f);
  printf("== 6. unknown mode and empty table: everything off\n");
  t.state.current_values.mode = light::ColorMode::UNKNOWN;
  t.light.write_state(&t.state); EXPECT(t, 0.0f, 0.0f, 0.0f, 0.0f);
  Rig e; e.ct(250.0f); EXPECT(e, 0.0f, 0.0f, 0.0f, 0.0f);
  printf("== 7. traits: the table gives the colour temperature range\n");
  auto tr = t.light.get_traits();
  CHECK(std::fabs(tr.min_mireds - 200.0f) < 0.01f && std::fabs(tr.max_mireds - 500.0f) < 0.01f, "%.2f..%.2f", tr.min_mireds, tr.max_mireds);
  CHECK(tr.modes.size() == 2, "RGB and COLOR_TEMPERATURE");
  printf("\n%s (%d failed checks)\n", fails ? "FAILED" : "ALL OK", fails);
  return fails ? 1 : 0;
}
