# Native TMC research harness

I regenerate these tests against the actual firmware snapshots and compiled ARM
configuration in the persistent Phase 2 artifact bundle. I do not use these
traces as physical measurements or instruction-accurate MCU timing.

```sh
python3 test/tmc_compat/run_uart.py /path/to/artifacts
python3 test/tmc_compat/run_steps.py /path/to/artifacts
python3 test/tmc_compat/render_traces.py /path/to/artifacts
```

The UART test compiles the real compatibility source and a reference copy whose
three empty busy-waits yield to the simulated clock. Transaction functions come
from the real TMCStepper sources. Arduino, GPIO, Libmaple and HardwareTimer APIs
are shims. RX replies are synthesized at nominal 19200 baud; software UART ticks
use the source-derived Creality period. I preserve the exact reference sources
and their license notices in the artifact bundle.

The STEP test extracts actual resolved macros and pulse-path code. It models GPIO
stores at 500 ns to make logical transitions visible; it does not predict measured
pulse widths, complete planner behavior, IRQ interference or maximum sustained
throughput. I cross-check the actual ARM ELFs separately with the validation
script under `buildroot/share/e3v3se/tmc_research/`.

These harness files follow the repository's GPL-3.0-or-later license. Extracted
reference SoftwareSerialM code retains its LGPL/GPL notices and license texts;
the artifact reference directory is copied without editing those originals.
