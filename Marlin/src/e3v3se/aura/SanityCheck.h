/** AURA target and pulse-producer constraints. GPL-3.0-or-later. */
#pragma once
#if ENABLED(AURA)
  #if !MB(CREALITY_V3_GD303) || !defined(HAL_STM32) || DISABLED(FT_MOTION)
    #error "AURA requires C13 STM32 and FT_MOTION."
  #endif
  #if EXTRUDERS != 1 || E_STEPPERS != 1 || !AXIS_DRIVER_TYPE_E0(TMC2208_STANDALONE)
    #error "AURA requires a single TMC2208_STANDALONE extruder."
  #endif
  #if ANY(LIN_ADVANCE, MIXING_EXTRUDER, DIRECT_STEPPING, I2S_STEPPER_STREAM, E_DUAL_STEPPER_DRIVERS)
    #error "AURA supports FT pressure compensation, not auxiliary E pulse producers."
  #endif
  #if ENABLED(NONLINEAR_EXTRUSION)
    #error "AURA currently requires nonlinear extrusion disabled."
  #endif
  #if ENABLED(FTM_SHAPER_E)
    #error "AURA supplies its own E NONE-shaper alignment; leave FTM_SHAPER_E disabled."
  #endif
  #if MULTISTEPPING_LIMIT != 1 || !STEP_STATE_E
    #error "AURA requires single stepping and active-high E STEP."
  #endif
  #if EXPERIMENTAL_E_HIGH_NS < 2000 || EXPERIMENTAL_E_LOW_NS < 2000
    #error "AURA requires at least 2us high and low."
  #endif
  #if EXPERIMENTAL_E_HIGH_NS > 1000000 || EXPERIMENTAL_E_LOW_NS > 1000000 || EXPERIMENTAL_E_DIR_SETUP_NS > 1000000 || EXPERIMENTAL_E_DIR_HOLD_NS > 1000000
    #error "AURA timing must be <= 1ms."
  #endif
#endif

#if ENABLED(AURA_DIAGNOSTICS) && DISABLED(AURA)
  #error "AURA_DIAGNOSTICS requires AURA."
#endif

#if ENABLED(EXPERIMENTAL_EXTRUDER_ENGINE) && DISABLED(AURA)
  #error "Select AURA in Configuration_adv.h; EXPERIMENTAL_EXTRUDER_ENGINE is an internal alias."
#endif
#if ENABLED(AURA) && ENABLED(MONITOR_DRIVER_STATUS)
  #error "C13 AURA has not validated periodic driver monitoring; leave MONITOR_DRIVER_STATUS disabled."
#endif
