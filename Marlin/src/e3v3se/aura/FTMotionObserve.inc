// AURA quantized target accounting before ring publication. GPL-3.0-or-later.
        auto &d = e3v3se::extrusion_diagnostics;
        const int64_t previous = (stepping.curr_steps_q48_16.e + 32768) >> 16,
                      next = (next_steps_q48_16.e + 32768) >> 16;
        d.inc(d.scheduled, uint32_t(ABS(next - previous)));
        d.quantized = float(next);
        // Observe the trajectory AFTER the reversal hold, before quantization.
        const float velocity = (traj_coords.e - d.last_position) * FTM_FS,
                    acceleration = (velocity - d.last_velocity) * FTM_FS;
        NOLESS(d.max_velocity, ABS(velocity));
        NOLESS(d.max_acceleration, ABS(acceleration));
        d.last_position = traj_coords.e; d.last_velocity = velocity;
        NOLESS(d.ft_high_water, uint16_t((stepping.stepper_plan_head + 1 - stepping.stepper_plan_tail) & FTM_BUFFER_MASK));
        NOLESS(d.planner_high_water, uint16_t(planner.movesplanned()));
