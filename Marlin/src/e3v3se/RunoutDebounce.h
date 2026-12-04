/**
 * Marlin 3D Printer Firmware
 * Copyright (c) 2026 MarlinFirmware [https://github.com/MarlinFirmware/Marlin]
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 */
#pragma once

// Experimental C13/C14 switch filter for issue #99. Override in
// Configuration_adv.h if needed; 0 restores the original loop-count debounce.
// No EEPROM setting or G-code parameter is added.
#ifndef E3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS
  #define E3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS 500
#endif
#if E3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS < 0 || E3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS > 60000
  #error "E3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS must be from 0 to 60000."
#endif

#if E3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS > 0
  #define HAS_E3V3SE_RUNOUT_DEBOUNCE 1

  namespace E3V3SE {
    class FilamentRunoutDebounce {
      struct State {
        millis_t since[NUM_RUNOUT_SENSORS];
        uint8_t pending;
      };

      static State& state() {
        static State data{};
        return data;
      }

    public:
      static void reset() { state().pending = 0; }

      // Called only by the foreground switch monitor, never by the STEP ISR.
      static bool is_out(const uint8_t sensor, const bool out) {
        State &data = state();
        const uint8_t mask = _BV(sensor);
        if (!out) {
          data.pending &= ~mask;
          return false;
        }
        const millis_t now = millis();
        if (!(data.pending & mask)) {
          data.since[sensor] = now;
          data.pending |= mask;
          return false;
        }
        return ELAPSED(now, data.since[sensor] + E3V3SE_FILAMENT_RUNOUT_DEBOUNCE_MS);
      }
    };
  }
#endif
