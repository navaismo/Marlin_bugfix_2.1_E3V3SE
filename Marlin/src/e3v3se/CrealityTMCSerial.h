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

// Adapted from the resolved FYSETC SoftwareSerialM 1.0.0 implementation.
// STM32F103 single-wire TMC2208 compatibility backend; no Libmaple dependency.
#pragma once
#include <Arduino.h>
#include <HardwareTimer.h>

// Independent C13 transport fix, including when AURA is disabled.
#ifndef CREALITY_TMC_UART_TIM7_FIXED
  #define CREALITY_TMC_UART_TIM7_FIXED 1
#endif

class CrealityTMCSerial : public Stream {
public:
  CrealityTMCSerial(uint16_t rx, uint16_t tx);
  void begin(long baud);
  bool listen();
  bool stopListening();
  void end() { stopListening(); }
  int read() override;
  int available() override;
  int peek() override;
  size_t write(uint8_t byte) override;
  void flush() override;
  static void setInterruptPriority(uint32_t priority, uint32_t subpriority);
  using Print::write;
private:
  uint16_t pin;
  GPIO_TypeDef *port;
  uint32_t mask, shift;
  volatile uint32_t *config_reg;
  uint32_t speed = 0;
  bool valid, input_mode = false;
  volatile bool output_pending = false;
  uint32_t receive_start_tick = 0;
  volatile uint16_t received = 0;
  uint8_t buffer[64];
  volatile uint8_t head = 0, tail = 0;
  static HardwareTimer timer;
  static CrealityTMCSerial *volatile listener;
  static CrealityTMCSerial *volatile active_out;
  static CrealityTMCSerial *volatile active_in;
  static volatile int32_t tx_ticks, rx_ticks, tx_bits, rx_bits;
  static uint32_t tx_buffer, rx_buffer, idle_guard_us;
  #if defined(CREALITY_TMC_UART_TIM7_FIXED) && CREALITY_TMC_UART_TIM7_FIXED
    static volatile uint32_t current_speed;
  #else
    static uint32_t current_speed;
  #endif
  static volatile uint32_t tick_count;
  static void setSpeed(uint32_t baud);
  static void interrupt();
  static bool waitTX();
  bool waitQuiet();
  void setTX();
  void setRX();
  void send();
  void recv();
};
