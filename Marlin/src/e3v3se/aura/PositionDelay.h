/**
 * Experimental E alignment with the existing FT shaper group delay.
 * GPL-3.0-or-later. Copyright (c) 2026 Marlin contributors.
 * Equivalent to FT Motion's NONE shaper, without changing ft_config_t / EEPROM.
 */
#pragma once
#include <stddef.h>
#include <stdint.h>
namespace e3v3se {
template<size_t N> struct PositionDelay {
  static_assert(N > 0, "E alignment requires FT shaping history");
  float position[N]{};
  void fill(const float v) { for (auto &p : position) p = v; }
  void offset(const float v) { for (auto &p : position) p += v; }
  float sample(const float v, const uint32_t index, const uint32_t delay) {
    position[index] = v;
    const uint32_t read = index >= delay ? index - delay : index + N - delay;
    return position[read];
  }
};
}
