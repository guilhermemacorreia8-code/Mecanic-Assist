# S30 Dash — computador de bordo OBD para Jeep Renegade (ESP32 + tela TFT + case impresso em 3D)

Documento de passagem (handoff) escrito em 10/12/2026 a partir de toda a conversa no Claude (chat). Leia inteiro antes de mexer em qualquer coisa. Idioma de trabalho: **português do Brasil**.

> Atenção ao nome: "S30" aqui é só o prefixo deste projeto (**S30 Dash**). Não tem relação com o telescópio SeeStar S30 nem com o app "S30 Cosmic Companion" do mesmo usuário (projeto separado, HTML/CSS/JS puro).

---------------------------------------------------------------------------

## 0. Visão do produto — Mecanic Assist (decidido em 10/12/2026)

**Nome provisório do produto: Zelo** (decidido em 25/12/2026; definitivo depois de checar INPI e domínio). Especificação do app: `docs/app/ESPECIFICACAO_APP.md`.

O projeto cresceu: o painel S30 Dash passa a ser **uma das duas peças**. A outra é um **app no celular com IA**, um "mecânico/consultor de bolso" que acompanha o histórico do carro viagem a viagem. Repositório: `guilhermemacorreia8-code/Mecanic-Assist` (branch padrão `main`). **O usuário não usa mais o Antigravity: todo o trabalho é feito direto com o Claude Code** (nuvem no Mac do trabalho, local em casa).

### Arquitetura (fechada; hardware revisto em 25/12/2026 — ver "Hardware do protótipo")
```
Vgate iCar Pro (BLE 4.0) ──BLE──► Guition ESP32-S3 (painel) ──BLE──► App Android ──► seu servidor ──► IA (Claude API)
                                    └─ cartão SD: CSV de cada viagem (backup)
```
- O leitor OBD aceita uma conexão só e é dedicado ao painel → **o celular NÃO lê o OBD direto**; recebe tudo do painel por **BLE**. O ESP32-S3 é cliente BLE do leitor e servidor BLE do celular ao mesmo tempo (a pilha suporta os dois papéis; **não testado**).
- O **painel continua autônomo** (mostra, alerta e grava no SD sem celular).
- **Fim de viagem:** a ignição corta a energia do painel na hora, então ele não consegue enviar nada depois. O painel transmite **ao vivo** (~1 leitura/s) e **quem detecta o fim da viagem é o app** (BLE caiu e não voltou em ~3 min, por causa do start-stop). Se o celular não estava no carro, o CSV do SD é enviado na próxima ligação com o app conectado.
- **App:** celular **Android**, HTML/CSS/JS puro **empacotado como APK com Capacitor** e baixado do site, sem loja (decidido em 25/12/2026). Motivo: PWA/Chrome corta **GPS e BLE com a tela apagada**; o APK mantém os dois em segundo plano (com notificação fixa). Custos: instalação por fontes desconhecidas (tutorial no site) e atualização própria. Deve rodar também na multimídia ADAK (Android 14).
- **GPS do celular** grava o trajeto de cada viagem (mapa, "onde estacionei", km mais preciso); opcional e com consentimento (LGPD).
- **Carro em 360° do modelo da pessoa** na tela inicial (protótipo com SUV genérico em wireframe, a refinar com modelo 3D sólido); risco de direito sobre o desenho dos carros de marca → licenciar, estilizar ou usar tipo de carroceria.

### Hardware do protótipo (decidido em 25/12/2026, comprado no AliExpress, entrega prevista 07–12/01/2027)
Substitui, **para o protótipo**, o ESP32-DevKitC + tela 2,4" + DS3231 + case 3D (§4–§6 ficam como histórico; peças guardadas).
| Item | Escolha | Por quê |
|---|---|---|
| Tela/MCU | **Guition JC3248W535**, variante "ESP32-S3 3.5 Inch": 3,5" IPS 320×480 (controlador AXS15231B), toque capacitivo, 8 MB PSRAM, 16 MB flash, slot TF, USB-C, case plástico pronto (94,5 × 62 mm). ~R$ 172 com imposto | Já vem pronta com case (sem impressão 3D); 143 avaliações 4.9 |
| Leitor OBD | **Vgate iCar Pro, variante BT 4.0 (BLE)**. ~R$ 140 com imposto | ESP32-S3 **não tem Bluetooth clássico** → o ELM327 v1.5 antigo (só clássico, só Android) não serve. Conferir BLE com o app nRF Connect quando chegar |
| Cabo | USB-A → USB-C com ponta USB-C em 90°, 1 m | USB-A garante que a placa liga (C-C/PD pode não ligar placa sem resistores CC) |
| Alimentação | USB do console do Renegade **ou** saída USB-A do carregador 12 V do usuário | A USB do console depende da instalação da multimídia ADAK: testar se carrega com o carro ligado e **corta ao desligar**; se não cortar ou não tiver energia, usar o carregador |
- **Sem relógio (RTC), por decisão:** o painel conta o tempo desde que ligou; quando o celular conecta em qualquer momento da viagem, o app converte para hora real. Só viagens **inteiras** sem celular ficam com data aproximada (ordem e duração preservadas). O DS3231 pode ser adicionado depois no conector I²C, se fizer falta.
- **Sem MPU6050** (decisão do usuário). Sem bateria de lítio (calor no painel).
- **Consequências no firmware:** o código da etapa 1 (TFT_eSPI, 320×240, dial EC11 + K0) **não roda direto**: tela nova (AXS15231B, provavelmente via biblioteca do fabricante/LVGL — a confirmar), toque no lugar do dial/K0, layouts a adaptar de 320×240 para 480×320 (os desenhos se aproveitam). Pinagem dos conectores (I²C de 4 pinos etc.) a confirmar pelo esquema quando a placa chegar.

### IA (princípios fechados; detalhes a definir depois)
- O modelo **não aprende sozinho**: cada análise começa do zero. "Ficar mais inteligente com o uso" = **o banco de dados cresce** e o código calcula um **perfil do "normal" deste carro** (ex.: faixa em que o líquido estabiliza, faixa usual da correção longa).
- **Número quem calcula é o código; a IA interpreta.** A IA nunca recebe o banco inteiro: recebe um pacote enxuto com perfil + resumo da viagem + tendência + trechos relevantes de manuais (busca/RAG).
- Ao fim de cada viagem: o app calcula o resumo (máx. do líquido, tempo >100 °C, médias STFT/LTFT, consumo, DTCs), guarda no histórico e chama a IA, que decide **se** vale avisar.
- Camadas de conhecimento: manuais (proprietário/manutenção/oficina do Renegade 1.8 flex AT), defeitos conhecidos do modelo (**só com fonte**), histórico do carro (já registrar: válvula termostática e tampa do reservatório trocadas), observações do usuário.
- **A IA não roda o tempo todo:** o código processa continuamente; a IA roda **1 vez por dia/viagem** sobre um resumo pronto, e sob demanda quando o usuário pergunta.
- **Custo estimado (preços de tabela dez/2026, conferir antes de precificar):** por carro/mês, ~US$ 5 com Claude Opus 5.6 em tudo (análise diária ~20 mil tokens de entrada + ~2 mil de saída, mais ~10 perguntas); ~US$ 2,50 com Sonnet 5.6; ~US$ 0,15 com Haiku 5.5. Batch API (−50%), cache de prompt (instruções/manual iguais por modelo de carro) e triagem em camadas podem levar a ~US$ 1–3. **No protótipo: Opus 5.6 em tudo**; otimizar só com clientes e medição de qualidade.
- **A chave da API nunca fica no app:** só o servidor fala com a API do Claude.
- **Em aberto:** formato do resumo (depende do log real do carro, etapa 2C).

### Produto e venda (visão, decidido em 25/12/2026)
- Kit (tela + leitor OBD) para **vários carros com OBD2** + **assinatura mensal** do app com IA (faixa pensada: R$ 19,90–29,90).
- **Venda por fora das lojas:** site próprio (compra do kit e assinatura via gateway de pagamento, ~4–5% por cobrança, tarifas não conferidas) + **servidor próprio** (dados dos clientes, controle de assinatura, chamadas à IA). App instalado pelo site (PWA ou APK).
- **iPhone fica de fora por ora:** Safari não tem Web Bluetooth e iOS só instala pela App Store (exceto UE).
- Pendências do produto: LGPD (termos e consentimento), hospedagem, perfis de veículo genéricos no firmware (não prender ao Renegade).

### Base de veículos e cadastro inicial (decidido em 25/12/2026)
- **O app já vem com a base de veículos carregada.** Cadastro na primeira abertura: marca → modelo → ano → motor/câmbio → km atual → última troca de óleo (data e km; "não sei" sugere trocar logo). Atalho possível: ler o **VIN pelo OBD** (modo 09) e sugerir o carro — funciona em muitos carros, não em todos; o cadastro manual continua.
- **Duas camadas:**
  1. **Dados estruturados** por modelo/ano/motor: intervalos de manutenção (óleo, filtros, arrefecimento, câmbio, correia), especificação de óleo e fluidos, pressão dos pneus, faixa normal de temperatura, defeitos conhecidos (com fonte). **Usados pelo código** → lembretes e avisos funcionam sem IA e sem internet.
  2. **Texto de manual** para a IA explicar (busca/RAG, só o trecho relevante).
- **Lembrete de troca de óleo:** o OBD não informa a vida do óleo (nem o hodômetro em todo carro) → o app soma os km pela velocidade do OBD a partir da última troca informada e compara com km/tempo do intervalo, o que vencer primeiro.
- **Uso normal × severo:** com os dados das viagens (trajetos curtos, trânsito), o app escolhe sozinho o cronograma certo do manual — diferencial.
- **Dois perfis de tela:** **Simples** (linguagem do dia a dia: "Tudo certo", "Troca de óleo chegando — faltam 350 km ou 12 dias", "Motor esquentando — encoste") para quem não entende de carro, e **Completo** (dados técnicos). Simulação em tamanho real: claude.ai/artifact/EQnRMsPXLBYbAWxdrLZYkF (privado do usuário).
- **Riscos:** manuais das montadoras têm **direitos autorais** → extrair fatos e escrever explicações próprias, sem distribuir PDFs/texto copiado; **confirmar com advogado** antes de vender. Dado errado pode causar dano → registrar a fonte de cada dado e mostrar "confirme no manual do seu carro". Escala: começar pelos modelos mais vendidos no Brasil + Renegade, com **perfil genérico** (OBD padrão + prazos digitados) para os demais.

### Ordem de trabalho
1. Firmware (na Guition): primeira tela + toque → SD e persistência → OBD com mock → BLE com o Vgate e com o celular → carro parado com log bruto.
2. App: receber, guardar e mostrar as viagens.
3. IA: desenhar camadas, armazenamento e prompts (por último, porque depende do formato real dos dados).

---------------------------------------------------------------------------

## 1. O que é

Um painel pequeno, vertical, preso na **saída de ar do lado esquerdo do motorista** (por um suporte de celular simples de grampo), que funciona como **computador de bordo**: monitora o carro por OBD (leitor ELM327 Bluetooth), avisa quando as leituras parecerem ruins e ajuda a cuidar do carro (manutenção, histórico de viagens). Foco em **dados complementares ao painel original** (não quer RPM nem tensão de bateria como tela principal, porque já vê no carro) e em **defeitos recorrentes do modelo** (arrefecimento primeiro: já trocou válvula termostática e tampa do reservatório; mistura/correções de combustível; câmbio automático).

- Carro: **Jeep Renegade Sport AT 2018**, flex (multimídia ADAK Android 14 vertical, onde o Car Scanner já funciona; ideia futura: espelhar o painel nela).
- Decisão firme: o ELM327 será **dedicado ao painel** (não vai dividir com o Car Scanner).
- Alimentação: tomada auxiliar 12 V → adaptador USB → cabo USB-C direto no ESP32. A tomada corta com a ignição desligada e o **start-stop reinicia o ESP32**: o firmware precisa dar boot rápido e persistir os dados (ver §7).
- Fiação já montada na protoboard: tela, dial, MPU6050, DS3231, microSD. **LED e buzzer ficam para depois** (decisão do usuário em 28/10: programar sem buzzer e sem LED por enquanto).

## 2. Quem é o usuário e como ele quer trabalhar

Astrofotógrafo brasileiro, faz hardware/firmware como hobby. **Não tem como instalar ferramentas no Mac do trabalho** (por isso o fluxo antigo: GitHub Actions compila, esptool-js grava pelo navegador). Usava o Google Antigravity; **desde 10/12/2026 trabalha só com o Claude Code** (ver §0).

Regras de colaboração (ele pediu explicitamente):
- Respostas **diretas e técnicas**, sem resumir demais; código **cirúrgico** (só o trecho relevante), a menos que ele peça o arquivo.
- **Decidir primeiro, escrever o prompt/código depois.** Aprovações em **partes pequenas**, uma etapa por vez, na ordem; poucos assuntos por mensagem (muitos de uma vez atrapalha).
- Prompts para agentes de código: **completos, prontos para colar** (nunca "adicione esta linha"), **enxutos**: sem testes longos, sem relatório extenso (as implementações estavam demorando demais); ele roda e julga sozinho.
- **Não perguntar de novo o que já foi decidido.** Antes de propor, olhe esta pasta e o histórico.
- **Só afirmar o que foi verificado.** Se uma medida/PID/comportamento é suposição, diga que é suposição.
- Peça **uma medida por vez** quando precisar de medida física (ele mede com paquímetro e manda foto); só avança quando você disser que a peça está "completa".
- Imprime só em **PLA**, **Ender 3 V2** (Bowden), fatiador **Cura**; quer **o mínimo de suportes possível, de preferência nenhum**; tem **hot inserts de latão** (ver §6).

## 3. Estado atual (10/12/2026; para o hardware novo, ver §0 "Hardware do protótipo") — o que está pronto e o que NÃO sei

| Item | Estado |
|---|---|
| Telas desenhadas (20 layouts H/V) | Pronto (fonte em `docs/telas_layout/fontes_canvas/`) |
| Firmware etapa 1 (telas + dial + botões + alertas, dados simulados) | Pronto e compilando (zip entregue; `firmware/`) |
| Firmware etapa 2A (RTC, MPU, SD, persistência, buzzer/LED desligados) | **Prompt entregue em 28/10. Não sei se foi executado.** Veja o repositório local do usuário (Antigravity/GitHub) antes de refazer. |
| Etapas 2B/2C (OBD) | Não iniciadas |
| Gravação no ESP32 pelo navegador | **Bloqueada em 20/10**: o ESPTool web mostrou "Nenhum dispositivo compatível encontrado" e o Relatório do Sistema do Mac não listou o ESP32 no USB → quase certamente **cabo USB só de carga**. Não sei se foi resolvido. |
| Case v5 (espelhado, sem suporte, furos p/ hot insert) | Modelo pronto e conferido (`case/stl/`). **Não sei se o v5 foi impresso.** O v4 foi impresso e saiu espelhado (ver §6). |
| Suporte de saída de ar | Não modelado (aguardando foto/medida da garra) |

A pasta de trabalho do usuário no PC (Antigravity / repositório GitHub) pode estar **mais nova** que esta. Pergunte onde ela está e use-a como fonte da verdade para o firmware se existir.

## 4. Hardware

| Módulo | Detalhe |
|---|---|
| MCU | ESP32-DevKitC V4, WROOM-32D, 4 MB. USB-C no ESP32 (CP2102). **Sem furos de fixação.** |
| Tela | Módulo 2.4" **ST7789 320×240** + encoder **EC11** (dial com clique) + botão quadrado **K0**. Pinos do módulo (faixa no topo): GND VCC SCL SDA RES DC CS BLK A B PUSH K0. Visto de frente com a faixa de pinos em cima: **K0 à esquerda, dial à direita**. |
| OBD | ELM327 Bluetooth clássico (BluetoothSerial do ESP32, sem fio extra). |
| MPU6050 | GY-521, I²C **0x69** (AD0 em 3V3), barramento Wire (SDA16/SCL17). |
| DS3231 | ZS-042 (CR2032 não recarregável → **tirar o diodo de carga**, faixa vermelha perto do SCL), I²C 0x68, barramento próprio Wire1 (SDA15/SCL0). |
| microSD | Módulo SPI no HSPI próprio (SCK14, MOSI2, MISO19, CS27). Confira se o módulo é 5 V com regulador/conversor ou só 3V3. |
| Buzzer | Ativo, via PN2222 (GPIO13 → 1 kΩ → base; coletor no (−) do buzzer; (+) em 5 V). **Ainda não ligado.** |
| LED | Vermelho + 330 Ω no GPIO12 (catodo no GND). **Ainda não ligado.** |
| Outros que ele tem | AHT20+BMP280 (não usado ainda), kit básico (LEDs, resistores, capacitores, botões), protoboard só para distribuir energia. |

### Mapa de pinos (FIXO — não mudar; a fiação está pronta)
| Função | GPIO |
|---|---|
| TFT SCLK / MOSI / RES / DC / CS / BLK | 18 / 23 / 22 / 21 / 5 / 4 (definidos no `platformio.ini`) |
| Dial A / B / PUSH | 32 / 33 / 25 |
| K0 | 26 |
| MPU6050 SDA / SCL | 16 / 17 |
| DS3231 SDA / SCL (Wire1) | 15 / 0 |
| microSD SCK / MOSI / MISO / CS | 14 / 2 / 19 / 27 |
| Buzzer | 13 |
| LED vermelho | 12 |

Regras de boot (GPIO 0, 2, 12, 15 são pinos de strapping): GPIO12 só com LED+resistor ao GND (nunca pull-up); GPIO0 e GPIO15 ficam em alto pelos pull-ups do módulo DS3231 (partida normal; se a gravação falhar, desligue o fio do GPIO0); GPIO2 é o MOSI do SD, sem problema. Detalhes em `firmware/MAPA_DE_PINOS.md`.

## 5. Medidas reais (paquímetro) — as fotos estão em `docs/fotos_medicao_paquimetro/`

Todas em mm. O gerador do case (`case/gen_case.py`) é a fonte da verdade desses números (bloco "medidas reais" no topo).
- **Módulo da tela:** PCB 43,5 × 90,4 × 1,5; vidro 42,2 × 59,1 × 3,8; área que acende 40 × 52,1; 4 furos Ø3,2 (37 entre furos na largura, 84 no comprimento; 3,4 do topo e 3,0 da base). Dial: Ø14,1 do botão, topo a 23,3 acima da PCB. K0: tampa Ø5,8, topo a 11,9. Dial e K0 estão **na face da frente**, altos (corpo 6,5 e 7,3).
- **ESP32:** PCB 55,5 × 27,8 × 1,6; lata com antena 24,4; conector USB-C a ~2,8; barras de pinos laterais.
- **MPU6050:** 19,8 × 15,6, furos Ø3,0 a 0,9 das laterais, nos cantos.
- **DS3231 ZS-042:** 38,5 × 21,3, furos Ø2,3.
- **microSD:** 17,8 × 18; cartão entra pela borda oposta à dos pinos; rente à borda.
- **Plugs Dupont:** ~14 mm no plano nos módulos e 16,5 mm no verso do ESP32. **Eles é que definem o tamanho do case** (soldar os fios cortaria ~11 mm de profundidade, mas ele prefere os plugs).
- **Buzzer e LED: valores TÍPICOS do kit (Ø12 × 9,5 e 5 mm); ele ainda não mediu os reais.**

## 6. Case 3D (pasta `case/`)

### Peças
Três peças: **corpo** (casca frontal com janela da tela), **tampa** (com pedestal do ESP32, pilares do DS3231/MPU, gancho do microSD) e **placa de pressão do ESP32** (2 parafusos, simétrica, serve em qualquer versão).
Tamanho externo (v5): **50,5 × 112,9 × 38,7 mm** (sem o botão do dial, que sai ~17 mm da frente porque a frente é plana).

### Sistema de coordenadas e a LIÇÃO DO ESPELHAMENTO (importante)
Eixos do gerador: X, Y para cima (faixa de pinos da tela = topo), **Z da frente do motorista (z=0) para trás**. Esse sistema é destro: **olhando a frente do case, o +X do STL aparece à ESQUERDA.** O v3 e o v4 foram modelados com "X para a direita visto de frente" e saíram **espelhados** (dial à esquerda, K0 à direita; confirmado na foto do v4 impresso, `docs/fotos_impressao/`). O v5 corrige espelhando tudo (`_mx` ao final de cada `build_*`) e o renderizador (`case/tools/render.py`) usa `right = −X`. **Nunca confie em preview com right=+X.**

### Histórico das versões
- v1/v2: dimensões supostas (descartadas).
- v3: medidas reais, painel de comandos com degrau de 4 mm (precisava de suporte: a frente flutuava 4 mm acima da mesa) — `case/stl/historico/`.
- v4: frente plana (PAD=0), calços 45°, aberturas com topo chanfrado, SD com ledge no corpo + gancho na tampa, LED movido para o lado esquerdo — **sem suportes**, mas espelhado por engano.
- **v5 (atual):** v4 espelhado + furos para hot insert.

### Decisões de projeto (já aprovadas)
- Vertical fixo, estilo painel técnico, frente lisa (sem viseira), PLA only, janela da tela com chanfro de 1 mm, molduras/anéis gravados 0,5 mm.
- Frente **plana** (sem degrau): K0 passa por bolso quadrado de 12,8, dial por furo Ø17,5; o corpo do K0 fica ~0,9 mm saliente. (Se quiser o degrau de volta: `PAD = 4.0`, mas aí o corpo exige suporte.)
- ESP32 sem furos: apoiado em trilhos entre as barras de pinos, com dente de batente, abertura USB-C na parede de baixo alinhada ao conector, preso pela placa de pressão com um boss que toca a lata do módulo.
- DS3231 com a bateria voltada para a tampa, em pilares de 6 mm. MPU6050 em 3 apoios (plano e nivelado; 2 parafusos + apoio central). microSD: ledge a 45° na parede do corpo + gancho fino na tampa (sem parafuso, porque não sei a posição dos furos do módulo; usar ponto de cola quente ou espuma). Buzzer: tubo na parede direita com bolso octogonal e calço de 46°, 7 furos Ø1,6 de som. LED: furo Ø5,2 com tubo-suporte, lado esquerdo.
- Reserva para capacitor de 470–1000 µF (opcional) por causa do start-stop.
- **Hot inserts:** M? × **Ø3,5 × 4,6 mm** (a rosca, M2 ou M2.5, ele ainda não sabe: **os furos passantes foram feitos Ø2,9 para servir nos dois**). Usados em **6 pontos**: 4 da tampa (bosses Ø7 no corpo) e 2 da placa do ESP32 (postes da tampa). Furo do insert Ø3,2 × 5,6 de fundo + alívio Ø2,4. Instalar com ferro a 200–210 °C, reto e devagar. **Display, DS3231 e MPU continuam com parafuso direto no plástico** (pilares curtos/finos demais para insert de 4,6). Parafuso recomendado: M2/M2.5 × 6 mm.

### Como regerar e conferir (precisa de `pip install trimesh manifold3d shapely numpy pillow networkx scipy`)
```
cd case
python3 gen_case.py                      # gera stl/s30_case_v5_{corpo,tampa,placa_esp32}.stl (watertight, imprime o tamanho externo)
python3 tools/check_interferencia.py     # colisão envelopes×peças: tem que dar "nenhuma"; lista contatos <0,3 mm (só os intencionais devem aparecer)
python3 tools/overhang.py                # overhangs >~42° por peça na orientação de impressão (v5: só sulcos de 0,5 mm, furos de até 10 mm e chanfros de 45°)
python3 tools/preview.py                 # previews/prev_frente.png e prev_dentro.png (~20 s)
```
O gerador usa `manifold3d` (CSG) + `trimesh` (STL). Os scripts de conferência originais se perderam numa troca de ambiente; os de `tools/` foram **reescritos** (mesma lógica) e o `gen_case.py` foi **reconstruído e verificado**: volumes e limites idênticos aos STL v5 que o usuário recebeu.

### Impressão (Ender 3 V2, PLA, Cura) — perfil recomendado
Corpo com a **frente na mesa**; tampa com a **face externa na mesa** (de cabeça para baixo em relação ao STL); placa deitada. **Sem suporte e sem brim** (skirt de 1 volta).
Camada 0,2 (tampa pode 0,24); linha 0,4; paredes **4**; topo/base 4; preenchimento gyroid 15–20%; bico 205 °C (1ª camada 210), mesa 60 °C; ventoinha 0% na 1ª camada e 100% a partir da 3ª; retração 5 mm @ 40 mm/s, sem Z-hop; velocidade 60 mm/s (parede externa 40, interna 60, preenchimento 70, topo/base 40, 1ª camada 20, deslocamento 120); "Initial Layer Horizontal Expansion" −0,1 mm (pé de elefante); seam "Sharpest Corner"; "Avoid Printed Parts When Traveling". Estimativa: corpo 4–6 h, tampa 2–3 h. A chanfradura frontal de 1,6 mm é exatamente 45° (limite). Se a frente ficar com linhas, baixe a parede externa para 30 mm/s.
**PLA amolece ~55–60 °C:** painel ao sol pode passar disso; se deformar, reimprimir em PETG/ASA.

### Pendências do case
1. Confirmar se o **v5** foi impresso e como encaixou (modelo é de folga 0,5 mm; ajustável em `CLR` no gerador). Oferta aberta: peça de teste de folga (canto com USB-C e microSD) antes de reimprimir tudo.
2. **Suporte da saída de ar:** pedir foto/abertura da garra em mm e adicionar o rasgo de encaixe no case.
3. Medir **buzzer e LED reais**; medir o plug do cabo **USB-C** (a abertura é 14 × 8 com cantos chanfrados).
4. Posição dos furos do módulo **microSD** (se houver, trocar cola por parafuso).
5. Confirmar a rosca dos inserts (M2 ou M2.5) ao comprar parafusos.
6. Se o buzzer virar ruído demais ou os 7 furinhos saírem fechados, passar broca de 1,5 mm.

## 7. Firmware (pasta `firmware/`)

### Stack e build
PlatformIO (`platform = espressif32@6.9.0`, `board = esp32dev`, framework Arduino) + **TFT_eSPI 2.5.43** configurada por `build_flags` (sem editar a biblioteca). Se as cores saírem invertidas, descomentar `-DTFT_INVERSION_ON=1`; se R/B trocados, `-DTFT_RGB_ORDER=TFT_BGR`.
- **Sem instalar nada (fluxo do Mac do trabalho):** repositório GitHub `Mecanic-Assist`; `.github/workflows/build.yml` (na RAIZ do repositório, roda em `firmware/`) compila e gera `s30dash-completo.bin` (artefato); depois gravar com **esptool-js** (`espressif.github.io/esptool-js`) no endereço **0x0**. Ver `firmware/LEIA-ME.md`.
- **Em casa:** `pio run` / `pio run -t upload` pelo Claude Code.
- Cabo USB **precisa ser de dados**.

### Arquitetura (etapa 1)
Headers em `include/` com `namespace` e funções `static` (sem classes): `pins.h` (pinos), `theme.h` (cores RGB565 do tema escuro: ciano #19C3E6, verde #3DDC84, âmbar #FFB020, vermelho #FF4D4D…), `data.h` (struct `Data` + `Sim` com dados simulados), `alerts.h` (níveis OK/AVISO/ALERTA), `input.h` (dial por interrupção com tabela de estados, 4 passos = 1 clique; botões com debounce, curto <700 ms, longo ≥700 ms), `ui.h` (≈600 linhas, desenho de todas as telas, retrato/paisagem). `src/main.cpp` ≈60 linhas (loop: Sim → Alerts → Input → UI).
Fontes internas do TFT_eSPI **não têm acento**: `UI::A()` dobra UTF-8 para ASCII (a etapa futura troca por fontes próprias com acento, estilo **Oxanium** (números) e **Barlow Condensed** (rótulos)).

### Telas (enum `Screen`) e controles
Giro do dial (`N_ROT = 6`): **ARREF** (arrefecimento e câmbio: líquido do motor em °C com barra 60–120, zona normal habitual 90–96, óleo do câmbio e máx. da viagem), **CONSUMO**, **MISTURA** (correção curta/longa de combustível, etanol no tanque), **MOTOR**, **VIAGEM** (tempo, distância, consumo médio, combustível usado), **MANUT** (manutenção). Mais **RESUMO** (ao ligar: leitor OBD, códigos de falha, lembrete, última viagem) e **CODIGOS** (oficina).
- Girar o dial: troca de tela. **Clique:** ação da tela (Viagem zera; Manutenção troca o item; Códigos apaga; Resumo vai para Arrefecimento); com alerta ativo, o 1º clique **silencia** (aviso 5 min, alerta 2 min).
- Segurar o clique na Manutenção: marcar como feito.
- **K0** clique: alterna horizontal ↔ vertical (salvo em Preferences). **K0 segurar 0,7 s:** abre/fecha a Oficina (códigos).
- Layouts de referência (imagens em `docs/telas_layout/` e fonte editável em `docs/telas_layout/fontes_canvas/*.dc.html` + `canvas.json`): 20 telas (10 horizontais 320×240 e 10 verticais 240×320), incluindo "Atenção · aviso amarelo" (faixa âmbar "Motor mais quente que o habitual") e "Alerta · tela cheia" (vermelho). Os `.dc.html` são fontes do artefato de design "Layouts do painel OBD" do Claude (precisam do runtime desse artefato para abrir; as capturas servem de referência visual). O artefato original: claude.ai/artifact/U8E9hU1Fh3gTDzs8t6Xhmz (privado do usuário).
- Manutenção (conteúdo mostrado): reservatório (olhar) a cada 7 dias; líquido de arrefecimento 24 meses (manual); óleo e filtro 12.000 km ou 12 meses; fluido do câmbio a confirmar no manual. **Prazos seguem o manual do Renegade**; os de exemplo são ponto de partida.

### Alertas (etapa 1, `alerts.h`) — limites INICIAIS (ajustar com manual/uso real)
Líquido: **aviso ≥105 °C (volta <103)**, **alerta ≥110 °C (volta <108)**. Aviso: um bipe curto ao entrar e a cada 2 min; alerta: 3 bipes a cada 2,4 s; LED: aviso pisca lento, alerta pisca rápido, alerta silenciado = aceso fixo. **Hoje a saída física de buzzer/LED está prevista para ficar DESLIGADA** (`ENABLE_BUZZER_LED 0` na etapa 2A); o visual de alerta na tela continua.
A temperatura simulada (`Sim`) sobe sozinha num ciclo de 150 s (aviso a 105, alerta a 110).

### Plano por etapas (decidido com o usuário)
- **2A (bancada, sem carro):** RTC DS3231, MPU6050 (0x69), microSD (CSV por viagem em `/trips/AAAAMMDD_HHMMSS.csv`, 1 linha/2 s, `flush` a cada 10 s), persistência em Preferences a cada 30 s com **restauração da viagem se o reinício foi há <3 min** (start-stop), buzzer/LED desligados. Prompt pronto: `firmware/prompts/ETAPA2A_relogio_imu_sd_persistencia.md`. Linhas esperadas na Serial: `[RTC] ok …`, `[IMU] ok`, `[SD] ok /trips/…`, `[PERSIST] viagem restaurada|nova`.
- **2B (bancada):** camada OBD com **respostas ELM327 falsas** (`OBD_MOCK`), parser tolerante, reconexão com espera crescente (2/5/10/30 s), task FreeRTOS no core 0 (UI no core 1), `SIM_MODE` e `OBD_LOG_RAW` em `config.h`. Adicionar `board_build.partitions = huge_app.csv` (Bluetooth clássico estoura a partição padrão).
- **2C (carro parado, ignição ligada, sem dirigir):** Bluetooth real; `OBD_LOG_RAW=1`; o usuário manda o log para ajustar PIDs suportados, ATF, limites, consumo.
- **Depois:** buzzer e LED, Wi-Fi (histórico de viagens), fontes com acento, espelhar na multimídia ADAK, AHT20+BMP280, comando de calibração do MPU pela UI.
- O prompt grande antigo (`firmware/prompts/ETAPA2_prompt_grande_SUBSTITUIDO.md`) cobre tudo de uma vez e pede relatório longo: **substituído** por prompts curtos por etapa.

### OBD — PIDs e fórmulas (suposição até testar no carro)
Consultar 0100/0120/0140 no início e só pedir PIDs suportados. 0105 líquido (A−40, ~1 s); 010C RPM ((256A+B)/4, só para detectar motor ligado; **não exibir**); 010D velocidade (A); 010B MAP (A kPa); 010E avanço (A/2−64); 0104 carga (A·100/255); 0111 borboleta (A·100/255); 0106/0107 STFT/LTFT ((A−128)·100/128); 0110 MAF ((256A+B)/100 g/s); 010F IAT (A−40); 0152 etanol % (A·100/255); 0142 tensão do módulo ((256A+B)/1000); 0101 (A&0x7F = nº de DTC, bit7 = MIL). Modo 03 lê DTC, modo 04 apaga (só com confirmação na tela de códigos).
Init do ELM: `ATZ, ATE0, ATL0, ATS0, ATH0, ATSP0`. Timeout por comando 400 ms, até 2 tentativas, nunca travar a task. Clones baratos de ELM327 são instáveis.
Consumo: com MAF, `L/h = MAF·3600/(AFR·dens)` com `AFR = 14,7 − 5,7·E/100` e `dens = 745 + 44·E/100` g/L (E = etanol %); sem MAF, estimar por velocidade-densidade (MAP, IAT, RPM, rendimento volumétrico ~0,85, cilindrada em `config.h`, padrão 1,8 L **a confirmar**) e marcar como estimativa. `km/L inst = vel/lph` (só se vel > 3 km/h); média = `tripKm/tripL`.
**Temperatura do câmbio (ATF):** comando proprietário (modo 22) **desconhecido**. Deixar `OBD_ATF_CMD` vazio → `atf = NAN` → tela mostra "--". Não inventar PID. (Possível fonte: capturar o comando com o Car Scanner.)
Dado que o carro não responde = **NAN** e a UI mostra "--".

### Boot e queda de energia
Primeira tela em <1,5 s (desenhar antes de iniciar módulos); hardware ausente nunca trava o boot; timeout em todo I²C/SPI; sem `delay()` no loop; sem `String` em laço quente. Fim de viagem = motor desligado por >3 min (motor ligado = RPM > 300).

### Gravação pelo navegador (histórico do problema de 20/10)
`docs/gravacao_esp32/`: o ESPTool web abriu o diálogo de porta serial e mostrou "Nenhum dispositivo compatível encontrado"; o Relatório do Sistema do iMac (USB) não listou o ESP32 (só teclado, mouse, câmera, Bluetooth e um HD). Causa provável: cabo só de carga. Testar com cabo de dados; se ainda falhar, GPIO0 não pode estar em nível baixo (desligar o fio do SCL do DS3231).

## 8. Mapa dos arquivos deste pacote

```
CLAUDE.md                          ← este documento
firmware/                          ← estado da etapa 1 (do zip entregue)
  platformio.ini  src/main.cpp  include/{pins,theme,data,alerts,input,ui}.h
  MAPA_DE_PINOS.md  LEIA-ME.md
.github/workflows/build.yml        ← CI: compila firmware/ e gera s30dash-completo.bin
  prompts/ETAPA2A_…md              ← prompt pronto da etapa 2A
  prompts/ETAPA2_prompt_grande_SUBSTITUIDO.md
  historico/                       ← main.cpp e platformio.ini do primeiro teste (tela + dial)
case/
  gen_case.py                      ← GERADOR paramétrico (v5) — fonte da verdade do case
  stl/s30_case_v5_{corpo,tampa,placa_esp32}.stl   ← entregues ao usuário (28/10)
  stl/historico/                   ← v3 (com degrau), v4 (sem espelhar) e gen_case_v3 original
  tools/{check_interferencia,overhang,render,preview}.py
  previews/                        ← renders (v3, v4 ERRADO espelhado, v5)
docs/
  referencias_modulos/             ← fotos/datasheets de produto (TFT, ESP32 pinout/dimensões, MPU6050, DS3231, microSD, AHT20+BMP280, kit, multimídia ADAK)
  telas_layout/                    ← capturas das telas + fontes_canvas/ (20 .dc.html + canvas.json)
  fotos_medicao_paquimetro/        ← fotos de 21/10 com as medidas (nomes = data/hora)
  fotos_impressao/                 ← v4 impresso vs módulo; caixa de hot inserts (28/10)
  gravacao_esp32/                  ← telas do problema de gravação (20/10)
```

**Fora do pacote de propósito:** `Documento_ATPV-e.pdf` (documento do veículo, com dados pessoais — não coloque no repositório). **Não existem mais:** a conversa original em si (use este documento) e o contêiner de trabalho do chat (os scripts foram reconstruídos).

## 9. Próximos passos sugeridos (um por vez, nesta ordem) — revisto em 25/12/2026
1. Quando as peças chegarem: testar o Vgate com o **nRF Connect** (aparece como BLE?) e a **USB do console** (carrega com o carro ligado e corta ao desligar?).
2. Ligar a **Guition** e mostrar a primeira tela com toque (descobrir biblioteca/pinagem pelo material do fabricante).
3. Adaptar os layouts para 480×320 com navegação por toque; depois SD, persistência e OBD com mock.
4. BLE: painel ↔ Vgate e painel ↔ celular.
5. Teste no carro parado com log bruto; depois app (receber, guardar, mostrar viagens); depois IA.
6. O case 3D e o suporte da saída de ar ficam suspensos (a Guition já tem case); falta só o suporte para prender a Guition na saída de ar.
