/*
 * SoftwareSerial.cpp (formerly NewSoftSerial.cpp)
 *
 * Multi-instance software serial library for Arduino/Wiring
 * -- Interrupt-driven receive and other improvements by ladyada
 *    (http://ladyada.net)
 * -- Tuning, circular buffer, derivation from class Print/Stream,
 *    multi-instance support, porting to 8MHz processors,
 *    various optimizations, PROGMEM delay tables, inverse logic and
 *    direct port writing by Mikal Hart (http://www.arduiniana.org)
 * -- Pin change interrupt macros by Paul Stoffregen (http://www.pjrc.com)
 * -- 20MHz processor support by Garrett Mace (http://www.macetech.com)
 * -- ATmega1280/2560 support by Brett Hagman (http://www.roguerobotics.com/)
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * The latest version of this library can always be found at
 * http://arduiniana.org.
 */

// Adapted from FYSETC SoftwareSerialM 1.0.0. State-machine credit and
// LGPL-2.1-or-later terms above are retained. The timer arithmetic follows its
// GPL-3.0-or-later HAL_softserial_STM32F1.cpp (FYSETC, copyright 2019).
#if defined(CREALITY_TMC_UART_COMPAT) && CREALITY_TMC_UART_COMPAT
#include "CrealityTMCSerial.h"
#if !defined(STM32F103xE) || !defined(HAL_STM32)
  #error "CrealityTMCSerial is limited to the C13 modern STM32 HAL."
#endif

HardwareTimer CrealityTMCSerial::timer(TIM7);
CrealityTMCSerial *volatile CrealityTMCSerial::listener = nullptr;
CrealityTMCSerial *volatile CrealityTMCSerial::active_out = nullptr;
CrealityTMCSerial *volatile CrealityTMCSerial::active_in = nullptr;
volatile int32_t CrealityTMCSerial::tx_ticks = 0;
volatile int32_t CrealityTMCSerial::rx_ticks = 0;
volatile int32_t CrealityTMCSerial::tx_bits = 0;
volatile int32_t CrealityTMCSerial::rx_bits = -1;
uint32_t CrealityTMCSerial::tx_buffer = 0;
uint32_t CrealityTMCSerial::rx_buffer = 0;
#if defined(CREALITY_TMC_UART_TIM7_FIXED) && CREALITY_TMC_UART_TIM7_FIXED
volatile uint32_t CrealityTMCSerial::current_speed = 0;
#else
uint32_t CrealityTMCSerial::current_speed = 0;
#endif
uint32_t CrealityTMCSerial::idle_guard_us = 511;
volatile uint32_t CrealityTMCSerial::tick_count = 0;

CrealityTMCSerial::CrealityTMCSerial(uint16_t rx, uint16_t tx)
  : pin(tx), port(digitalPinToPort(tx)),
    mask(1UL << STM_PIN(digitalPinToPinName(tx))),
    shift((STM_PIN(digitalPinToPinName(tx)) & 7) * 4),
    config_reg(STM_PIN(digitalPinToPinName(tx)) < 8 ? &port->CRL : &port->CRH),
    valid(rx == tx) {}

void CrealityTMCSerial::setInterruptPriority(uint32_t priority, uint32_t subpriority) {
  timer.setInterruptPriority(priority, subpriority);
}

void CrealityTMCSerial::setSpeed(uint32_t baud) {
  if (baud == current_speed) return;
  timer.pause();
  timer.detachInterrupt();
  timer.setCount(0);
  if (baud) {
    // SoftwareSerialM/Libmaple: truncate to whole us, convert to clock cycles,
    // choose a prescaler, then store overflow directly in ARR (not ARR - 1).
    const uint32_t clock = timer.getTimerClkFreq();
    const uint32_t period_cycles = (1000000UL / (baud * 3)) * (clock / 1000000UL);
    const uint32_t prescaler = period_cycles / 65535UL + 1;
    const uint32_t reload = (period_cycles + prescaler / 2) / prescaler;
    timer.setPrescaleFactor(prescaler);
    timer.setOverflow(reload + 1, TICK_FORMAT);
    idle_guard_us = ((reload + 1) * prescaler * 30UL * 1000000ULL + clock - 1) / clock;
    // A modern UPDATE IRQ differs from Libmaple's CC4 IRQ: UG must not be
    // delivered as a spurious first software-serial tick.
    timer.refresh();
    __HAL_TIM_CLEAR_FLAG(timer.getHandle(), TIM_FLAG_UPDATE);
    NVIC_ClearPendingIRQ(TIM7_IRQn);
    timer.attachInterrupt(interrupt);
    timer.resume();
  }
  #if defined(CREALITY_TMC_UART_TIM7_FIXED) && CREALITY_TMC_UART_TIM7_FIXED
  else {
    // Reviewed TIM7 lifecycle correction: discard stale updates on shutdown.
    __HAL_TIM_CLEAR_FLAG(timer.getHandle(), TIM_FLAG_UPDATE);
    NVIC_ClearPendingIRQ(TIM7_IRQn);
  }
  #endif
  current_speed = baud;
}

void CrealityTMCSerial::setTX() {
  const uint32_t saved = __get_PRIMASK();
  __disable_irq();
  port->BSRR = mask; // Idle HIGH before push-pull; F1 MODE=11 => 50 MHz.
  *config_reg = (*config_reg & ~(0xFUL << shift)) | (0x3UL << shift);
  input_mode = false;
  __set_PRIMASK(saved);
}

void CrealityTMCSerial::setRX() {
  const uint32_t saved = __get_PRIMASK();
  __disable_irq();
  *config_reg = (*config_reg & ~(0xFUL << shift)) | (0x8UL << shift);
  port->BSRR = mask; // F1 input/pull-up: CNF=10, MODE=00, ODR=1.
  input_mode = true;
  __set_PRIMASK(saved);
}

void CrealityTMCSerial::begin(long baud) {
  if (!valid || baud != 19200) { valid = false; return; }
  speed = baud;
  // Like the reference, enable the GPIO clock using an input mode first.
  pinMode(pin, INPUT_PULLUP);
  setTX();
}

bool CrealityTMCSerial::waitTX() {
  if (!active_out) return true;
  const uint32_t started = micros();
  while (active_out) {
    if (__get_PRIMASK() || uint32_t(micros() - started) >= 20000UL) {
      // No unbounded wait if timer service is lost. Release, never force IRQs on.
      const uint32_t saved = __get_PRIMASK();
      __disable_irq();
      if (active_out) active_out->setRX();
      active_out = nullptr;
      active_in = nullptr;
      listener = nullptr;
      __set_PRIMASK(saved);
      setSpeed(0);
      return false;
    }
  }
  return true;
}

bool CrealityTMCSerial::waitQuiet() {
  // A stop-bit sample is earlier than the end of the driver's stop bit.
  // Keep receiving, and require a full UART character of HIGH before driving.
  // This also covers listener changes that started in the middle of a byte.
  const uint32_t started = micros();
  uint32_t quiet_since = started;
  while (true) {
    const uint32_t now = micros();
    if (__get_PRIMASK() || uint32_t(now - started) >= 20000UL) return false;
    // A fresh request can be followed by an idle gap BEFORE the reply.
    // Keep the receiver alive until its eight-byte response has arrived or
    // at least the reference's 5 ms reply window has elapsed (300 ticks).
    const bool pending = active_in == this && received < 8
                      && uint32_t(tick_count - receive_start_tick) < 300;
    if (!(port->IDR & mask) || (active_in == this && rx_bits >= 0) || pending)
      quiet_since = now;
    else if (uint32_t(now - quiet_since) >= idle_guard_us)
      return true;
  }
}

bool CrealityTMCSerial::listen() {
  if (!valid || !waitTX()) return false;
  if (listener) listener->stopListening();
  rx_ticks = 1;
  rx_bits = -1;
  setSpeed(speed);
  listener = this;
  // Normal reference path stays idle HIGH/output until request completion.
  // A failed/late reply may have deliberately left this wire released.
  active_in = input_mode ? this : nullptr;
  return true;
}

bool CrealityTMCSerial::stopListening() {
  if (listener != this) return false;
  const bool finished = waitTX();
  if (finished && input_mode && waitQuiet()) setTX();
  // On timeout or a continuously busy line leave GPIO as input/pull-up.
  listener = nullptr;
  active_in = nullptr;
  setSpeed(0);
  return true;
}

size_t CrealityTMCSerial::write(uint8_t byte) {
  if (!valid || !speed || __get_PRIMASK()) return 0;
  output_pending = true;
  if (!waitTX()) { output_pending = false; return 0; }
  if (input_mode) {
    if (!waitQuiet()) { output_pending = false; return 0; }
    setTX();
    if (active_in == this) active_in = nullptr;
  }
  tx_buffer = uint32_t(byte) << 1 | 0x200;
  tx_bits = 0;
  tx_ticks = 3;
  setSpeed(speed);
  output_pending = false;
  active_out = this;
  return 1;
}

void CrealityTMCSerial::send() {
  if (--tx_ticks > 0) return;
  if (tx_bits++ < 10) {
    port->BSRR = mask << ((tx_buffer & 1) ? 0 : 16);
    tx_buffer >>= 1;
    tx_ticks = 3;
  }
  else {
    tx_ticks = 1;
    if (output_pending)
      active_out = nullptr;
    else if (tx_bits > 10 + 3 * 5) {
      if (listener == this) {
        setRX();
        receive_start_tick = tick_count;
        received = 0;
        rx_bits = -1;
        rx_ticks = 2;
        active_in = this;
      }
      active_out = nullptr;
      #if defined(CREALITY_TMC_UART_TIM7_FIXED) && CREALITY_TMC_UART_TIM7_FIXED
        // The final stop bit and guard are complete. Keep RX listeners alive.
        if (!listener) setSpeed(0);
      #endif
    }
  }
}

void CrealityTMCSerial::recv() {
  if (--rx_ticks > 0) return;
  const bool inbit = port->IDR & mask;
  if (rx_bits == -1) {
    if (inbit) rx_ticks = 1;
    else {
      rx_bits = 0;
      rx_ticks = 4;
      rx_buffer = 0;
    }
  }
  else if (rx_bits < 8) {
    rx_buffer >>= 1;
    if (inbit) rx_buffer |= 0x80;
    rx_bits++;
    rx_ticks = 3;
  }
  else {
    if (inbit) {
      const uint8_t next = (tail + 1) % 64;
      if (received < 65535) ++received;
      if (next != head) { buffer[tail] = rx_buffer; tail = next; }
    }
    rx_ticks = 1;
    rx_bits = -1;
  }
}

void CrealityTMCSerial::interrupt() {
  ++tick_count;
  if (active_in) active_in->recv();
  if (active_out) active_out->send();
}

int CrealityTMCSerial::read() {
  if (head == tail) return -1;
  const uint8_t byte = buffer[head];
  head = (head + 1) % 64;
  return byte;
}
int CrealityTMCSerial::peek() { return head == tail ? -1 : buffer[head]; }
int CrealityTMCSerial::available() { return (tail + 64 - head) % 64; }
void CrealityTMCSerial::flush() {
  const uint32_t saved = __get_PRIMASK();
  __disable_irq();
  head = tail = 0;
  __set_PRIMASK(saved);
}
#endif
