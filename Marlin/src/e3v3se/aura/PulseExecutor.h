/**
 * Experimental standalone E pulse executor. GPL-3.0-or-later.
 * Copyright (c) 2026 Marlin contributors.
 *
 * Electrical model inspired by Klipper src/stepper.c (Kevin O'Connor,
 * GPL-3.0): distinct STEP edges, minimum low time and guarded direction.
 * This implementation uses Marlin's ISR, not Klipper's timer/host protocol.
 */
#pragma once
#include <stdint.h>

namespace e3v3se {

// IO supplies a monotonic wrapping cycle clock and raw, non-blocking pin writes.
// All calls belong to the step ISR; no concurrent producer or event buffer.
template<class IO, uint32_t High, uint32_t Low, uint32_t Setup, uint32_t Hold>
class PulseExecutor {
  uint32_t edge_time = 0, dir_time = 0;
  bool high = false, edge_valid = false, setup_valid = false;
  bool direction = false, direction_valid = false;

  static uint32_t left(const uint32_t now, const uint32_t then, const uint32_t duration) {
    const uint32_t elapsed = now - then;
    return elapsed < duration ? duration - elapsed : 0;
  }

public:
  // Call at every ISR entry, including idle. Expire guards long before clock wrap.
  void service() {
    uint32_t now = IO::clock();
    if (high && !left(now, edge_time, High)) {
      IO::step(false);
      now = edge_time = IO::clock(); // Timestamp AFTER GPIO, never shorten the low guard.
      high = false;
      edge_valid = true;
    }
    if (!high && edge_valid && !left(now, edge_time, Low > Hold ? Low : Hold))
      edge_valid = false;
    if (setup_valid && !left(now, dir_time, Setup)) setup_valid = false;
  }

  // Before consuming a logical E event. A nonzero result means retry later;
  // the caller must retain that event and all coordinated XYZ bits unchanged.
  uint32_t prepare(const bool forward) {
    service(); // A preceding XYZ GPIO operation may have consumed the remaining high time.
    const uint32_t now = IO::clock();
    if (high) {
      // The clock may cross the deadline AFTER service sampled it. Until the
      // falling GPIO write actually happened, zero must never mean ready.
      const uint32_t wait = left(now, edge_time, High);
      return wait ? wait : 1;
    }
    uint32_t wait = edge_valid ? left(now, edge_time, Low) : 0;
    if (!direction_valid || forward != direction) {
      const uint32_t hold = edge_valid ? left(now, edge_time, Hold) : 0;
      if (hold > wait) wait = hold;
      if (wait) return wait;
      IO::dir(forward);
      dir_time = IO::clock();
      direction = forward;
      direction_valid = setup_valid = true;
    }
    const uint32_t setup = setup_valid ? left(IO::clock(), dir_time, Setup) : 0;
    return setup > wait ? setup : wait;
  }

  // Only after prepare()==0. One rising edge per logical E event.
  void rise() {
    IO::step(true);
    edge_time = IO::clock();
    high = edge_valid = true;
  }

  // Zero means no pending edge. Low and DIR guards need no dedicated interrupt.
  uint32_t next_edge() const {
    if (!high) return 0;
    const uint32_t wait = left(IO::clock(), edge_time, High);
    return wait ? wait : 1;
  }
};

} // namespace e3v3se
