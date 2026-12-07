/** Bounded, optional R89 pipeline observations. GPL-3.0-or-later. */
#pragma once
#include <stdint.h>
namespace e3v3se {
  // ISR writes only these aligned words. Main snapshots without stopping motion.
  struct SchedulerDiagnostics {
    volatile uint32_t entries=0, exits=0, selections=0, completions=0;
    volatile uint32_t last_entry=0, last_selection=0, requested=0, counter=0;
  };
  extern SchedulerDiagnostics scheduler_diagnostics;
  enum class PipelineEvent : uint8_t { Sync, K, G92, Rebase, Cancel, Maximum, Report };
  enum class PipelineWait : uint8_t { None, Planner, Drain, FTFull };
  struct PipelineRecord {
    uint32_t sample, ms;
    float value;
    uint16_t block;
    PipelineEvent event;
    PipelineWait wait;
  };
  static_assert(sizeof(PipelineRecord) == 16, "R89 record must stay bounded");
  struct PipelineDiagnostics {
    PipelineRecord events[8]{};
    uint32_t sample = 0, block = 0, last_progress_ms = 0, max_no_progress_ms = 0;
    uint32_t observed_sample = 0, observed_tail = 0, observed_rises = 0, next_check_ms = 0;
    float duration = 0, remaining = 0, nominal = 0, compensated = 0, target = 0;
    float previous_nominal = 0, previous_compensated = 0, previous_target = 0;
    float max_nominal_v = 0, max_compensated_v = 0, max_target_v = 0, max_target_a = 0, previous_v = 0;
    float peak_previous = 0, peak_target = 0, peak_nominal = 0, peak_compensated = 0;
    uint32_t peak_sample = 0, peak_block = 0;
    uint16_t history = 0, planner_hwm = 0, ft_hwm = 0;
    uint8_t head = 0, count = 0, state = 0;
    PipelineWait wait = PipelineWait::None;
    bool reported = false;
    uint8_t scheduler_reports = 0;
    void event(PipelineEvent kind, float value = 0);
    void offset(const float delta) {
      previous_nominal += delta; previous_compensated += delta; previous_target += delta;
      event(PipelineEvent::Rebase, delta);
    }
    void anchor(const float e) {
      previous_nominal = previous_compensated = previous_target = e;
      previous_v = 0; history = 0;
    }
    void target_sample(const float nominal_e, const float compensated_e, const float target_e, const uint16_t history_limit);
  };
  extern PipelineDiagnostics pipeline_diagnostics;
  void pipeline_idle();
  void pipeline_report();
}
