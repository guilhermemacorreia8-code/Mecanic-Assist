#pragma once
#include <TFT_eSPI.h>
#include "theme.h"
#include "data.h"
#include "alerts.h"

enum Screen : uint8_t { S_ARREF = 0, S_CONSUMO, S_MISTURA, S_MOTOR, S_VIAGEM, S_MANUT, S_RESUMO, S_CODIGOS };
#define N_ROT 6   // telas do giro do dial (as 6 primeiras)

namespace UI {

static TFT_eSPI tft;
static Screen cur = S_RESUMO;
static bool portrait = false;
static int W = 320, H = 240;
static String cache[48];
static int lastKey = -1;
static uint32_t lastDyn = 0;

// ---------------------------------------------------------------- utilidades
// Fontes internas do TFT_eSPI nao tem acentos: dobra UTF-8 para ASCII.
// (Etapa seguinte: fontes proprias com acentos, estilo Oxanium/Barlow.)
static String A(const char* s) {
  static const char m[] = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";
  String o; const uint8_t* p = (const uint8_t*)s;
  while (*p) {
    if (*p < 0x80) { o += (char)*p++; }
    else if (*p == 0xC3 && p[1] >= 0x80 && p[1] <= 0xBF) { o += m[p[1] - 0x80]; p += 2; }
    else if (*p == 0xC2 && p[1] == 0xB7) { o += '-'; p += 2; }
    else if (*p == 0xC2 && p[1]) { p += 2; }
    else if (*p == 0xE2 && p[1] && p[2]) { o += '-'; p += 3; }
    else { p++; }
  }
  return o;
}

static void txt(const char* s, int x, int y, uint8_t font, uint16_t fg,
                uint8_t datum = TL_DATUM, int pad = 0, uint16_t bg = C_BG) {
  tft.setTextDatum(datum); tft.setTextColor(fg, bg); tft.setTextPadding(pad);
  tft.drawString(A(s), x, y, font);
  tft.setTextPadding(0);
}
static bool chg(uint8_t id, const String& v) { if (cache[id] == v) return false; cache[id] = v; return true; }

static void card(int x, int y, int w, int h, uint16_t border = C_LINE, uint16_t fill = C_CARD) {
  tft.fillRoundRect(x, y, w, h, 8, fill);
  tft.drawRoundRect(x, y, w, h, 8, border);
}
static void triangle(int cx, int cy, int s, uint16_t col, uint16_t ink) {
  tft.fillTriangle(cx, cy - s, cx - s, cy + s * 2 / 3, cx + s, cy + s * 2 / 3, col);
  tft.fillRect(cx - 1, cy - s / 3, 3, s * 2 / 3 - 1, ink);
  tft.fillRect(cx - 1, cy + s / 3 + 1, 3, 3, ink);
}

// numero com virgula (fontes 6/7/8 so tem ponto) e sinal desenhados a mao
static int numRun(int x, int y, float v, int dec, uint8_t font, uint16_t col, bool draw, bool sign) {
  int fh = tft.fontHeight(font); int t = max(3, fh / 12);
  char b[16]; dtostrf(fabsf(v), 0, dec, b);
  String s(b); int d = s.indexOf('.');
  String ip = d < 0 ? s : s.substring(0, d);
  String fp = d < 0 ? String("") : s.substring(d + 1);
  bool zero = (atof(b) == 0.0);
  bool neg = (v < 0) && !zero;
  int cx = x;
  if (neg || sign) {
    int L = fh * 35 / 100; int my = y + fh * 55 / 100;
    if (draw) {
      tft.fillRect(cx, my - t / 2, L, t, col);
      if (!neg) tft.fillRect(cx + L / 2 - t / 2, my - L / 2, t, L, col);
    }
    cx += L + t * 2;
  }
  int w1 = tft.textWidth(ip, font);
  if (draw) { tft.setTextDatum(TL_DATUM); tft.setTextColor(col, C_BG); tft.setTextPadding(0); tft.drawString(ip, cx, y, font); }
  cx += w1;
  if (dec > 0) {
    if (draw) tft.fillRect(cx + 2, y + fh - t * 2 - 2, t, t * 2, col);
    cx += t + 6;
    int w2 = tft.textWidth(fp, font);
    if (draw) tft.drawString(fp, cx, y, font);
    cx += w2;
  }
  return cx - x;
}
static int unitFont(uint8_t font) { return tft.fontHeight(font) > 40 ? 4 : 2; }
static int unitW(const char* u, uint8_t uf) {
  if (!u || !*u) return 0;
  if (!strcmp(u, "°C")) return (uf == 4 ? 14 : 10) + tft.textWidth("C", uf);
  return tft.textWidth(A(u), uf);
}
static void drawUnit(int x, int yb, const char* u, uint8_t uf, uint16_t col) {
  int y = yb - tft.fontHeight(uf);
  if (!strcmp(u, "°C")) {
    int r = (uf == 4 ? 4 : 3);
    tft.drawCircle(x + r + 1, y + r + 3, r, col);
    if (uf == 4) tft.drawCircle(x + r + 1, y + r + 3, r - 1, col);
    tft.setTextDatum(TL_DATUM); tft.setTextColor(col, C_BG); tft.setTextPadding(0);
    tft.drawString("C", x + (uf == 4 ? 14 : 10), y, uf);
  } else {
    txt(u, x, y, uf, col);
  }
}
// valor numerico grande/medio com unidade. align: 0 esq (x = borda esq), 1 centro, 2 dir (x = borda dir)
static void bigVal(uint8_t id, int x, int y, int boxW, float v, int dec, uint8_t font,
                   uint16_t col, int align, const char* unit = "", bool sign = false, bool valid = true) {
  String sig = String(valid ? 1 : 0) + "|" + String(v, dec) + "|" + String(col);
  if (!chg(id, sig)) return;
  int fh = tft.fontHeight(font); uint8_t uf = unitFont(font);
  int bx = align == 1 ? x - boxW / 2 : (align == 2 ? x - boxW : x);
  tft.fillRect(bx, y, boxW, fh, C_BG);
  int nw = valid ? numRun(0, 0, v, dec, font, col, false, sign) : tft.textWidth("--", font);
  int uw = unitW(unit, uf); int gap = uw ? 6 : 0;
  int total = nw + gap + uw;
  int x0 = align == 1 ? x - total / 2 : (align == 2 ? x - total : x);
  if (valid) numRun(x0, y, v, dec, font, col, true, sign);
  else { tft.setTextDatum(TL_DATUM); tft.setTextColor(C_MUTED, C_BG); tft.drawString("--", x0, y, font); }
  if (uw) drawUnit(x0 + nw + gap, y + fh, unit, uf, C_MUTED);
}
static void valTxt(uint8_t id, int x, int y, int pad, const String& s, uint8_t font, uint16_t col, uint8_t datum = TL_DATUM) {
  if (!chg(id, s + "|" + String(col))) return;
  txt(s.c_str(), x, y, font, col, datum, pad);
}

// barras
static void zoneBar(int x, int y, int w, float v) {
  auto px = [&](float t) { return x + (int)((t - 60.0f) / 60.0f * w); };
  tft.fillRect(x - 3, y - 6, w + 6, 22, C_BG);
  tft.fillRect(px(60),  y, px(80)  - px(60),  10, C_BLUEZ);
  tft.fillRect(px(80),  y, px(105) - px(80),  10, C_GREENZ);
  tft.fillRect(px(105), y, px(110) - px(105), 10, C_AMBER);
  tft.fillRect(px(110), y, px(120) - px(110) + 1, 10, C_REDZ);
  int m = px(constrain(v, 60.0f, 120.0f));
  tft.fillRect(m - 1, y - 4, 3, 18, C_TEXT);
}
static void zoneTicks(int x, int y, int w) {
  auto px = [&](float t) { return x + (int)((t - 60.0f) / 60.0f * w); };
  txt("60", px(60) + 6, y + 16, 2, C_MUTED, TC_DATUM);
  txt("80", px(80), y + 16, 2, C_MUTED, TC_DATUM);
  txt("105", px(105), y + 16, 2, C_MUTED, TC_DATUM);
  txt("120", px(120) - 8, y + 16, 2, C_MUTED, TC_DATUM);
}
static void fillBar(int x, int y, int w, int h, float frac, uint16_t col) {
  frac = constrain(frac, 0.0f, 1.0f);
  int f = (int)(frac * w);
  tft.fillRect(x, y, w, h, C_LINE);
  if (f > 0) tft.fillRect(x, y, f, h, col);
}
static void centerBar(int x, int y, int w, float v, float range, uint16_t col) {
  tft.fillRect(x, y - 2, w, 12, C_BG);
  tft.fillRect(x, y, w, 8, C_LINE);
  int c = x + w / 2;
  int len = (int)(fabsf(constrain(v, -range, range)) / range * (w / 2));
  if (v >= 0) tft.fillRect(c, y, len, 8, col); else tft.fillRect(c - len, y, len, 8, col);
  tft.fillRect(c - 1, y - 2, 2, 12, C_TEXT);
}

static uint16_t coolColor(float c) { return c >= 110 ? C_RED : (c >= 105 ? C_AMBER : C_TEXT); }
static uint16_t corrColor(float v) { float a = fabsf(v); return a >= 20 ? C_RED : (a >= 10 ? C_AMBER : C_TEXT); }
static const char* coolStatus(float c, uint16_t& col) {
  if (c < 80)  { col = C_CYAN;  return "AQUECENDO"; }
  if (c < 105) { col = C_GREEN; return "NORMAL"; }
  if (c < 110) { col = C_AMBER; return "ATENÇÃO"; }
  col = C_RED; return "ALERTA";
}

// cabecalho + pontos
static int bannerMode = 0;   // 0 nenhum, 1 aviso (amarelo), 2 alerta dispensado (vermelho)
static void dots(int idx) {
  int y = H - (portrait ? 9 : 8);
  int x0 = W / 2 - (N_ROT - 1) * 8;
  for (int i = 0; i < N_ROT; i++) tft.fillCircle(x0 + i * 16, y, 3, i == idx ? C_TEXT : C_DOT);
}
static void header(const char* title, const char* right = nullptr) {
  if (bannerMode == 0) {
    tft.fillRect(0, 0, W, 28, C_BG);
    tft.drawFastHLine(0, 28, W, C_LINE);
    txt(title, 12, 6, 2, C_CYAN);
    if (right) txt(right, W - 12, 6, 2, C_TEXT, TR_DATUM);
  } else {
    uint16_t col = bannerMode == 1 ? C_AMBER : C_RED;
    tft.fillRect(0, 0, W, 28, col);
    triangle(18, 13, 8, col, C_INK);
    txt(bannerMode == 1 ? (portrait ? "ATENÇÃO: MOTOR QUENTE" : "ATENÇÃO: MOTOR ACIMA DO HABITUAL")
                        : (portrait ? "ALERTA: SUPERAQUECENDO" : "ALERTA: MOTOR SUPERAQUECENDO"),
        W / 2 + 10, 6, 2, C_INK, TC_DATUM, 0, col);
  }
}
static void obdDot(const Data& d) {
  if (bannerMode != 0) return;
  uint16_t col = d.obdOk ? C_GREEN : C_RED;
  if (!chg(40, String(col))) return;
  tft.fillRect(W - 60, 6, 52, 16, C_BG);
  tft.fillCircle(W - 52, 14, 4, col);
  txt("OBD", W - 12, 6, 2, C_MUTED, TR_DATUM);
}

// ---------------------------------------------------------------- ARREFECIMENTO
struct ArrefGeo { int lblY, bigY, barY, rxLbl1, rxVal1, rxDiv, rxLbl2, rxVal2, cardY, hintY; };
static ArrefGeo arefGeo() {
  bool w = (bannerMode == 1);
  ArrefGeo g;
  if (!portrait) {
    g.lblY = w ? 48 : 34;  g.bigY = w ? 58 : 48;  g.barY = w ? 160 : 156;
    g.rxLbl1 = w ? 48 : 34; g.rxVal1 = w ? 64 : 50; g.rxDiv = w ? 96 : 104;
    g.rxLbl2 = w ? 100 : 108; g.rxVal2 = w ? 116 : 126; g.cardY = 0; g.hintY = 206;
  } else {
    g.lblY = w ? 50 : 34;  g.bigY = w ? 64 : 48;  g.barY = w ? 152 : 140;
    g.rxLbl1 = g.rxVal1 = g.rxDiv = g.rxLbl2 = g.rxVal2 = 0;
    g.cardY = w ? 196 : 236; g.hintY = 262;
  }
  return g;
}
static void drawArrefBanner() {
  if (bannerMode != 1) return;
  tft.fillRect(0, 0, W, 44, C_AMBER);
  triangle(W / 2 - 52, 14, 9, C_AMBER, C_INK);
  txt("ATENÇÃO", W / 2 + 6, 1, 4, C_INK, TC_DATUM, 0, C_AMBER);
  txt("MOTOR ACIMA DO HABITUAL", W / 2, 27, 2, C_INK, TC_DATUM, 0, C_AMBER);
}
static void staticArref() {
  ArrefGeo g = arefGeo();
  if (bannerMode == 1) drawArrefBanner(); else header(portrait ? "ARREFECIMENTO" : "ARREFECIMENTO E CÂMBIO");
  dots(0);
  int bx = 12, bw = W - 24;
  if (!portrait) {
    txt("LÍQUIDO DO MOTOR", 12, g.lblY, 2, C_MUTED);
    int rx = W - 110;
    txt("ÓLEO DO CÂMBIO", rx, g.rxLbl1, 2, C_MUTED);
    tft.drawFastHLine(rx, g.rxDiv, 98, C_LINE);
    txt("MÁX. DA VIAGEM", rx, g.rxLbl2, 2, C_MUTED);
  } else {
    txt("LÍQUIDO DO MOTOR", W / 2, g.lblY, 2, C_MUTED, TC_DATUM);
    int cw = (W - 18) / 2;
    card(6, g.cardY, cw, 52); card(12 + cw, g.cardY, cw, 52);
    txt("ÓLEO CÂMBIO", 6 + 8, g.cardY + 5, 2, C_MUTED);
    txt("MÁX. VIAGEM", 12 + cw + 8, g.cardY + 5, 2, C_MUTED);
  }
  zoneTicks(bx, g.barY, bw);
  if (bannerMode == 1) txt("CLIQUE NO DIAL: SILENCIAR", W / 2, g.hintY, 2, C_CYAN, TC_DATUM);
}
static void dynArref(const Data& d) {
  ArrefGeo g = arefGeo();
  uint16_t cc = coolColor(d.coolant);
  bigVal(0, portrait ? W / 2 : 12, g.bigY, portrait ? W - 20 : 196, d.coolant, 0, 8, cc, portrait ? 1 : 0, "°C");
  if (chg(1, String((int)(d.coolant * 2)))) zoneBar(12, g.barY, W - 24, d.coolant);
  bool atfOk = !isnan(d.atf);
  if (!portrait) {
    int rx = W - 110;
    bigVal(2, rx, g.rxVal1, 100, d.atf, 0, bannerMode == 1 ? 4 : 6, C_TEXT, 0, "°C", false, atfOk);
    bigVal(3, rx, g.rxVal2, 100, d.coolantMaxTrip, 0, 4, C_TEXT, 0, "°C");
  } else {
    int cw = (W - 18) / 2;
    bigVal(2, 6 + 8, g.cardY + 24, cw - 14, d.atf, 0, 4, C_TEXT, 0, "°C", false, atfOk);
    bigVal(3, 12 + cw + 8, g.cardY + 24, cw - 14, d.coolantMaxTrip, 0, 4, C_TEXT, 0, "°C");
  }
  if (bannerMode != 1) {
    uint16_t sc; const char* st = coolStatus(d.coolant, sc);
    if (!portrait) {
      if (chg(4, String(st))) {
        tft.fillRect(0, 196, W, 28, C_BG);
        tft.fillCircle(18, 210, 4, sc);
        String l = String(st) + "  -  HABITUAL 90-96 C";
        txt(l.c_str(), 30, 202, 2, sc);
      }
    } else {
      if (chg(4, String(st))) {
        tft.fillRect(0, 176, W, 52, C_BG);
        txt(st, W / 2, 178, 4, sc, TC_DATUM);
        txt("HABITUAL 90-96 C", W / 2, 206, 2, C_MUTED, TC_DATUM);
      }
    }
  }
}

// ---------------------------------------------------------------- CONSUMO
static void staticConsumo() {
  header("CONSUMO"); dots(1);
  if (!portrait) {
    txt("INSTANTÂNEO (ESTIMADO)", 12, 34, 2, C_MUTED);
    txt("0", 12, 150, 2, C_MUTED); txt("10", W / 2, 150, 2, C_MUTED, TC_DATUM); txt("20", W - 12, 150, 2, C_MUTED, TR_DATUM);
    int cw = (W - 26) / 2;
    card(10, 170, cw, 52); card(16 + cw, 170, cw, 52);
    txt("MÉDIA VIAGEM", 18, 175, 2, C_MUTED); txt("VAZÃO", 24 + cw, 175, 2, C_MUTED);
  } else {
    txt("INSTANTÂNEO (ESTIMADO)", W / 2, 34, 2, C_MUTED, TC_DATUM);
    txt("0", 12, 152, 2, C_MUTED); txt("10", W / 2, 152, 2, C_MUTED, TC_DATUM); txt("20", W - 12, 152, 2, C_MUTED, TR_DATUM);
    card(10, 180, W - 20, 52); card(10, 238, W - 20, 52);
    txt("MÉDIA DA VIAGEM", 20, 185, 2, C_MUTED); txt("VAZÃO", 20, 243, 2, C_MUTED);
  }
}
static void dynConsumo(const Data& d) {
  if (!portrait) {
    bigVal(0, 12, 50, 230, d.kmplInst, 1, 8, C_TEXT, 0, "km/L");
    if (chg(1, String((int)(d.kmplInst * 5)))) fillBar(12, 136, W - 24, 8, d.kmplInst / 20.0f, C_CYAN);
    int cw = (W - 26) / 2;
    bigVal(2, 18, 192, cw - 16, d.kmplAvg, 1, 4, C_TEXT, 0, "km/L");
    bigVal(3, 24 + cw, 192, cw - 16, d.lph, 1, 4, C_TEXT, 0, "L/h");
  } else {
    bigVal(0, W / 2, 50, W - 20, d.kmplInst, 1, 8, C_TEXT, 1, "km/L");
    if (chg(1, String((int)(d.kmplInst * 5)))) fillBar(12, 138, W - 24, 8, d.kmplInst / 20.0f, C_CYAN);
    bigVal(2, 20, 203, 200, d.kmplAvg, 1, 4, C_TEXT, 0, "km/L");
    bigVal(3, 20, 261, 200, d.lph, 1, 4, C_TEXT, 0, "L/h");
  }
}

// ---------------------------------------------------------------- MISTURA
static int rowY(int i) { return 34 + i * (portrait ? 90 : 66); }
static void staticMistura() {
  header("MISTURA"); dots(2);
  const char* lb[3] = {"CORREÇÃO CURTA", "CORREÇÃO LONGA", "ETANOL NO TANQUE"};
  for (int i = 0; i < 3; i++) txt(lb[i], 12, rowY(i), 2, C_MUTED);
}
static void dynMistura(const Data& d) {
  float v[3] = {d.stft, d.ltft, d.ethanol};
  for (int i = 0; i < 3; i++) {
    int y = rowY(i);
    uint16_t col = i < 2 ? corrColor(v[i]) : C_TEXT;
    if (!portrait) {
      bigVal(i, 12, y + 14, 120, v[i], i == 2 ? 0 : 1, 6, col, 0, "%", i < 2);
      if (chg(10 + i, String((int)(v[i] * 2)))) {
        if (i < 2) centerBar(140, y + 28, W - 152, v[i], 25, i == 0 ? C_CYAN : C_CYAN);
        else fillBar(140, y + 28, W - 152, 8, v[i] / 100.0f, C_GREEN);
      }
    } else {
      bigVal(i, 12, y + 16, W - 24, v[i], i == 2 ? 0 : 1, 6, col, 0, "%", i < 2);
      if (chg(10 + i, String((int)(v[i] * 2)))) {
        if (i < 2) centerBar(12, y + 72, W - 24, v[i], 25, C_CYAN);
        else fillBar(12, y + 72, W - 24, 8, v[i] / 100.0f, C_GREEN);
      }
    }
  }
}

// ---------------------------------------------------------------- MOTOR e VIAGEM (grade de 4)
static void gridRect(int i, int& x, int& y, int& w, int& h) {
  if (!portrait) { w = (W - 26) / 2; h = 76; x = 10 + (i % 2) * (w + 6); y = 36 + (i / 2) * 82; }
  else { w = W - 20; h = 56; x = 10; y = 34 + i * 60; }
}
static void staticGrid(const char* title, int dotIdx, const char* lb[4], const char* un[4], const char* hint) {
  header(title); dots(dotIdx);
  for (int i = 0; i < 4; i++) {
    int x, y, w, h; gridRect(i, x, y, w, h);
    card(x, y, w, h);
    txt(lb[i], x + 10, y + 7, 2, C_MUTED);
    if (un[i] && *un[i]) {
      if (!portrait) txt(un[i], x + w - 10, y + 7, 2, C_MUTED, TR_DATUM);
      else txt(un[i], x + 10, y + 29, 2, C_MUTED);
    }
  }
  if (hint) txt(hint, W / 2, portrait ? 282 : 204, 2, C_MUTED, TC_DATUM);
}
static void gridVal(uint8_t id, int i, float v, int dec, uint8_t font, uint16_t col = C_TEXT) {
  int x, y, w, h; gridRect(i, x, y, w, h);
  int fh = tft.fontHeight(font);
  if (!portrait) bigVal(id, x + 10, y + 26, w - 20, v, dec, font, col, 0);
  else bigVal(id, x + w - 12, y + (h - fh) / 2, w - 90, v, dec, font, col, 2);
}
static void staticMotor() {
  const char* lb[4] = {"CARGA", "ACELERADOR", "AVANÇO IGNIÇÃO", "PRESSÃO COLETOR"};
  const char* un[4] = {"%", "%", "graus", "kPa"};
  staticGrid("MOTOR", 3, lb, un, nullptr);
}
static void dynMotor(const Data& d) {
  gridVal(0, 0, d.load, 0, 6); gridVal(1, 1, d.throttle, 0, 6);
  gridVal(2, 2, d.timing, 0, 6); gridVal(3, 3, d.map, 0, 6);
}
static void staticViagem() {
  const char* lb[4] = {"TEMPO", "DISTÂNCIA", "CONSUMO MÉDIO", "COMB. USADO"};
  const char* un[4] = {"", "km", "km/L", "L"};
  staticGrid("VIAGEM", 4, lb, un, "CLIQUE: ZERAR VIAGEM");
}
static void dynViagem(const Data& d) {
  char b[12]; snprintf(b, sizeof b, "%02u:%02u:%02u", (unsigned)(d.tripSec / 3600), (unsigned)((d.tripSec / 60) % 60), (unsigned)(d.tripSec % 60));
  int x, y, w, h; gridRect(0, x, y, w, h);
  if (!portrait) valTxt(0, x + 10, y + 30, w - 20, String(b), 4, C_TEXT);
  else valTxt(0, x + w - 12, y + (h - 26) / 2, 130, String(b), 4, C_TEXT, TR_DATUM);
  gridVal(1, 1, d.tripKm, 1, 6);
  gridVal(2, 2, d.kmplAvg, 1, 6);
  gridVal(3, 3, d.tripL, 1, 6);
}

// ---------------------------------------------------------------- MANUTENCAO
static const char* MN[4] = {"Reservatório (olhar)", "Líquido de arrefecimento", "Óleo e filtro do motor", "Fluido do câmbio"};
static const char* MM[4] = {"A CADA 7 DIAS", "24 MESES - MANUAL", "12.000 KM OU 12 MESES", "CONFIRMAR NO MANUAL"};
static void maintStatus(const Data& d, int i, String& s, uint16_t& col) {
  switch (i) {
    case 0: if (d.maintDone[0]) { s = "FEITO HOJE"; col = C_GREEN; } else { s = "HÁ 9 DIAS"; col = C_AMBER; } break;
    case 1: s = d.maintDone[1] ? "FEITO HOJE" : "FALTAM 5 MESES"; col = C_GREEN; break;
    case 2: s = d.maintDone[2] ? "FEITO HOJE" : "RODOU 4.200 KM"; col = C_GREEN; break;
    default: s = d.maintDone[3] ? "FEITO HOJE" : "A DEFINIR"; col = d.maintDone[3] ? C_GREEN : C_MUTED; break;
  }
}
static void staticManut() {
  header("MANUTENÇÃO"); dots(5);
  txt("GIRE: TELAS  CLIQUE: ITEM  SEGURE: FEITO", W / 2, portrait ? 286 : 208, 1, C_MUTED, TC_DATUM);
}
static void dynManut(const Data& d) {
  for (int i = 0; i < 4; i++) {
    String s; uint16_t col; maintStatus(d, i, s, col);
    bool sel = (d.maintSel == i);
    if (!chg(20 + i, s + "|" + String(sel) + "|" + String(col))) continue;
    int y = portrait ? 34 + i * 61 : 34 + i * 43;
    int h = portrait ? 58 : 39;
    uint16_t border = sel ? C_CYAN : (i == 0 && !d.maintDone[0] ? C_AMBER : C_LINE);
    card(10, y, W - 20, h, border);
    txt(MN[i], 20, y + (portrait ? 5 : 3), 2, C_TEXT);
    txt(MM[i], 20, y + (portrait ? 23 : 20), 2, C_MUTED);
    if (!portrait) {
      txt(s.c_str(), W - 20, y + 11, 2, col, TR_DATUM);
    } else {
      tft.fillCircle(24, y + 47, 4, col);
      txt(s.c_str(), 34, y + 39, 2, col);
    }
  }
}

// ---------------------------------------------------------------- RESUMO
static void staticResumo() {
  header("AO LIGAR", "10:14 - TER 20 OUT");
  txt("GIRE O DIAL PARA COMEÇAR", W / 2, portrait ? 300 : 216, 2, C_CYAN, TC_DATUM);
  if (!portrait) {
    card(10, 148, W - 20, 62);
    txt("ÚLTIMA VIAGEM", 20, 151, 2, C_MUTED);
    const char* sl[4] = {"TEMPO", "KM", "KM/L", "MÁX. MOTOR"};
    for (int i = 0; i < 4; i++) txt(sl[i], 20 + i * 76, 169, 1, C_MUTED);
  } else {
    card(10, 194, W - 20, 100);
    txt("ÚLTIMA VIAGEM", 20, 199, 2, C_MUTED);
    const char* sl[4] = {"TEMPO", "KM", "KM/L", "MÁX. MOTOR"};
    for (int i = 0; i < 4; i++) txt(sl[i], 20 + (i % 2) * 108, 220 + (i / 2) * 38, 1, C_MUTED);
  }
  // valores da ultima viagem (fixos nesta etapa; depois vem do SD/flash)
  if (!portrait) {
    const char* lv[4] = {"00:42", "18,6", "11,4", "96"};
    for (int i = 0; i < 4; i++) txt(lv[i], 20 + i * 76, 180, 4, C_TEXT);
    drawUnit(20 + 3 * 76 + tft.textWidth("96", 4) + 4, 180 + 26, "°C", 2, C_MUTED);
  } else {
    const char* lv[4] = {"00:42", "18,6", "11,4", "96"};
    for (int i = 0; i < 4; i++) txt(lv[i], 20 + (i % 2) * 108, 230 + (i / 2) * 38, 4, C_TEXT);
    drawUnit(20 + 108 + tft.textWidth("96", 4) + 4, 268 + 26, "°C", 2, C_MUTED);
  }
}
static void resumoRow(int i, const char* label, const String& val, uint16_t col) {
  if (!portrait) {
    int y = 36 + i * 37;
    card(10, y, W - 20, 32);
    tft.fillCircle(24, y + 16, 4, col);
    txt(label, 36, y + 8, 2, C_MUTED);
    txt(val.c_str(), W - 20, y + 8, 2, col, TR_DATUM);
  } else {
    int y = 36 + i * 52;
    card(10, y, W - 20, 48);
    txt(label, 20, y + 5, 2, C_MUTED);
    tft.fillCircle(24, y + 36, 4, col);
    txt(val.c_str(), 34, y + 24, 2, col);
  }
}
static void dynResumo(const Data& d) {
  String v[3]; uint16_t c[3];
  v[0] = d.obdOk ? "CONECTADO" : "SEM LEITOR"; c[0] = d.obdOk ? C_GREEN : C_RED;
  v[1] = d.dtcCount ? String(d.dtcCount) + " ATIVOS" : "NENHUM"; c[1] = d.dtcCount ? C_AMBER : C_GREEN;
  v[2] = "RESERVATÓRIO - 9 DIAS"; c[2] = C_AMBER;
  const char* rl[3] = {"LEITOR OBD", "CÓDIGOS DE FALHA", "LEMBRETE"};
  for (int i = 0; i < 3; i++) if (chg(i, v[i] + "|" + String(c[i]))) resumoRow(i, rl[i], v[i], c[i]);
}

// ---------------------------------------------------------------- CODIGOS (oficina)
struct DtcInfo { const char* code; const char* l1; const char* l2; };
static const DtcInfo DTCS[2] = {
  {"P0128", "Liquido abaixo da temp.", "do termostato"},
  {"P0171", "Mistura pobre", "(ar demais / pouco comb.)"}
};
static void staticCodigos() { header("OFICINA · CÓDIGOS"); }
static void dynCodigos(const Data& d) {
  if (chg(30, String(d.dtcCount) + "|" + String(portrait))) {
    tft.fillRect(W - 100, 4, 96, 20, C_BG);
    if (d.dtcCount) {
      tft.fillCircle(W - 90, 14, 4, C_AMBER);
      String s = String(d.dtcCount) + " ATIVOS"; txt(s.c_str(), W - 12, 6, 2, C_AMBER, TR_DATUM);
    } else { txt("NENHUM", W - 12, 6, 2, C_GREEN, TR_DATUM); }
    tft.fillRect(0, 30, W, H - 30, C_BG);
    int n = min((int)d.dtcCount, 2);
    for (int i = 0; i < n; i++) {
      if (!portrait) {
        int y = 38 + i * 80;
        card(10, y, W - 20, 72, C_AMBER);
        txt(DTCS[i].code, 22, y + 23, 4, C_AMBER);
        txt(DTCS[i].l1, 100, y + 17, 2, C_TEXT);
        txt(DTCS[i].l2, 100, y + 37, 2, C_TEXT);
      } else {
        int y = 36 + i * 106;
        card(10, y, W - 20, 100, C_AMBER);
        txt(DTCS[i].code, 22, y + 10, 4, C_AMBER);
        txt(DTCS[i].l1, 22, y + 46, 2, C_TEXT);
        txt(DTCS[i].l2, 22, y + 66, 2, C_TEXT);
      }
    }
    if (!n) txt("NENHUM CÓDIGO ARMAZENADO", W / 2, H / 2 - 8, 2, C_GREEN, TC_DATUM);
    if (!portrait) {
      txt("CLIQUE: APAGAR", 12, 214, 2, C_CYAN);
      txt("SEGURE K0: SAIR", W - 12, 214, 2, C_CYAN, TR_DATUM);
    } else {
      txt("CLIQUE: APAGAR", W / 2, 258, 2, C_CYAN, TC_DATUM);
      txt("SEGURE K0: SAIR", W / 2, 280, 2, C_CYAN, TC_DATUM);
    }
  }
}

// ---------------------------------------------------------------- ALERTA (tela cheia)
static void staticAlerta() {
  tft.fillScreen(C_REDBG);
  for (int i = 0; i < 4; i++) tft.drawRect(i, i, W - 2 * i, H - 2 * i, C_RED);
  int cx = W / 2;
  if (!portrait) {
    triangle(cx - 84, 24, 12, C_RED, C_REDBG);
    txt("ALERTA", cx + 8, 10, 4, C_RED, TC_DATUM, 0, C_REDBG);
    txt("MOTOR SUPERAQUECENDO", cx, 42, 4, C_TEXT, TC_DATUM, 0, C_REDBG);
    txt("ENCOSTE COM SEGURANÇA", cx, 158, 4, C_TEXT, TC_DATUM, 0, C_REDBG);
    txt("CLIQUE NO DIAL: SILENCIAR", cx, 200, 2, C_MUTED, TC_DATUM, 0, C_REDBG);
  } else {
    triangle(cx, 30, 18, C_RED, C_REDBG);
    txt("ALERTA", cx, 56, 4, C_RED, TC_DATUM, 0, C_REDBG);
    txt("MOTOR", cx, 92, 4, C_TEXT, TC_DATUM, 0, C_REDBG);
    txt("SUPERAQUECENDO", cx, 118, 4, C_TEXT, TC_DATUM, 0, C_REDBG);
    txt("ENCOSTE COM", cx, 238, 4, C_TEXT, TC_DATUM, 0, C_REDBG);
    txt("SEGURANÇA", cx, 264, 4, C_TEXT, TC_DATUM, 0, C_REDBG);
    txt("CLIQUE NO DIAL: SILENCIAR", cx, 296, 2, C_MUTED, TC_DATUM, 0, C_REDBG);
  }
}
static void dynAlerta(const Data& d) {
  // fundo avermelhado: bigVal limpa com C_BG, entao desenha-se aqui por conta propria
  String sig = String((int)d.coolant);
  if (!chg(0, sig)) return;
  int y = portrait ? 146 : 70; int fh = tft.fontHeight(8);
  tft.fillRect(10, y, W - 20, fh, C_REDBG);
  int nw = numRun(0, 0, d.coolant, 0, 8, C_RED, false, false);
  int uw = unitW("°C", 4); int total = nw + 6 + uw; int x0 = W / 2 - total / 2;
  tft.setTextDatum(TL_DATUM); tft.setTextColor(C_RED, C_REDBG);
  char b[8]; dtostrf(d.coolant, 0, 0, b); tft.drawString(b, x0, y, 8);
  tft.setTextColor(C_MUTED, C_REDBG);
  int ux = x0 + nw + 6; int uy = y + fh - tft.fontHeight(4);
  tft.drawCircle(ux + 5, uy + 7, 4, C_MUTED); tft.drawCircle(ux + 5, uy + 7, 3, C_MUTED);
  tft.drawString("C", ux + 14, uy, 4);
}

// ---------------------------------------------------------------- orquestracao
static void applyRotation() {
  tft.setRotation(portrait ? 0 : 1);
  W = tft.width(); H = tft.height();
  lastKey = -1;
}
static void begin(bool port) {
  portrait = port;
  tft.init();
  applyRotation();
  tft.fillScreen(C_BG);
}
static void setPortrait(bool p) { portrait = p; applyRotation(); }
static void go(Screen s) { cur = s; lastKey = -1; }

static void drawStatic(bool overlay) {
  for (int i = 0; i < 48; i++) cache[i] = "";
  if (overlay) { staticAlerta(); return; }
  tft.fillScreen(C_BG);
  switch (cur) {
    case S_ARREF: staticArref(); break;
    case S_CONSUMO: staticConsumo(); break;
    case S_MISTURA: staticMistura(); break;
    case S_MOTOR: staticMotor(); break;
    case S_VIAGEM: staticViagem(); break;
    case S_MANUT: staticManut(); break;
    case S_RESUMO: staticResumo(); break;
    case S_CODIGOS: staticCodigos(); break;
  }
}
static void drawDyn(const Data& d, bool overlay) {
  if (overlay) { dynAlerta(d); return; }
  if (cur != S_CODIGOS) obdDot(d);
  switch (cur) {
    case S_ARREF: dynArref(d); break;
    case S_CONSUMO: dynConsumo(d); break;
    case S_MISTURA: dynMistura(d); break;
    case S_MOTOR: dynMotor(d); break;
    case S_VIAGEM: dynViagem(d); break;
    case S_MANUT: dynManut(d); break;
    case S_RESUMO: dynResumo(d); break;
    case S_CODIGOS: dynCodigos(d); break;
  }
}
// chamar a cada loop; redesenha so o que mudou
static void render(const Data& d, Level lvl, bool muted, uint32_t now) {
  bool overlay = (lvl == L_ALERT && !muted);
  int bm = (lvl == L_WARN) ? 1 : ((lvl == L_ALERT && muted) ? 2 : 0);
  int key = cur * 100 + (portrait ? 10 : 0) + bm + (overlay ? 50 : 0);
  bool force = false;
  if (key != lastKey) {
    bannerMode = bm; lastKey = key; drawStatic(overlay); force = true;
  }
  if (force || now - lastDyn >= 150) { lastDyn = now; drawDyn(d, overlay); }
}
static bool overlayActive(Level lvl, bool muted) { return lvl == L_ALERT && !muted; }

}  // namespace UI
