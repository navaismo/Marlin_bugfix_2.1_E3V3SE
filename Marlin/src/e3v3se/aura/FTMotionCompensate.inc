// AURA trajectory lead; class-local trajectory inputs. GPL-3.0-or-later.
      if (experimental_mode) {
        // Klipper applies lead only to positive E with XY motion. Use exact
        // trapezoid velocity, not the backward difference of the last sample.
        traj_coords.e = traj_e;
        const float k = planner.get_advance_k();
        if (k > 0 && ratio.e > 0 && (ratio.x != 0 || ratio.y != 0)) {
          const float left_t = _MAX(0.0f, tau - .5f * FTM_TS),
                      right_t = _MIN(currentGenerator->getTotalDuration(), tau + .5f * FTM_TS);
          const float velocity = getTrajectoryType() == TrajectoryType::TRAPEZOIDAL
            ? trapezoidalGenerator.experimentalVelocityAtTime(tau)
            : (currentGenerator->getDistanceAtTime(right_t) - currentGenerator->getDistanceAtTime(left_t)) / (right_t - left_t);
          traj_coords.e += ratio.e * velocity * k;
        }
      }
