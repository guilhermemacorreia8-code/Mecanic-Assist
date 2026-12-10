#pragma once
#include <Arduino.h>
#include "pins.h"

enum Level : uint8_t { L_OK = 0, L_WARN = 1, L_ALERT = 2 };

// Limites INICIAIS (ajustar depois com o manual / uso real)
#define COOL_WARN_ON   105.0f
#define COOL_WARN_OFF  103.0f
#define COOL_ALRT_ON   110.0f
#define COOL_ALRT_OFF  108.0f

namespace Alerts {
  static Level lvl = L_OK;
  static uint32_t muteUntil = 0, since = 0, lastWarnBeep = 0, warnBeepUntil = 0;

  static void begin() {
    pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
    pinMode(PIN_LED_R, OUTPUT);  digitalWrite(PIN_LED_R, LOW);
  }
  static bool muted(uint32_t now) { return (int32_t)(muteUntil - now) > 0; }

  static void update(float coolant, bool valid, uint32_t now) {
    Level n = lvl;
    if (!valid) n = L_OK;
    else if (lvl == L_ALERT) n = (coolant < COOL_ALRT_OFF) ? (coolant < COOL_WARN_OFF ? L_OK : L_WARN) : L_ALERT;
    else if (coolant >= COOL_ALRT_ON) n = L_ALERT;
    else if (lvl == L_WARN) n = (coolant < COOL_WARN_OFF) ? L_OK : L_WARN;
    else if (coolant >= COOL_WARN_ON) n = L_WARN;
    if (n != lvl) {
      if (n > lvl) { muteUntil = 0; since = now; }
      if (n == L_WARN && lvl == L_OK) { warnBeepUntil = now + 300; lastWarnBeep = now; }
      lvl = n;
    }
  }
  // clique do dial: silencia (aviso 5 min, alerta 2 min)
  static void silence(uint32_t now) {
    muteUntil = now + (lvl == L_ALERT ? 120000UL : 300000UL);
  }
  static void outputs(uint32_t now) {
    bool buz = false;
    if (lvl == L_ALERT && !muted(now)) {
      uint32_t ph = (now - since) % 2400;
      buz = (ph < 150) || (ph >= 300 && ph < 450) || (ph >= 600 && ph < 750);
    } else if (lvl == L_WARN && !muted(now)) {
      if (now - lastWarnBeep > 120000UL) { lastWarnBeep = now; warnBeepUntil = now + 300; }
      buz = (int32_t)(warnBeepUntil - now) > 0;
    }
    digitalWrite(PIN_BUZZER, buz);
    // LED vermelho: aviso = pisca lento, alerta = pisca rapido, alerta silenciado = aceso fixo
    bool r = false;
    if (lvl == L_WARN)  r = ((now / 500) % 2 == 0);
    if (lvl == L_ALERT) r = muted(now) ? true : ((now / 125) % 2 == 0);
    digitalWrite(PIN_LED_R, r);
  }
}
