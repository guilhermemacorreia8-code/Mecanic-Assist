# S30 Dash - mapa de pinos (ESP32-DevKitC V4, WROOM-32D)

Alimentacao: carregador do carro 5 V -> USB-C do ESP32. Tudo que e 3,3 V sai do pino 3V3 da placa. GND comum em tudo.

| Modulo | Pino do modulo | GPIO ESP32 | Obs. |
|---|---|---|---|
| Tela ST7789 | SCL | 18 | SPI SCLK (compartilhado com o microSD) |
| | SDA | 23 | SPI MOSI (compartilhado com o microSD) |
| | RES | 22 | |
| | DC | 21 | |
| | CS | 5 | |
| | BLK | 4 | backlight |
| | VCC / GND | 3V3 / GND | |
| Dial EC11 | A | 32 | INPUT_PULLUP |
| | B | 33 | INPUT_PULLUP |
| | PUSH | 25 | clique do dial |
| | K0 | 26 | botao quadrado |
| I2C 1 - MPU6050 | SDA | 16 | AD0 em 3V3 = 0x69 |
| | SCL | 17 | |
| I2C 2 - DS3231 | SDA | 15 | barramento separado (Wire1), so na fase de testes |
| | SCL | 0 | nao puxar para GND na partida; se a gravacao falhar, desligue este fio |
| microSD (barramento proprio) | SCK | 14 | HSPI, nao divide pino com a tela |
| | MOSI | 2 | |
| | MISO | 19 | |
| | CS | 27 | |
| | VCC / GND | 5 V (modulo com regulador e conversor de nivel) ou 3V3 (modulo so 3,3 V) | conferir o modulo antes de ligar |
| Buzzer ativo | + via PN2222 | 13 | GPIO13 -> 1 kOhm -> base; emissor GND; coletor no (-) do buzzer; (+) do buzzer em 5 V |
| LED vermelho | + (via 330 ohm) | 12 | catodo no GND; so vermelho (amarelo foi abandonado para liberar pinos) |

Pinos de boot em uso (GPIO 0, 2, 12, 15), com as regras:
- GPIO 12: so o LED (resistor para o GND = nivel baixo na partida, correto). NUNCA ligar um modulo com pull-up nele: impede o boot.
- GPIO 0 e 15: SCL/SDA do DS3231; os pull-ups do modulo deixam em nivel alto, que e a partida normal.
- GPIO 2: MOSI do microSD; sem problema na partida.
Bluetooth do ELM327 e interno do ESP32 (sem fio extra).
