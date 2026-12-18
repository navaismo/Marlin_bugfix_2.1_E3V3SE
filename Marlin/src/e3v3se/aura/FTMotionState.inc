// AURA state and API definitions in the FTMotion translation unit. GPL-3.0-or-later.
  #include "../e3v3se/aura/PositionDelay.h"
  #include "../e3v3se/aura/TriangularAdvance.h"
  #include "../e3v3se/aura/Diagnostics.h"
  static e3v3se::PositionDelay<ftm_zmax> experimental_e_delay;
  static_assert(FTM_FS == 1000, "V2 triangle requires 1kHz FT sampling");
  static e3v3se::TriangularAdvance<> experimental_pa;
  static uint8_t experimental_mode = 1; // B; volatile experiment state, never EEPROM.
  #if ENABLED(EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS)
    e3v3se::ExtrusionDiagnostics e3v3se::extrusion_diagnostics;
  #endif
  bool FTMotion::experimental_pa_active() { return experimental_mode && planner.get_advance_k() > 0; }
  uint8_t FTMotion::experimental_pa_mode() { return experimental_mode; }
  float FTMotion::experimental_smooth_time() { return experimental_pa.half * (2 * FTM_TS); }
  void FTMotion::reset_experimental_pa(const xyze_float_t &p) {
    experimental_pa.fill(p.pos);
    TERN_(EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS, e3v3se::pipeline_diagnostics.anchor(p.e));
    TERN_(EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS, e3v3se::extrusion_diagnostics.last_position = p.e);
    TERN_(EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS, e3v3se::extrusion_diagnostics.last_velocity = 0);
  }
  bool FTMotion::set_experimental_pa(const uint8_t mode, const float seconds) {
    if (mode > 1 || !isfinite(seconds) || seconds < .002f || seconds > .080f) return false;
    prep_for_shaper_change();
    experimental_mode = mode;
    experimental_pa.half = uint8_t(seconds * (.5f * FTM_FS) + .5f);
    return true;
  }
  void FTMotion::fill_experimental_e_delay(const float position) { experimental_e_delay.fill(position); }
