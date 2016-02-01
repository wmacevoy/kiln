#include <Arduino.h>
#include <stdint.h>

const uint8_t LED_PIN = 13;
const uint8_t POT_PIN = 0; // A0

const uint8_t ADC_BITS = 10;
const uint8_t DITHER_BITS = 7;

uint16_t step = 0;

uint8_t dither(uint16_t level, uint16_t step)
{
  uint16_t pets=0;
  for (uint8_t i=0; i<DITHER_BITS; ++i) {
    pets = (pets << 1) | (step&1);
    step = (step >> 1);
  }
  return level < pets;
}

void setup()
{
  pinMode(LED_PIN,OUTPUT);
}

void loop()
{
  uint16_t value=analogRead(POT_PIN);
  if (DITHER_BITS > ADC_BITS) {
    value <<= (DITHER_BITS-ADC_BITS);
  } else if (DITHER_BITS < ADC_BITS) {
    value >>= (ADC_BITS-DITHER_BITS);
  }
  uint8_t on = dither(value,step);
  digitalWrite(LED_PIN,on);
  ++step;
}
