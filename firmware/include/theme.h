#pragma once
#include <Arduino.h>
#define RGB565(r,g,b) ((uint16_t)((((r)&0xF8)<<8)|(((g)&0xFC)<<3)|((b)>>3)))

static const uint16_t C_BG    = RGB565(5,7,10);
static const uint16_t C_CARD  = RGB565(15,20,25);
static const uint16_t C_LINE  = RGB565(30,42,51);
static const uint16_t C_TEXT  = RGB565(242,245,247);
static const uint16_t C_MUTED = RGB565(143,160,173);
static const uint16_t C_CYAN  = RGB565(25,195,230);
static const uint16_t C_GREEN = RGB565(61,220,132);
static const uint16_t C_AMBER = RGB565(255,176,32);
static const uint16_t C_RED   = RGB565(255,77,77);
static const uint16_t C_DOT   = RGB565(43,58,69);
static const uint16_t C_REDBG = RGB565(43,7,11);
static const uint16_t C_INK   = RGB565(26,18,3);
// zonas da barra de temperatura (versoes mais escuras)
static const uint16_t C_BLUEZ  = RGB565(16,110,131);
static const uint16_t C_GREENZ = RGB565(50,177,108);
static const uint16_t C_REDZ   = RGB565(205,63,64);
