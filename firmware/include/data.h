#pragma once
#include <Arduino.h>
#include <math.h>

struct Data {
  float coolant = 20, coolantMaxTrip = 20, atf = NAN;
  float kmplInst = 0, kmplAvg = 11.4, lph = 0;
  float stft = 0, ltft = 0, ethanol = 27;
  float load = 0, throttle = 0, timing = 0, map = 0;
  uint32_t tripSec = 0; float tripKm = 0, tripL = 0;
  bool obdOk = true;
  uint8_t dtcCount = 2;
  // manutencao
  bool maintDone[4] = {false, false, false, false};
  uint8_t maintSel = 0;
};

// Valores ILUSTRATIVOS (etapa 1). Na etapa OBD isto sai e entra a leitura real.
namespace Sim {
  static uint32_t tripT0 = 0;
  static void resetTrip(uint32_t now) { tripT0 = now; }
  static void update(Data& d, uint32_t now) {
    float t = now / 1000.0f;
    float p = fmodf(t, 150.0f);
    float c;
    if (p < 30)       c = 75 + 17 * p / 30;
    else if (p < 70)  c = 92 + 1.5f * sinf(p);
    else if (p < 85)  c = 92 + 16 * (p - 70) / 15;      // sobe ate 108  -> ATENCAO
    else if (p < 100) c = 108 + 5 * (p - 85) / 15;      // sobe ate 113  -> ALERTA
    else if (p < 105) c = 113;
    else if (p < 130) c = 113 - 20 * (p - 105) / 25;
    else              c = 93;
    d.coolant = c;
    d.atf = c - 8;
    if (c > d.coolantMaxTrip) d.coolantMaxTrip = c;
    d.kmplInst = 9.8f + 3 * sinf(t / 5);
    d.lph = 3.2f + 0.8f * sinf(t / 5);
    d.stft = 3.1f * sinf(t / 7);
    d.ltft = -1.6f;
    d.ethanol = 27;
    d.load = 32 + 20 * sinf(t / 4);
    d.throttle = 14 + 10 * sinf(t / 3);
    d.timing = 18 + 6 * sinf(t / 6);
    d.map = 38 + 10 * sinf(t / 5);
    float tt = (now - tripT0) / 1000.0f;
    d.tripSec = (uint32_t)tt;
    d.tripKm = tt * 0.0125f;
    d.tripL = d.tripKm / d.kmplAvg;
  }
}
