/** AURA feature dependencies; no hardware pin/timer assumptions. GPL-3.0-or-later. */
#pragma once
#if ENABLED(AURA)
  #ifndef FT_MOTION
    #define FT_MOTION
  #endif
  // Private compatibility aliases keep the physically validated implementation
  // and recorded native oracles unchanged. They are not public feature selectors.
  #define EXPERIMENTAL_EXTRUDER_ENGINE
  #if ENABLED(AURA_DIAGNOSTICS)
    #define EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS
  #endif
  #define EXPERIMENTAL_E_HIGH_NS 2000
  #define EXPERIMENTAL_E_LOW_NS 2000
  #define EXPERIMENTAL_E_DIR_SETUP_NS MINIMUM_STEPPER_POST_DIR_DELAY
  #define EXPERIMENTAL_E_DIR_HOLD_NS MINIMUM_STEPPER_PRE_DIR_DELAY
  #if MB(CREALITY_V3_GD303)
    #include "C13Policy.h"
  #else
    #error "AURA has a validated board/executor adapter only for C13. C14 and other boards require a port."
  #endif
#endif
