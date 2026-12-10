// Teste: tela ST7789 + dial EC11 (sem OBD). Colocar este arquivo em src/main.cpp
#include <Arduino.h>
#include <TFT_eSPI.h>

TFT_eSPI tft;

// Pinos do dial e botões
const int PIN_A = 32;
const int PIN_B = 33;
const int PIN_PUSH = 25;  // clique do dial
const int PIN_K0 = 26;    // botão quadrado

const int NUM_TELAS = 5;
const char* NOMES[NUM_TELAS] = {"RPM / VELOCIDADE", "TEMPERATURAS", "MOTOR", "BATERIA", "VIAGEM"};

// --- Dial (leitura por interrupção) ---
volatile int32_t passos = 0;
volatile uint8_t estadoAnt = 0;
const int8_t TAB[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

void IRAM_ATTR lerEncoder() {
  uint8_t s = (digitalRead(PIN_A) << 1) | digitalRead(PIN_B);
  estadoAnt = ((estadoAnt << 2) | s) & 0x0F;
  passos += TAB[estadoAnt];
}

int telaAtual = 0;
int32_t base = 0;
uint32_t zeroMs = 0;
uint32_t ultimaAtualizacao = 0;

void desenhaFundo() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.setTextPadding(0);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString(NOMES[telaAtual], 10, 8, 4);
  tft.drawFastHLine(0, 38, 320, TFT_DARKGREY);
  for (int i = 0; i < NUM_TELAS; i++) {
    tft.fillCircle(160 - (NUM_TELAS - 1) * 8 + i * 16, 226, 4, i == telaAtual ? TFT_WHITE : TFT_DARKGREY);
  }
  ultimaAtualizacao = 0;  // força redesenhar os valores
}

void linha(int i, const char* rotulo, const char* valor) {
  int y = 80 + i * 52;
  tft.setTextPadding(0);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  tft.drawString(rotulo, 10, y, 4);
  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextPadding(130);
  tft.drawString(valor, 310, y, 6);
}

void desenhaValores() {
  char b[24];
  uint32_t t = millis();
  // Valores simulados só para teste
  int rpm = 900 + (int)(800 * (1 + sin(t / 700.0)) / 2);
  int vel = (int)(60 * (1 + sin(t / 2000.0)));

  switch (telaAtual) {
    case 0:
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.setTextPadding(200);
      snprintf(b, sizeof b, "%d", rpm);
      tft.drawString(b, 130, 100, 7);
      snprintf(b, sizeof b, "%d", vel);
      tft.drawString(b, 130, 175, 7);
      tft.setTextPadding(0);
      tft.setTextDatum(ML_DATUM);
      tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
      tft.drawString("RPM", 250, 100, 4);
      tft.drawString("km/h", 250, 175, 4);
      break;
    case 1:
      snprintf(b, sizeof b, "%d", 85 + (int)(5 * sin(t / 3000.0)));
      linha(0, "Liquido (C)", b);
      snprintf(b, sizeof b, "%d", 32 + (int)(3 * sin(t / 2500.0)));
      linha(1, "Admissao (C)", b);
      break;
    case 2:
      snprintf(b, sizeof b, "%d", 30 + (int)(20 * sin(t / 1500.0)));
      linha(0, "Carga (%)", b);
      snprintf(b, sizeof b, "%d", 15 + (int)(10 * sin(t / 1100.0)));
      linha(1, "Acelerador (%)", b);
      break;
    case 3:
      snprintf(b, sizeof b, "%d.%d", 14, (int)(abs(sin(t / 2000.0)) * 9));
      linha(0, "Tensao (V)", b);
      break;
    case 4: {
      uint32_t s = (t - zeroMs) / 1000;
      snprintf(b, sizeof b, "%02lu:%02lu", s / 60, s % 60);
      linha(0, "Tempo", b);
      tft.setTextPadding(0);
      tft.setTextDatum(TL_DATUM);
      tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
      tft.drawString("clique no dial = zerar", 10, 170, 2);
      break;
    }
  }
}

void mudaTela(int dir) {
  telaAtual = (telaAtual + dir + NUM_TELAS) % NUM_TELAS;
  desenhaFundo();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_A, INPUT_PULLUP);
  pinMode(PIN_B, INPUT_PULLUP);
  pinMode(PIN_PUSH, INPUT_PULLUP);
  pinMode(PIN_K0, INPUT_PULLUP);
  estadoAnt = (digitalRead(PIN_A) << 1) | digitalRead(PIN_B);
  attachInterrupt(PIN_A, lerEncoder, CHANGE);
  attachInterrupt(PIN_B, lerEncoder, CHANGE);

  tft.init();
  tft.setRotation(1);  // paisagem 320x240
  zeroMs = millis();
  desenhaFundo();
}

void loop() {
  // Dial: 4 passos = 1 clique
  int32_t d = passos - base;
  if (d >= 4) { base += 4; mudaTela(+1); }
  else if (d <= -4) { base -= 4; mudaTela(-1); }

  // Botões (detecta o momento do aperto)
  static bool pushAnt = true, k0Ant = true;
  bool push = digitalRead(PIN_PUSH), k0 = digitalRead(PIN_K0);
  if (!push && pushAnt) { zeroMs = millis(); Serial.println("PUSH"); }
  if (!k0 && k0Ant) { telaAtual = 0; desenhaFundo(); Serial.println("K0"); }
  pushAnt = push;
  k0Ant = k0;

  if (millis() - ultimaAtualizacao > 150) {
    ultimaAtualizacao = millis();
    desenhaValores();
  }
  delay(5);
}
