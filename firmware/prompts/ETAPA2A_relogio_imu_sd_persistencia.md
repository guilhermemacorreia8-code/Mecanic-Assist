# Etapa 2A (relógio, MPU6050, microSD, persistência) — prompt enviado em 28/10/2026

Foi escrito para o Antigravity; serve igual para o Claude Code (cole como primeira instrução, com a pasta `firmware/` aberta).
Status: NÃO sei se foi executado. Confira no repositório local do usuário antes de repetir.

```
Projeto S30 Dash (ESP32-DevKitC, PlatformIO, Arduino, TFT_eSPI). A pasta e o firmware da etapa 1 (telas, dial, botoes, alertas, dados SIMULADOS). Esta e a ETAPA 2A: ligar relogio, acelerometro, microSD e salvamento. Os dados do carro continuam simulados (Sim). OBD fica para a proxima etapa. Pinos FIXOS (include/pins.h), nao mude nenhum.

Leia so: platformio.ini, include/pins.h, data.h, alerts.h, src/main.cpp e MAPA_DE_PINOS.md. Nao altere ui.h nem input.h.

REGRAS
- Estilo atual: headers em include/ com namespace e funcoes static. Cada modulo tem begin() e update(uint32_t now), NAO bloqueantes. Sem delay() no loop, sem String em laco, sem alocacao dinamica no loop.
- Hardware ausente ou com falha nunca trava o boot: segue sem o modulo e marca como indisponivel. Timeout em toda leitura I2C/SPI.
- Boot rapido: desenhe a primeira tela antes de iniciar RTC/IMU/SD.
- Compile UMA vez no fim (`pio run`). Sem testes demorados, sem README, sem relatorio longo. Resposta final: no maximo 10 linhas.

TAREFAS
1) include/config.h: `#define ENABLE_BUZZER_LED 0`. Com 0, alerts.h NAO configura nem escreve em PIN_BUZZER e PIN_LED_R (buzzer e LED ainda nao estao ligados). A logica de nivel (OK/AVISO/ALERTA), silenciar e o visual de alerta na tela continuam iguais.
2) include/rtc.h: DS3231 no Wire1 (SDA=15, SCL=0, use Wire1.begin(PIN_I2C2_SDA, PIN_I2C2_SCL)). Lib: adafruit/RTClib (adicione em lib_deps no platformio.ini, mantendo o resto). Se lostPower, ajuste pela data/hora de compilacao (__DATE__/__TIME__). Exponha Rtc::valid, Rtc::epoch() e Rtc::tempC.
3) include/imu.h: MPU6050 no Wire (SDA=16, SCL=17, endereco 0x69), leitura direta por registradores (sem lib), faixa de 4 g, filtro passa-baixa. Acorde o chip (PWR_MGMT_1). Exponha ax, ay, az (g), pitch e roll (graus) e coloque esses campos em `Data` (data.h). Calibracao de zero: comando 'c' pela Serial grava o offset em Preferences; no boot carregue o offset.
4) include/sdlog.h: microSD no SPI proprio: `SPIClass sdSpi(HSPI)` com SCK=14, MISO=19, MOSI=2, CS=27. Um CSV por viagem em /trips/AAAAMMDD_HHMMSS.csv (nome pelo RTC; sem RTC valido, use contador salvo em Preferences). Cabecalho na primeira linha. Uma linha a cada 2 s: epoch, coolant, atf, kmplInst, lph, load, stft, ltft, ax, ay. flush() a cada 10 s (a energia pode cair a qualquer momento). Sem cartao: ignora, sem travar.
5) include/persist.h: salve em Preferences (namespace "s30") a cada 30 s: tripKm, tripSec, tripL, coolantMaxTrip, maintDone[4], maintSel e o epoch do salvamento. No boot: se o RTC for valido e o ultimo salvamento foi ha menos de 3 min, RESTAURE a viagem (o carro tem start-stop e reinicia o ESP32); senao comece viagem nova. Sem RTC valido, restaure sempre.
6) main.cpp: chame os modulos novos; troque `Sim::update` so no que ja existe (dados do carro seguem simulados). No setup imprima UMA linha por modulo na Serial, exatamente neste formato: `[RTC] ok 2026-10-28 17:59:00 24.5C` ou `[RTC] falha`; `[IMU] ok` ou `[IMU] falha`; `[SD] ok /trips/<arquivo>.csv` ou `[SD] sem cartao`; `[PERSIST] viagem restaurada` ou `[PERSIST] viagem nova`.
```

Como o usuário julga o resultado (na bancada, sem carro): as 4 linhas `[RTC] [IMU] [SD] [PERSIST]` no monitor serial; desligar o USB por 1 min e religar deve dar "viagem restaurada"; o CSV deve ganhar uma linha a cada 2 s.
