/** Compact software observations, not electrical or motor feedback. GPL-3.0-or-later. */
#pragma once
#include <stdint.h>
#include <limits.h>
namespace e3v3se {
struct ExtrusionDiagnostics {
  volatile uint32_t rises = 0, scheduled = 0, deferred = 0, reversals = 0;
  volatile int32_t net = 0;
  volatile uint32_t min_interval = UINT32_MAX, min_setup = UINT32_MAX, min_hold = UINT32_MAX;
  volatile uint32_t last_rise = 0, last_fall = 0, last_dir = 0;
  volatile uint8_t invariant = 0;
  volatile bool dir = false, dir_valid = false, setup_valid = false, rise_valid = false, fall_valid = false;
  uint16_t ft_high_water = 0, planner_high_water = 0;
  float nominal = 0, compensated = 0, quantized = 0, last_position = 0, last_velocity = 0;
  float max_velocity = 0, max_acceleration = 0;
  static void inc(volatile uint32_t &v, const uint32_t n = 1) {
    if (n > UINT32_MAX - v) v = UINT32_MAX; else v += n;
  }
  void on_dir(const bool forward, const uint32_t now) {
    if (dir_valid && forward != dir) {
      inc(reversals);
      if (fall_valid && now - last_fall < min_hold) min_hold = now - last_fall;
    }
    dir = forward; dir_valid = setup_valid = true; last_dir = now;
  }
  void on_step(const bool high, const uint32_t now) {
    if (!high) { last_fall = now; fall_valid = true; return; }
    inc(rises);
    if ((dir && net == INT32_MAX) || (!dir && net == INT32_MIN)) invariant = 1;
    else net += dir ? 1 : -1;
    if (rise_valid && now - last_rise < min_interval) min_interval = now - last_rise;
    if (setup_valid && now - last_dir < min_setup) min_setup = now - last_dir;
    last_rise = now; rise_valid = true;
  }
  void expire_clock(const uint32_t now) {
    // Expire old diagnostic timestamps before the wrapping DWT clock laps.
    if (rise_valid && now - last_rise > 72000000UL) rise_valid = false;
    if (fall_valid && now - last_fall > 72000000UL) fall_valid = false;
    if (setup_valid && now - last_dir > 72000000UL) setup_valid = false;
  }
};
extern ExtrusionDiagnostics extrusion_diagnostics;
} // namespace e3v3se
