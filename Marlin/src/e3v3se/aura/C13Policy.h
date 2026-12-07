/** Validated C13 hardware policy, separate from the AURA trajectory/executor. GPL-3.0-or-later. */
#pragma once
#if !AXIS_DRIVER_TYPE_X(TMC2208) || !AXIS_DRIVER_TYPE_Y(TMC2208) || !AXIS_DRIVER_TYPE_Z(TMC2208)
  #error "The validated C13 AURA profile requires XYZ TMC2208 UART; no XYZ driver is changed automatically."
#endif
#undef E0_DRIVER_TYPE
#define E0_DRIVER_TYPE TMC2208_STANDALONE
// drivers.h runs before Configuration_adv.h. Its axis predicates expand lazily;
// with the required XYZ UART population, all eager aggregates stay valid except
// standalone membership, which gains E here. Test the complete derived flags.
#ifndef HAS_TRINAMIC_STANDALONE
  #define HAS_TRINAMIC_STANDALONE 1
#endif
#ifndef FTM_DIR_CHANGE_HOLD_E
  #define FTM_DIR_CHANGE_HOLD_E
#endif
#ifndef TMC_DEBUG
  #define TMC_DEBUG
#endif
#undef SHORT_BUILD_VERSION
#define SHORT_BUILD_VERSION "v2.1.x AURA-C13-RC4"
#undef STRING_DISTRIBUTION_DATE
#define STRING_DISTRIBUTION_DATE "2026-12-07"
