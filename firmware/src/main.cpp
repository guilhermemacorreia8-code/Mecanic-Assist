#include <Arduino.h>
#include <Preferences.h>
#include "pins.h"
#include "data.h"
#include "alerts.h"
#include "input.h"
#include "ui.h"

static Data data;
static Preferences prefs;
static Screen backTo = S_ARREF;

static void onEvent(Input::Ev e, uint32_t now) {
  bool alertActive = (Alerts::lvl != L_OK) && !Alerts::muted(now);
  switch (e) {
    case Input::EV_CW:
    case Input::EV_CCW: {
      if (UI::cur == S_CODIGOS) break;                       // etapa seguinte: rolar lista
      int dir = (e == Input::EV_CW) ? 1 : -1;
      int i = (UI::cur < N_ROT) ? (int)UI::cur : 0;
      if (UI::cur < N_ROT) i = (i + dir + N_ROT) % N_ROT;
      UI::go((Screen)i);
      break;
    }
    case Input::EV_PUSH:
      if (alertActive) { Alerts::silence(now); break; }       // 1o clique silencia
      if (UI::cur == S_VIAGEM) { Sim::resetTrip(now); data.coolantMaxTrip = data.coolant; }
      else if (UI::cur == S_MANUT) data.maintSel = (data.maintSel + 1) % 4;
      else if (UI::cur == S_CODIGOS) data.dtcCount = 0;
      else if (UI::cur == S_RESUMO) UI::go(S_ARREF);
      break;
    case Input::EV_PUSH_LONG:
      if (UI::cur == S_MANUT) data.maintDone[data.maintSel] = true;
      break;
    case Input::EV_K0:                                         // 1 clique: horizontal <-> vertical
      UI::setPortrait(!UI::portrait);
      prefs.putBool("port", UI::portrait);
      break;
    case Input::EV_K0_LONG:                                    // segurar: oficina (codigos) e volta
      if (UI::cur == S_CODIGOS) UI::go(backTo);
      else { backTo = (UI::cur == S_RESUMO) ? S_ARREF : UI::cur; UI::go(S_CODIGOS); }
      break;
    default: break;
  }
}

void setup() {
  Serial.begin(115200);
  prefs.begin("s30", false);
  Alerts::begin();
  Input::begin();
  UI::begin(prefs.getBool("port", false));
  Serial.println("S30 Dash - etapa 1 (telas + navegacao, dados simulados)");
}

void loop() {
  uint32_t now = millis();
  Sim::update(data, now);
  Alerts::update(data.coolant, true, now);
  Input::Ev e;
  while ((e = Input::poll(now)) != Input::EV_NONE) onEvent(e, now);
  UI::render(data, Alerts::lvl, Alerts::muted(now), now);
  Alerts::outputs(now);
}
