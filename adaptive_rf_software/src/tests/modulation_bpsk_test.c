#include "modulation.h"
#include <stdio.h>
#include <math.h>

int main(void)
{

  float complex x = mod_map(MOD_BPSK, 0);
  float complex y = mod_map(MOD_BPSK, 1);
  
  printf ("----------- BPSK -----------\n\n");
  printf ("symbol 0 -> %f %f \n", crealf(x), cimagf(x));
  printf ("symbol 1 -> %f %f \n\n", crealf(y), cimagf(y));

  float complex z = mod_map(MOD_QPSK, 0);
  float complex a = mod_map(MOD_QPSK, 1);
  float complex b = mod_map(MOD_QPSK, 2);
  float complex c = mod_map(MOD_QPSK, 3);
 
  printf ("----------- QPSK -----------\n\n");
  printf ("symbol 0 -> %f %f \n", crealf(z), cimagf(z));
  printf ("symbol 1 -> %f %f \n", crealf(a), cimagf(a));
  printf ("symbol 2 -> %f %f \n", crealf(b), cimagf(b));
  printf ("symbol 3 -> %f %f \n\n", crealf(c), cimagf(c));

  printf ("----------- QAM16 -----------\n\n");
  for (int i = 0; i < 16; i++) {
    float complex qam16_symbol = mod_map(MOD_QAM16, i);
    printf("symbol %d -> %f %f \n", i, crealf(qam16_symbol), cimagf(qam16_symbol));
  }

  return 0;
}
