#include "modulation.h"
#include <stdio.h>
#include <math.h>

#define NBITS (sizeof(bits) / sizeof(bits[0]))

int main(void)
{

  const uint8_t bits[] = {0, 2, 0, 1, 1, 0, 1, 0};
  const size_t nbits = sizeof(bits) / sizeof(bits[0]);
  
  float complex symbols[NBITS];

  int ret = bpsk_modulate(bits, nbits, symbols);  
  if (ret != 0) {
    printf("bpsk_modulate failed with error code: %d\n", ret);
    return ret;
  }
  for (size_t i = 0; i < nbits; i++)
  {
    printf("Bit %d -> Symbol: %f + %fi\n", bits[i], crealf(symbols[i]), cimagf(symbols[i]));
  }
  return 0;
}
