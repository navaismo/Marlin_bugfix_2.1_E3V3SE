# C13 TMC2208 UART compatibility

`c13_tmc_debug` enables `CREALITY_TMC_UART_COMPAT` in the
`STM32F103RET6_creality` PlatformIO environment. The transport ports the resolved
Creality SoftwareSerialM 1.0.0 behavior to STM32duino 2.6.0 using TIM7.
It preserves the requested 19200 baud, FT Motion, EDGE_STEPPING, stepping
parameters, watchdog and the `0x08007000` firmware address.
The current standalone E candidate and its validation are documented in
[tmc-e0-standalone.md](tmc-e0-standalone.md).

## Building

```sh
python3 -m unittest discover -s test -p test_tmc_uart_compat_patch.py
pio run -e STM32F103RET6_creality
```

The environment's post script automatically applies the tracked three-file patch
to the project-local TMCStepper 0.8.10 dependency before compilation. It accepts
only the exact original or patched source hashes, is idempotent, and rejects
unknown versions or locally edited dependency files. Global PlatformIO packages
are never patched. Deleting the project dependency cache and rebuilding reapplies
the same patch. The patch and its hash manifest live in
`buildroot/share/e3v3se/patches/`.

## Behavior

- Keep the line HIGH as an output before sending. Switch to input/pull-up only
  after the final stop bit and the reference turnaround delay.
- Configure the STM32F1 GPIO output speed and pull-up explicitly, using atomic
  BSRR writes and preserving the caller's interrupt mask.
- Reproduce the reference timer quantization: 1225 timer cycles at 72 MHz,
  approximately 17.014 microseconds per oversampling tick and three ticks per bit.
- Port the reference transmit state machine, byte spacing, receive initialization
  and sampling phase. Keep modern HardwareTimer and TIM7.
- Select the resolved TMCStepper 0.7.3 transaction flow within 0.8.10 for this
  feature, including its 5 ms receive windows and no extra 3 ms pre-request delay.
  Frame encoding and CRC validation remain intact.
- Require a quiet line before reclaiming output; leave a busy line released after
  a bounded timeout. This avoids driving against a responding driver.

The compatibility backend is restricted by sanity checks to the C13 STM32F103RE
single-wire TMC2208 configuration. Other environments do not enable it.
The dependency patch retains its ordinary SoftwareSerial path when the feature
is absent or zero. License notices and texts are in
`Marlin/src/e3v3se/licenses/`.

## Validation

Before integration, I ran 30 native reference/compatibility executions, all of
which passed. I covered repeated reads, axis changes, initialization writes,
valid and malformed replies, missing replies, timer stalls and masked interrupts.
I compared simulated wire timings separately from physical operation.

In my physical test, I obtained valid CRCs and VERSION `0x20` for X/Y/Z;
my `M122 Q` reads took approximately 8.3–9.2 ms and all three connection tests
passed. E retained its inherited All LOW result in that UART baseline. I subsequently
confirmed XYZ register writes through `M906`. The new standalone E candidate
still needs the separate physical validation described above.

Read-only checks:

```gcode
M155 S0
M122 Q
M122 X V
M122 Y V
M122 Z V
```

The diagnostic `M122 Q` remains available with `TMC_DEBUG`; it performs one X IOIN
read and reports CRC status and elapsed time without motion or register writes.
