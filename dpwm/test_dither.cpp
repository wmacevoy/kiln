#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

const uint8_t LED_PIN = 13;
const uint8_t POT_PIN = 0; // A0

const uint8_t ADC_BITS = 10;
const uint16_t ADC_MAX = (1<<ADC_BITS)-1;
const uint8_t DITHER_BITS = 10;
const uint8_t PWM_PERIOD = 1;

uint16_t step = 0;

uint16_t dither(uint16_t step)
{
  uint16_t pets=0;
  for (uint8_t i=0; i<DITHER_BITS; ++i) {
    pets = (pets << 1) | (step&1);
    step = (step >> 1);
  }
  return pets;
}


int main()
{
  double errmax=0;
  double pmax=0;
  double qmax=0;

  for (uint32_t fixed = 0; fixed <= 0x10000; fixed += 0x100) {
    uint32_t duty=10*(PWM_PERIOD*fixed);
    uint32_t duty0=duty >> 16;
    uint32_t duty1=(((duty&0xFFFF) << DITHER_BITS) >> 16);
    uint32_t steps = (1<<DITHER_BITS)*PWM_PERIOD;
    uint32_t sum=0;
    for (uint32_t step = 0; step < steps; ++step) {
      duty=duty0+(duty1>dither(step));
      uint8_t on = (step % PWM_PERIOD) < duty;
      sum += on;
    }
    double p=double(fixed)/double(0x10000);
    double q=double(sum)/double(steps);
    double err=fabs(p-q);
    if (err > errmax) {
      errmax=err;
      pmax=p;
      qmax=q;
    }
  }
  printf("errmax=%lg, pmax=%lg, qmax=%lg\n",errmax,pmax,qmax);
}
