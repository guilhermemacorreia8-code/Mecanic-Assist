Projeto: S30 Dash, computador de bordo OBD para Jeep Renegade Sport AT 2018 (flex). ESP32-DevKitC V4 (WROOM-32D), PlatformIO + Arduino, TFT_eSPI (ST7789 240x320). A pasta aberta e o firmware da ETAPA 1 (telas, dial, botoes, alertas, dados SIMULADOS). Sua tarefa: ETAPA 2, trocar a simulacao por hardware real, sem quebrar a etapa 1.

LEIA ANTES DE ESCREVER: MAPA_DE_PINOS.md, platformio.ini, include/pins.h, data.h, alerts.h, input.h, ui.h, src/main.cpp. Os pinos sao FIXOS, nao mude nenhum. A fiacao ja esta montada.

REGRAS GERAIS
- Estilo atual: headers em include/ com `namespace X { static ... }`, sem classes novas sem necessidade. Cada modulo novo: `begin()` e `update(uint32_t now)` NAO bloqueantes. Proibido `delay()` no loop e `String` em laco quente (use char[] / buffers fixos). Sem alocacao dinamica no loop.
- Nao altere layout/visual de ui.h, exceto o minimo para mostrar dados reais ja previstos nas telas. Se faltar espaco para um dado novo, so exponha em `Data` e liste no relatorio final.
- Crie include/config.h com todas as constantes ajustaveis: `SIM_MODE` (1 = usa Sim da etapa 1 e ignora hardware, 0 = real), `OBD_LOG_RAW` (1 = imprime cada comando/resposta ELM no Serial), nome/MAC do ELM327, cilindrada (1.8 L), limites de alerta, intervalos.
- Boot rapido: a primeira tela tem que aparecer em menos de 1,5 s. Inicie tela primeiro, depois os modulos. O carro tem start-stop e a tomada 12 V corta com a ignicao desligada, entao o ESP32 reinicia varias vezes: nada pode depender de uma partida lenta.
- UI roda no core 1 (loop). Bluetooth/OBD roda numa task FreeRTOS no core 0. Compartilhe dados via struct com `volatile`/mutex simples; a UI nunca espera o OBD.
- platformio.ini: adicione `board_build.partitions = huge_app.csv` (Bluetooth classico estoura a particao padrao) e as libs necessarias (RTClib para o DS3231; MPU6050 pode ser lido direto por registradores, sem lib). Mantenha as build_flags do TFT_eSPI.
- Compile (`pio run`) apos CADA modulo e so avance se compilar. Faca um commit por modulo.

MODULOS (nesta ordem)

1) include/obd.h  - ELM327 por Bluetooth classico (BluetoothSerial), com reconexao.
 - Conecta pelo nome (padrao "OBDII", configuravel; tente tambem por MAC salvo em Preferences). Reconexao automatica com backoff (2 s, 5 s, 10 s, ate 30 s). Sem resposta por 5 s => `data.obdOk=false`.
 - Init: ATZ, ATE0, ATL0, ATS0, ATH0, ATSP0. Depois consulte 0100/0120/0140 e guarde o bitmap de PIDs suportados; so consulte PIDs suportados.
 - Polling em round-robin com prioridade: temperatura do liquido (0105) a cada ~1 s; demais a cada 2-3 s. Parser tolerante (ignora "SEARCHING...", "NO DATA", "?", echo, espacos, `>` final). Timeout por comando de 400 ms, ate 2 tentativas. Clones ELM327 baratos sao instaveis: nunca trave a task.
 - PIDs: 0105 liquido (A-40); 010C RPM ((256A+B)/4, so para detectar motor ligado, nao exibir); 010D velocidade (A); 010B MAP kPa (A); 010E avanco (A/2-64); 0104 carga (A*100/255); 0111 borboleta (A*100/255); 0106/0107 STFT/LTFT ((A-128)*100/128); 0110 MAF g/s ((256A+B)/100); 010F IAT (A-40); 0152 etanol % (A*100/255); 0142 tensao do modulo ((256A+B)/1000); 0101 (A&0x7F = numero de DTC, bit7 = MIL). Modo 03 le DTC, modo 04 apaga (so quando o usuario confirmar na tela de codigos, que ja existe).
 - Temperatura do cambio (ATF): comando proprietario modo 22 desconhecido. Crie `OBD_ATF_CMD` vazio em config.h; se vazio, `data.atf = NAN`. Nao invente PID.
 - Consumo: se houver MAF, `lph = MAF*3600/(AFR*dens)` com `AFR = 14.7 - 5.7*E/100` e `dens = 745 + 44*E/100` (g/L), E = etanol %. Se nao houver MAF, estime por velocidade-densidade (MAP, IAT, RPM, rendimento volumetrico 0,85, cilindrada de config.h) e marque `data.lphEstimated = true`. `kmplInst = speed/lph` (so se speed > 3 km/h). `tripKm` integra a velocidade; `tripL` integra lph; `kmplAvg = tripKm/tripL`.
 - `coolantMaxTrip` continua existindo. `dtcCount` vem do 0101.

2) include/rtc.h  - DS3231 no Wire1 (SDA=15, SCL=0, nao mude).
 - Le hora, temperatura do chip. Se `lostPower`, ajuste pela data/hora de compilacao (__DATE__/__TIME__) e sinalize no Serial. Exponha `Rtc::now()` (epoch) e `Rtc::valid`.
 - Falha de I2C nunca trava: timeout e segue sem relogio.

3) include/imu.h  - MPU6050 no Wire (SDA=16, SCL=17), endereco 0x69.
 - Leitura direta por registradores, filtro passa-baixa, ±4 g. Calibracao de zero (case fixo no difusor: o angulo de montagem varia) salva em Preferences; acione por segurar K0 + clique do dial por 2 s em qualquer tela (nao conflita com K0 longo isolado).
 - Exponha ax, ay, az (g), pitch, roll e eventos: frenagem forte (> 0,40 g), aceleracao forte, curva forte (lateral > 0,40 g). Contadores por viagem.

4) include/sdlog.h  - microSD no SPI proprio (`SPIClass(HSPI)`, SCK=14, MOSI=2, MISO=19, CS=27).
 - Cartao ausente/defeituoso: segue sem log, sem travar, e sinaliza.
 - Um CSV por viagem em /trips/AAAAMMDD_HHMMSS.csv (nome pelo RTC; se RTC invalido, use contador). Uma linha a cada 2 s com o motor ligado (RPM > 300): epoch, liquido, atf, vel, kmpl, lph, carga, stft, ltft, etanol, tensao, ax, ay. `flush()` a cada 10 s (a energia pode cair a qualquer momento). Cabecalho na primeira linha.

5) Persistencia e start-stop (include/persist.h)
 - Salve em NVS (Preferences) a cada 30 s e em eventos relevantes: tripKm, tripSec, tripL, coolantMaxTrip, contadores IMU, itens de manutencao (km acumulados, feito/nao), orientacao da tela.
 - Ao ligar: se o RTC mostrar que o ultimo salvamento foi ha menos de 3 min, CONTINUE a mesma viagem (start-stop). Senao, comece viagem nova e arquive a antiga.
 - Detecte motor ligado por RPM > 300 (ou velocidade > 0). Fim de viagem = motor desligado por mais de 3 min.

6) Alertas (alerts.h): mantenha a logica e a API existentes. Adicione, com limites em config.h: temperatura do ATF (so se nao for NAN), tensao baixa (< 11,8 V com motor ligado), DTC novo, e aviso informativo (sem buzzer) para OBD desconectado ha mais de 30 s. Nada de buzzer por perda de Bluetooth.

7) main.cpp: com `SIM_MODE=0`, troque `Sim::update` pelos dados reais; com `SIM_MODE=1`, tudo como esta hoje. Boot imprime no Serial um resumo: `[OBD] [RTC] [IMU] [SD]` com ok/falha. Se couber na UI sem mexer no layout, um icone discreto de estado (BT/OBD, SD, RTC, IMU) no cabecalho; senao, so Serial.

TESTE SEM O CARRO
 - `SIM_MODE=1` valida a UI. Para a camada OBD, adicione um modo `OBD_MOCK=1` que gera respostas ELM327 simuladas (mesmo parser) para testar sem Bluetooth/carro, incluindo respostas ruins ("NO DATA", linhas truncadas).

ENTREGA
 - Compila com `pio run` sem warnings relevantes. README_ETAPA2.md curto: o que foi feito por modulo, o que e suposicao (PIDs que o Renegade pode nao responder, ATF), como alternar SIM_MODE/OBD_MOCK/OBD_LOG_RAW, e a lista do que ficou sem espaco na UI.
 - Nao invente dados: tudo que o carro nao responder fica NAN e a UI mostra "--".
