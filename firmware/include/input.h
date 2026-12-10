#pragma once
#include <Arduino.h>
#include "pins.h"

// Dial EC11: A/B por interrupcao (tabela de estados), 4 passos = 1 clique.
// Botoes: curto (<700 ms, ao soltar) e longo (>=700 ms, dispara ao segurar).
#define ENC_REVERSE 0

namespace Input {
  enum Ev : uint8_t { EV_NONE, EV_CW, EV_CCW, EV_PUSH, EV_PUSH_LONG, EV_K0, EV_K0_LONG };

  static volatile int16_t clicks = 0;
  static volatile int8_t acc = 0;
  static volatile uint8_t last = 0;
  static const int8_t TBL[16] = {0,-1,1,0,1,0,0,-1,-1,0,0,1,0,1,-1,0};

  static void IRAM_ATTR isr() {
    uint8_t s = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
    last = ((last << 2) | s) & 0x0F;
    acc += TBL[last];
    if (acc >= 4)       { clicks++; acc = 0; }
    else if (acc <= -4) { clicks--; acc = 0; }
  }

  struct Btn { uint8_t pin; bool down; bool longSent; uint32_t t0; uint32_t tChg; bool raw; };
  static Btn push = {PIN_ENC_PUSH, false, false, 0, 0, false};
  static Btn k0   = {PIN_K0,       false, false, 0, 0, false};

  static void begin() {
    pinMode(PIN_ENC_A, INPUT_PULLUP);
    pinMode(PIN_ENC_B, INPUT_PULLUP);
    pinMode(PIN_ENC_PUSH, INPUT_PULLUP);
    pinMode(PIN_K0, INPUT_PULLUP);
    last = ((digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B)) & 0x03;
    attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), isr, CHANGE);
    attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), isr, CHANGE);
  }

  static Ev btnPoll(Btn& b, uint32_t now, Ev shortEv, Ev longEv) {
    bool r = (digitalRead(b.pin) == LOW);
    if (r != b.raw) { b.raw = r; b.tChg = now; }
    if (now - b.tChg < 25) return EV_NONE;          // debounce
    if (r && !b.down) { b.down = true; b.longSent = false; b.t0 = now; }
    else if (r && b.down && !b.longSent && now - b.t0 >= 700) { b.longSent = true; return longEv; }
    else if (!r && b.down) { b.down = false; if (!b.longSent) return shortEv; }
    return EV_NONE;
  }

  static Ev poll(uint32_t now) {
    Ev e = btnPoll(push, now, EV_PUSH, EV_PUSH_LONG);
    if (e != EV_NONE) return e;
    e = btnPoll(k0, now, EV_K0, EV_K0_LONG);
    if (e != EV_NONE) return e;
    int16_t c;
    noInterrupts(); c = clicks; if (c > 0) clicks--; else if (c < 0) clicks++; interrupts();
    if (c > 0) return ENC_REVERSE ? EV_CCW : EV_CW;
    if (c < 0) return ENC_REVERSE ? EV_CW : EV_CCW;
    return EV_NONE;
  }
}
