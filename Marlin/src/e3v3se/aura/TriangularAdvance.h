/**
 * Sampled centered triangular pressure-advance filter. GPL-3.0-or-later.
 * Copyright (c) 2026 Marlin contributors.
 * Kernel derived from Klipper kin_extruder.c, Kevin O'Connor, GPLv3.
 * Integrates the piecewise-linear interpolant of compensated 1ms samples.
 * A full 2*h history supplies h future samples relative to the output time.
 * XYZ receives the identical h-sample latency, without changing its shapers.
 * This is not Klipper's exact integration of continuous quadratic segments.
 */
#pragma once
#include <stdint.h>
namespace e3v3se {
template<unsigned MaxHalf = 40> class TriangularAdvance {
  static constexpr unsigned N = 2 * MaxHalf + 1;
  float e[N]{}, xyz[3][MaxHalf + 1]{};
  uint8_t ei = 0, xi = 0;
public:
  uint8_t half = 20;
  void fill(const float *p) {
    for (auto &v : e) v = p[3];
    for (unsigned a = 0; a < 3; ++a) for (auto &v : xyz[a]) v = p[a];
    ei = xi = 0;
  }
  void offset_e(const float offset) { for (auto &v : e) v += offset; }
  void sample(float *p) {
    const unsigned h = half;
    e[ei] = p[3];
    const unsigned center = (ei + N - h) % N;
    const float base = e[center];
    float area = 0;
    // Exact nodal weights for the integral of triangle * linear interpolant:
    // center=(h-1/3)/h²; interior=(h-|j|)/h²; endpoints=1/(6h²).
    // Subtract the central position to avoid cancellation of large absolute E.
    for (unsigned j = 1; j <= h; ++j) {
      const float weight = j == h ? 1.0f / 6.0f : float(h - j);
      area += weight * ((e[(center + N - j) % N] - base) + (e[(center + j) % N] - base));
    }
    p[3] = base + area / float(h * h);
    for (unsigned a = 0; a < 3; ++a) {
      xyz[a][xi] = p[a];
      p[a] = xyz[a][(xi + MaxHalf + 1 - h) % (MaxHalf + 1)];
    }
    if (++ei == N) ei = 0;
    if (++xi == MaxHalf + 1) xi = 0;
  }
};
} // namespace e3v3se
