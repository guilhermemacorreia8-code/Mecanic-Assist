#pragma once
// Tela ST7789 (VSPI) -> definida no platformio.ini:
//   SCL(SCLK)=18  SDA(MOSI)=23  RES=22  DC=21  CS=5  BLK=4
#define PIN_ENC_A     32   // dial A
#define PIN_ENC_B     33   // dial B
#define PIN_ENC_PUSH  25   // clique do dial
#define PIN_K0        26   // botao quadrado

// Etapas seguintes (ainda nao usados no firmware):
#define PIN_I2C_SDA   16   // barramento 1 (Wire):  MPU6050 (0x69)
#define PIN_I2C_SCL   17
#define PIN_I2C2_SDA  15   // barramento 2 (Wire1): DS3231 (0x68) - pino proprio na fase de testes
#define PIN_I2C2_SCL   0   // GPIO0/15 sao de boot, mas com pull-up (modulo) ficam em nivel alto = boot normal
// microSD no barramento SPI proprio (HSPI), sem dividir pinos com a tela:
#define PIN_SD_SCK    14
#define PIN_SD_MOSI    2
#define PIN_SD_MISO   19
#define PIN_SD_CS     27

#define PIN_BUZZER    13   // buzzer ativo via PN2222 (base com 1k)
#define PIN_LED_R     12   // LED vermelho de alerta, 330 ohm para o GND (GPIO12 precisa ficar em nivel baixo na partida: LED+resistor ao GND e seguro)
