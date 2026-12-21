#include <cstdio>
#include <cstdlib>
#include <vector>
#include <functional>
#include <cstring>
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
uint64_t esphome::g_now_us = 0;
bool g_log = false;
#include "kp18058.cpp"
using namespace esphome;

struct Sim {
  // line state
  bool clk_latch = false, dat_latch = false;
  bool clk_out = true, dat_out = true;     // pin mode == output
  bool slave_low = false;
  bool prev_clk = false, prev_sda = true;
  enum { IDLE, RX } st = IDLE;
  int bitcount = 0; uint8_t cur = 0;
  std::vector<std::vector<uint8_t>> xfers;  // completed transfers (start..stop)
  std::vector<uint8_t> curx;
  int starts = 0, stops = 0, contention = 0, idle_clk_pulses = 0;
  uint64_t last_rise = 0; uint64_t min_period = ~0ULL;
  // policies
  std::function<bool(int xfer, int byte)> ack = [](int, int) { return true; };
  int stuck_pulses_needed = 0;  // slave holds SDA low until this many idle clock pulses
  bool stuck = false;
  bool shorted = false;  // SDA is shorted to GND, whatever master and chip do
  int ack_contention_events = 0;
  bool pending = false, pending_ack = false;  // the chip answers 1 us after the falling edge of the 8th clock
  uint64_t pending_at = 0;
  void tick() {  // called before every pin access of the master
    if (pending && esphome::g_now_us >= pending_at) { pending = false; slave_low = pending_ack; if (slave_low && dat_out && dat_latch) ack_contention_events++; }
  }

  bool sda() {
    if (shorted) return false;
    bool master = dat_out ? dat_latch : true;  // input+pullup -> high
    if (slave_low) { if (dat_out && dat_latch) contention++; return false; }
    return master;
  }
  bool clk() { return clk_out ? clk_latch : true; }
  void update() {
    if (stuck && st == IDLE) slave_low = true;
    bool c = clk(), d = sda();
    if (c && prev_clk && prev_sda && !d) { st = RX; bitcount = 0; cur = 0; curx.clear(); starts++; }
    else if (c && prev_clk && !prev_sda && d) { if (st == RX) { xfers.push_back(curx); } st = IDLE; stops++; }
    else if (c && !prev_clk) {  // rising
      if (st == RX && bitcount < 8) { cur = (cur << 1) | (d ? 1 : 0); bitcount++; }
      else if (st == IDLE) {
        idle_clk_pulses++;
        if (stuck && idle_clk_pulses >= stuck_pulses_needed) { stuck = false; slave_low = false; }
      }
      if (last_rise) { uint64_t p = esphome::g_now_us - last_rise; if (p < min_period) min_period = p; }
      last_rise = esphome::g_now_us;
    } else if (!c && prev_clk) {  // falling
      if (st == RX && bitcount == 8) {
        bool a = ack((int)xfers.size() + 0, (int)curx.size());
        pending = true; pending_ack = a; pending_at = esphome::g_now_us + 1; bitcount = 9;
      } else if (st == RX && bitcount == 9) {
        slave_low = false; curx.push_back(cur); bitcount = 0; cur = 0;
      }
    }
    prev_clk = c; prev_sda = sda();
    if (!slave_low && stuck) {}
  }
};
Sim sim;

struct SimPin : GPIOPin {
  bool is_clk;
  explicit SimPin(bool c) : is_clk(c) {}
  void setup() override {}
  void pin_mode(gpio::Flags f) override {
    sim.tick();
    bool out = (f & gpio::FLAG_OUTPUT) != 0;
    if (is_clk) sim.clk_out = out; else sim.dat_out = out;
    sim.update();
  }
  bool digital_read() override { sim.tick(); return is_clk ? sim.clk() : sim.sda(); }
  void digital_write(bool v) override { sim.tick(); if (is_clk) sim.clk_latch = v; else sim.dat_latch = v; sim.update(); }
};

static int fails = 0;
#define CHECK(cond, ...) do { if (!(cond)) { fails++; printf("  FAIL line %d: %s  ", __LINE__, #cond); printf(__VA_ARGS__); printf("\n"); } } while (0)

// Reference frame, computed independently from the Espressif lightbulb_driver (kp18058.c)
static uint8_t par(uint8_t in) { uint8_t r = in; r ^= r >> 4; r ^= r >> 2; r ^= r >> 1; return (r % 2 == 0) ? in : (in | 1); }
static std::vector<uint8_t> ref_frame(const uint16_t v[5], int rgb_reg, int cw_reg, bool chop, int freq, bool standby) {
  std::vector<uint8_t> f(14, 0);
  f[0] = 0x80 | (standby ? 0x00 : 0x60) | 0x00;   // BASE | mode | BIT_NEXT_BYTE1
  f[1] = 0x00;                                      // compensation disabled
  f[2] = (chop ? freq << 6 : 0) | (rgb_reg << 1);
  f[3] = (chop ? 0x80 : 0x00) | 0x40 /*RC filter disabled*/ | (cw_reg << 1);
  for (int i = 0; i < 5; i++) { f[4 + i * 2] = (v[i] >> 5) << 1; f[5 + i * 2] = (v[i] & 0x1F) << 1; }
  for (auto &b : f) b = par(b);
  return f;
}

struct Rig {
  SimPin d{false}, c{true};
  kp18058::KP18058Component comp;
  Rig() {
    comp.set_pins(&d, &c);
    comp.set_rgb_current(5); comp.set_cw_current(11);
    comp.set_rgb_dimming(kp18058::RGB_DIMMING_CHOP);
    comp.set_chop_frequency(kp18058::CHOP_FREQ_1KHZ);
  }
};

int main() {
  printf("== 1. frame content vs. Espressif reference, parity, ACK clocking\n");
  {
    Rig r; r.comp.setup();
    CHECK(sim.starts >= 1, "reset start/stop pair");
    sim.xfers.clear();
    uint16_t v[5] = {1023, 0, 31, 32, 500};
    for (int i = 0; i < 5; i++) r.comp.set_channel_value(i, v[i]);
    r.comp.loop();
    CHECK(sim.xfers.size() == 1, "exactly one frame, got %zu", sim.xfers.size());
    auto want = ref_frame(v, 5, 11, true, 2, false);
    auto got = sim.xfers.back();
    CHECK(got == want, "frame differs from reference");
    if (got != want) { for (size_t i = 0; i < got.size(); i++) printf("   [%zu] got %02X want %02X\n", i, got[i], i < want.size() ? want[i] : 0); }
    for (auto b : got) CHECK(__builtin_popcount(b) % 2 == 0, "byte %02X not even parity", b);
    
    r.comp.loop();   // not dirty -> disable loop, no new frame
    CHECK(sim.xfers.size() == 1 && !r.comp.loop_enabled, "idle: no resend, loop disabled");
    r.comp.set_channel_value(0, 1023);   // same value -> must not dirty / enable
    CHECK(!r.comp.loop_enabled, "same value must not re-enable loop");
    CHECK(sim.contention == 0 && sim.ack_contention_events == 0, "SDA driven against the ACK (%d/%d)", sim.contention, sim.ack_contention_events);
    printf("   min SCL period %llu us (%.0f kHz)  contention-on-ACK events: %d, SDA contention: %d\n",
           (unsigned long long)sim.min_period, 1000.0 / sim.min_period, sim.ack_contention_events, sim.contention);
  }
  printf("== 2. all zero -> standby\n");
  {
    sim = Sim(); Rig r; r.comp.setup(); sim.xfers.clear();
    r.comp.set_channel_value(0, 5); r.comp.loop(); r.comp.set_channel_value(0, 0); r.comp.loop();
    CHECK(sim.xfers.size() == 2, "2 frames");
    CHECK(sim.xfers[0][1] == sim.xfers[1][1] && sim.xfers[0][2] == sim.xfers[1][2] && sim.xfers[0][3] == sim.xfers[1][3],
          "standby keeps compensation, chop and currents");
    { uint16_t z[5] = {0, 0, 0, 0, 0}; CHECK(sim.xfers[1] == ref_frame(z, 5, 11, true, 2, true), "standby frame == reference"); }
    uint8_t b0 = sim.xfers.back()[0];
    CHECK(((b0 >> 5) & 3) == 0, "standby mode bits, byte0=%02X", b0);
    printf("   standby frame:"); for (auto b : sim.xfers.back()) printf(" %02X", b); printf("\n");
  }
  printf("== 3. NACK on byte k -> whole frame resent from byte 0\n");
  for (int k : {0, 1, 7, 13}) {
    sim = Sim(); Rig r; r.comp.setup(); sim.xfers.clear(); sim.starts = 0;
    sim.ack = [k](int x, int b) { static int calls = 0; (void)calls; return !(x == 0 && b == k); };
    r.comp.set_channel_value(2, 77); r.comp.loop();
    CHECK(sim.xfers.size() == 2, "k=%d: transfers=%zu", k, sim.xfers.size());
    if (sim.xfers.size() == 2) {
      CHECK(sim.xfers[0].size() == (size_t)k + 1, "k=%d first xfer aborted after the NACKed byte, len=%zu", k, sim.xfers[0].size());
      CHECK(sim.xfers[1].size() == 14, "k=%d second xfer full, len=%zu", k, sim.xfers[1].size());
    }
    CHECK(!r.comp.warning, "k=%d warning cleared after success", k);
  }
  printf("== 4. chip never ACKs: 3 attempts, then back-off 2 s, bus reset before retry\n");
  {
    sim = Sim(); Rig r; r.comp.setup(); sim.xfers.clear();
    sim.ack = [](int, int) { return false; };
    r.comp.set_channel_value(0, 9); r.comp.loop();
    CHECK(sim.xfers.size() == 3, "3 attempts, got %zu", sim.xfers.size());
    CHECK(r.comp.warning, "warning set");
    size_t n = sim.xfers.size();
    for (int i = 0; i < 100; i++) { esphome::g_now_us += 10000; r.comp.loop(); }   // 1 s
    CHECK(sim.xfers.size() == n, "no hammering within 2 s (got %zu)", sim.xfers.size());
    esphome::g_now_us += 1500000; r.comp.loop();
    CHECK(sim.xfers.size() == n + 4, "retry after 2 s (3 frames + 1 empty reset start/stop) (%zu)", sim.xfers.size());
    sim.ack = [](int, int) { return true; };
    esphome::g_now_us += 2100000; r.comp.loop();
    CHECK(!r.comp.warning && sim.xfers.back().size() == 14, "recovers once chip answers");
    r.comp.loop();
    CHECK(!r.comp.loop_enabled, "loop idle after recovery");
  }
  printf("== 5. slave stuck holding SDA low: clock pulses release it, retried on the next loop\n");
  for (int need : {1, 5, 9, 12, 40}) {
    sim = Sim(); sim.stuck = true; sim.stuck_pulses_needed = need; sim.slave_low = true;
    Rig r; r.comp.setup(); sim.xfers.clear();
    r.comp.set_channel_value(0, 3); r.comp.loop();
    bool released = need <= 15;  // setup() and the first loop() each clock out up to 9 pulses
    CHECK((!sim.xfers.empty() && sim.xfers.back().size() == 14) == released, "need %d pulses: transfers=%zu", need, sim.xfers.size());
    CHECK(r.comp.warning == !released, "need %d pulses: warning=%d", need, (int)r.comp.warning);
  }
  printf("== 6. every value 0..1023 round-trips through the frame\n");
  {
    sim = Sim(); Rig r; r.comp.setup(); sim.xfers.clear();
    int bad = 0;
    for (int val = 0; val <= 1023; val++) {
      r.comp.set_channel_value(4, val); r.comp.set_channel_value(0, 1023 - val); r.comp.loop();
      auto &f = sim.xfers.back();
      int a = ((f[12] >> 1) << 5) | (f[13] >> 1);
      int b = ((f[4] >> 1) << 5) | (f[5] >> 1);
      if (a != val || b != 1023 - val) bad++;
    }
    CHECK(bad == 0, "%d mismatches", bad);
  }
  printf("== 7. FloatOutput mapping\n");
  {
    sim = Sim(); Rig r; r.comp.setup();
    kp18058::KP18058Channel ch; ch.set_parent(&r.comp); ch.set_channel(1);
    sim.xfers.clear();
    ch.set_level(1.0f); r.comp.loop(); auto f = sim.xfers.back(); CHECK((((f[6]>>1)<<5)|(f[7]>>1)) == 1023, "1.0 -> 1023");
    ch.set_level(0.5f); r.comp.loop(); f = sim.xfers.back(); printf("   0.5 -> %d\n", (((f[6]>>1)<<5)|(f[7]>>1)));
    ch.set_level(1.7f); r.comp.loop(); f = sim.xfers.back(); CHECK((((f[6]>>1)<<5)|(f[7]>>1)) == 1023, "clamped high");
    ch.set_level(-1.f); r.comp.loop(); f = sim.xfers.back(); CHECK((((f[6]>>1)<<5)|(f[7]>>1)) == 0, "clamped low");
  }
  printf("== 8. refresh_interval resends the unchanged state\n");
  {
    sim = Sim(); Rig r; r.comp.setup();
    CHECK(r.comp.interval_ms == 0, "off by default");
    sim = Sim(); Rig r2; r2.comp.set_refresh_interval(1000); r2.comp.setup(); sim.xfers.clear();
    CHECK(r2.comp.interval_ms == 1000, "interval registered");
    r2.comp.set_channel_value(1, 40); r2.comp.loop(); r2.comp.loop();
    CHECK(sim.xfers.size() == 1 && !r2.comp.loop_enabled, "idle after the first frame");
    r2.comp.interval_fn();
    CHECK(r2.comp.loop_enabled, "interval wakes the loop");
    r2.comp.loop();
    CHECK(sim.xfers.size() == 2 && sim.xfers[0] == sim.xfers[1], "same frame sent again");
  }
  printf("== 9. loop order: after the lights, so the first frame has the restored state\n");
  {
    sim = Sim(); Rig r;
    CHECK(r.comp.get_setup_priority() < setup_priority::HARDWARE - 1.0f, "priority %.0f", r.comp.get_setup_priority());
    r.comp.setup(); sim.xfers.clear();
    r.comp.set_channel_value(0, 700);   // the light writes before the driver's first loop
    r.comp.loop();
    CHECK(sim.xfers.size() == 1 && ((sim.xfers[0][0] >> 5) & 3) == 3, "first frame is not a standby frame");
  }
  printf("== 10. SDA shorted to GND after setup: not taken for an ACK, recovers afterwards\n");
  {
    sim = Sim(); Rig r; r.comp.setup(); sim.xfers.clear();
    sim.shorted = true;
    r.comp.set_channel_value(0, 500); r.comp.loop();
    CHECK(r.comp.warning, "warning set");
    esphome::g_now_us += 2100000; r.comp.loop();
    CHECK(r.comp.warning && sim.xfers.empty(), "still failing while shorted");
    sim.shorted = false; sim.update();
    esphome::g_now_us += 2100000; r.comp.loop();
    CHECK(!r.comp.warning && !sim.xfers.empty() && sim.xfers.back().size() == 14, "recovers once the short is gone");
  }
  printf("== 11. analog dimming: chop frequency bits stay 0, whatever is configured\n");
  for (auto freq : {kp18058::CHOP_FREQ_4KHZ, kp18058::CHOP_FREQ_500HZ}) {
    sim = Sim(); Rig r; r.comp.set_rgb_dimming(kp18058::RGB_DIMMING_ANALOG); r.comp.set_chop_frequency(freq);
    r.comp.setup(); sim.xfers.clear();
    uint16_t v[5] = {100, 0, 0, 0, 0};
    r.comp.set_channel_value(0, 100); r.comp.loop();
    CHECK(sim.xfers.size() == 1 && sim.xfers[0] == ref_frame(v, 5, 11, false, freq, false), "freq %d", (int)freq);
  }
  printf("\n%s (%d failed checks)\n", fails ? "FAILED" : "ALL OK", fails);
  return fails ? 1 : 0;
}
