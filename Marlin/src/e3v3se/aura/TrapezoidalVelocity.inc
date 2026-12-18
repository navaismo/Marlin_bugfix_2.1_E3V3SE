// AURA derivative of the existing upstream trapezoid; no new trajectory engine. GPL-3.0-or-later.
    float experimentalVelocityAtTime(const float t) const {
      if (t < T1) return initial_speed + acceleration * t;
      if (t <= T1_plus_T2) return nominal_speed;
      return nominal_speed - acceleration * (t - T1_plus_T2);
    }
