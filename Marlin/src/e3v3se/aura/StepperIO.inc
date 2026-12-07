// AURA-specific executor/IO binding. Included only by stepper.cpp. GPL-3.0-or-later.
  #include "../e3v3se/aura/PulseExecutor.h"
  #include "../e3v3se/aura/Diagnostics.h"

  struct ExperimentalExtruderIO {
    static uint32_t clock() { return DWT->CYCCNT; } // Enabled by Marlin's Cortex-M delay initialization.
    static void step(const bool active) { E0_STEP_WRITE(active); TERN_(EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS, e3v3se::extrusion_diagnostics.on_step(active, clock())); }
    static void dir(const bool forward) { if (forward) { FWD_E_DIR(0); } else { REV_E_DIR(0); } TERN_(EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS, e3v3se::extrusion_diagnostics.on_dir(forward, clock())); }
  };
  constexpr uint32_t e_cycles(const uint32_t ns) { return (uint64_t(ns) * (F_CPU) + 999999999UL) / 1000000000UL; }
  static e3v3se::PulseExecutor<ExperimentalExtruderIO,
    e_cycles(EXPERIMENTAL_E_HIGH_NS), e_cycles(EXPERIMENTAL_E_LOW_NS),
    e_cycles(EXPERIMENTAL_E_DIR_SETUP_NS), e_cycles(EXPERIMENTAL_E_DIR_HOLD_NS)> e_executor;

  bool Stepper::experimental_e_busy() { return bool(e_executor.next_edge()); }

  static hal_timer_t e_wait_ticks(const uint32_t cycles) {
    return (cycles + (F_CPU) / (STEPPER_TIMER_RATE) - 1) / ((F_CPU) / (STEPPER_TIMER_RATE));
  }

  static uint32_t e_prepare(const bool forward) {
    const uint32_t cycles = e_executor.prepare(forward);
    TERN_(EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS, if (cycles) e3v3se::ExtrusionDiagnostics::inc(e3v3se::extrusion_diagnostics.deferred));
    return cycles;
  }

  // DIR and STEP low belong exclusively to the executor. Other paths retain
  // logical direction and position accounting but cannot truncate a pulse.
  #undef E_APPLY_DIR
  #define E_APPLY_DIR(FWD,Q) NOOP
  #undef E_APPLY_STEP
  #define E_APPLY_STEP(STATE,Q) do{ if (STATE) e_executor.rise(); }while(0)
