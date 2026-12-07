/** Experimental extrusion selection and software statistics. GPL-3.0-or-later. */
#include "../../inc/MarlinConfig.h"
#if ENABLED(EXPERIMENTAL_EXTRUDER_ENGINE)
#include "../../gcode/gcode.h"
#include "../../module/ft_motion.h"
#include "../../module/planner.h"
#include "Diagnostics.h"

// M9002: lightweight AURA status. Tseconds selects the validated triangular window.
// S1 retains the existing explicit selection; S0 and R are developer-only.
// Changes synchronize the planner; queries do not stop motion. No EEPROM storage.
void GcodeSuite::M9002() {
  const int mode = parser.intval('S', ftMotion.experimental_pa_mode());
  const float smooth = parser.floatval('T', ftMotion.experimental_smooth_time());
  if (mode < 0 || mode > 1 || !isfinite(smooth) || smooth < .002f || smooth > .080f) {
    SERIAL_ECHOLNPGM("?M9002 requires S1 T0.002..0.080 (S0 is diagnostic-only)"); return;
  }
  #if DISABLED(EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS)
    if (mode != 1 || parser.seen('R')) {
      SERIAL_ECHOLNPGM("?M9002 S0 and R require AURA_DIAGNOSTICS"); return;
    }
  #endif
  if (parser.seen('S') || parser.seen('T') || parser.seen('R')) planner.synchronize();
  if (parser.seen('S') || parser.seen('T')) ftMotion.set_experimental_pa(mode, smooth);
  SERIAL_ECHOLNPGM("AURA enabled=1 FT=", int(ftMotion.cfg.active), " PA=", int(ftMotion.cfg.active && ftMotion.experimental_pa_active()),
    " K=", p_float_t(planner.get_advance_k(), 6), " Smooth_s=", p_float_t(ftMotion.experimental_smooth_time(), 3),
    " Mode=", int(ftMotion.experimental_pa_mode()));
  #if ENABLED(EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS)
    auto &live = e3v3se::extrusion_diagnostics;
    auto &d = live;
    if (parser.seen('R')) {
      e3v3se::pipeline_diagnostics = e3v3se::PipelineDiagnostics();
      e3v3se::pipeline_diagnostics.anchor(d.compensated);
      e3v3se::pipeline_diagnostics.last_progress_ms = millis();
      const bool suspended = stepper.suspend();
      const bool dir = d.dir, valid = d.dir_valid;
      const float position = d.compensated;
      d = e3v3se::ExtrusionDiagnostics();
      d.dir = dir; d.dir_valid = valid; d.last_position = position;
      if (suspended) stepper.wake_up();
    }
    const bool suspended = stepper.suspend();
    const e3v3se::ExtrusionDiagnostics stats = live;
    const bool pending = bool(ftMotion.stepping.step_bits.e) || stepper.experimental_e_busy();
    if (suspended) stepper.wake_up();
    // Never hold the step timer off during serial output.
    SERIAL_ECHOLNPGM("E pending=", int(pending), " dropped/duplicate/deadlines=UNMEASURED");
    SERIAL_ECHOLNPGM("E nominal=", stats.nominal, " compensated=", stats.compensated, " quantized_steps=", stats.quantized);
    SERIAL_ECHOLNPGM("E scheduled=", uint32_t(stats.scheduled), " rises=", uint32_t(stats.rises), " net=", int32_t(stats.net), " deferred=", uint32_t(stats.deferred), " reversals=", uint32_t(stats.reversals));
    SERIAL_ECHOLNPGM("E max_v=", stats.max_velocity, " max_a=", stats.max_acceleration, " ft_hwm=", stats.ft_high_water, " planner_hwm=", stats.planner_high_water, " invariant=", int(stats.invariant));
    e3v3se::pipeline_report();
    SERIAL_ECHOLNPGM("E DWT cycles min_step=", uint32_t(stats.min_interval), " min_dir_setup=", uint32_t(stats.min_setup), " min_dir_hold=", uint32_t(stats.min_hold));
  #endif
}
#endif

#if ENABLED(EXPERIMENTAL_E_PIPELINE_DIAGNOSTICS)
#include "PipelineDiagnostics.h"
namespace e3v3se {
  PipelineDiagnostics pipeline_diagnostics;
  SchedulerDiagnostics scheduler_diagnostics;

  void PipelineDiagnostics::event(const PipelineEvent kind, const float value) {
    events[head] = { sample, millis(), value, uint16_t(block), kind, wait };
    head = (head + 1) & 7;
    if (count < 8) ++count;
  }

  void PipelineDiagnostics::target_sample(const float n, const float c, const float t, const uint16_t history_limit) {
    ++sample;
    nominal = n; compensated = c; target = t;
    const float nv = (n - previous_nominal) * FTM_FS,
                cv = (c - previous_compensated) * FTM_FS,
                tv = (t - previous_target) * FTM_FS,
                ta = (tv - previous_v) * FTM_FS;
    NOLESS(max_nominal_v, ABS(nv)); NOLESS(max_compensated_v, ABS(cv));
    if (ABS(tv) > max_target_v || ABS(ta) > max_target_a) {
      peak_previous = previous_target; peak_target = t;
      peak_nominal = n; peak_compensated = c;
      peak_sample = sample; peak_block = block;
      event(PipelineEvent::Maximum, tv);
    }
    NOLESS(max_target_v, ABS(tv)); NOLESS(max_target_a, ABS(ta));
    previous_nominal = n; previous_compensated = c; previous_target = t; previous_v = tv;
    if (history < history_limit) ++history;
    NOLESS(planner_hwm, uint16_t(planner.movesplanned()));
    NOLESS(ft_hwm, uint16_t((ftMotion.stepping.stepper_plan_head + 1 - ftMotion.stepping.stepper_plan_tail) & FTM_BUFFER_MASK));
    state = 3;
  }

  // Passive register reads only. No flag clearing, timer suspension or register writes.
  // Individual words are atomic; this is a bounded observation, not a stopped-CPU image.
  static void scheduler_report() {
    const auto &d = scheduler_diagnostics;
    const auto &s = ftMotion.stepping;
    const auto *t = timer_instance[MF_TIMER_STEP]->getHandle()->Instance;
    const auto irq = getTimerUpIrq(const_cast<TIM_TypeDef *>(t));
    const uint32_t v[] = {
      millis(), d.entries, d.exits, d.selections, d.completions, d.last_entry, d.last_selection,
      d.requested, d.counter, uint32_t(uintptr_t(t)), t->CNT, t->PSC, t->ARR, t->CCR1, t->DIER, t->SR, t->CR1,
      NVIC_GetEnableIRQ(irq), NVIC_GetPendingIRQ(irq), NVIC_GetActive(irq), NVIC_GetPriority(irq),
      __get_PRIMASK(), __get_BASEPRI(), uint32_t(s.step_bits.bits), uint32_t(s.dir_bits.bits),
      s.stepper_plan_head, s.stepper_plan_tail, s.ticks_left_in_frame_fp
    };
    // Stable numeric field order is documented in DIAGNOSTICS_DESIGN.md.
    SERIAL_ECHOPGM("AURA scheduler:");
    for (const uint32_t value : v) { SERIAL_CHAR(' '); SERIAL_ECHO(value); }
    SERIAL_EOL();
  }

  void pipeline_report() {
    scheduler_report();
    const auto &p = pipeline_diagnostics; // Written only by the main context; ISR never touches it.
    const auto &s = ftMotion.stepping;
    SERIAL_ECHOLNPGM("AURA pipeline sample=", p.sample, " block=", p.block, " state=", int(p.state), " wait=", int(p.wait));
    SERIAL_ECHOLNPGM("AURA queue planner=", int(planner.movesplanned()), " ft=", (s.stepper_plan_head - s.stepper_plan_tail) & FTM_BUFFER_MASK,
                    " tail=", s.stepper_plan_tail, " bits=", int(bool(s.step_bits)), " E_pending=", int(bool(s.step_bits.e) || stepper.experimental_e_busy()));
    SERIAL_ECHOLNPGM("AURA trajectory duration=", p.duration, " remaining=", p.remaining, " history=", p.history, " no_progress_ms=", p.max_no_progress_ms);
    SERIAL_ECHOLNPGM("AURA maxima nominal_v=", p.max_nominal_v, " compensated_v=", p.max_compensated_v, " target_v=", p.max_target_v, " target_a=", p.max_target_a);
    SERIAL_ECHOLNPGM("AURA peak sample=", p.peak_sample, " block=", p.peak_block, " previous=", p.peak_previous, " target=", p.peak_target,
                    " nominal=", p.peak_nominal, " compensated=", p.peak_compensated);
    for (uint8_t i = 0; i < p.count; ++i) {
      const auto &r = p.events[(p.head + 8 - p.count + i) & 7];
      SERIAL_ECHOLNPGM("AURA event kind=", int(r.event), " sample=", r.sample, " block16=", r.block, " ms=", r.ms, " value=", r.value);
    }
  }

  void pipeline_idle() {
    auto &p = pipeline_diagnostics;
    const millis_t ms = millis();
    if (PENDING(ms, p.next_check_ms)) return;
    p.next_check_ms = ms + 250;
    const uint32_t tail = ftMotion.stepping.stepper_plan_tail, rises = extrusion_diagnostics.rises;
    const bool changed = p.observed_sample != p.sample || p.observed_tail != tail || p.observed_rises != rises;
    const bool active = ftMotion.cfg.active && planner.busy();
    if (changed || !active) {
      p.last_progress_ms = ms;
      p.observed_sample = p.sample; p.observed_tail = tail; p.observed_rises = rises;
    }
    const uint32_t elapsed = ms - p.last_progress_ms;
    if (active) NOLESS(p.max_no_progress_ms, elapsed);
    // Passive, one-shot observation. No queue reset, forced recovery or heater-policy change.
    // Full planner + full FT queue is a useful wait classification even when G-code is blocked.
    if (active && elapsed >= 3000 && !p.reported) {
      p.reported = true;
      if (planner.is_full() && p.wait == PipelineWait::None) p.wait = PipelineWait::Planner;
      SERIAL_ECHOLNPGM("AURA no-progress observation; not an automatic deadlock diagnosis");
      pipeline_report();
      p.scheduler_reports = 1;
    }
    else if (p.reported && p.scheduler_reports == 1 && elapsed >= 3250) {
      scheduler_report();
      p.scheduler_reports = 2;
    }
  }
}
#endif
