#include "modulation.h"
#include <stdio.h>
#include <math.h>

int main(void)
{

  float complex x = mod_map(MOD_BPSK, 0);
  float complex y = mod_map(MOD_BPSK, 1);

  printf ("symbol 0 -> %f %f \n", crealf(x), cimagf(x));
  printf ("symbol 1 -> %f %f \n", crealf(y), cimagf(y));

  return 0;
}
