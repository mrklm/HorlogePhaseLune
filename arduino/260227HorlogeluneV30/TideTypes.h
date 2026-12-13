#pragma once
#include <Arduino.h>

// Type d'événement de marée (utilisé partout)
struct TideEvent {
  uint16_t year;
  uint8_t  month, day, hour, minute;
  char     type;    // 'H' ou 'L'
  float    height;
  int      coef;
  bool     valid;
};