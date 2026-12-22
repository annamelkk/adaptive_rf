#include "modulation.h"
#include <complex.h>
#include <math.h>
#include <stdint.h>
#include <stddef.h>

#define INV_SQRT2 0.70710678118654752440f
#define INV_SQRT10 0.31622776601683793320f

int mod_bits_per_symbol(modulation_type_t type)
{
  switch (type)
  {
    case MOD_BPSK:
      return 1;
    case MOD_QPSK:
      return 2;
    case MOD_QAM16:
      return 4;
    default:
      return -1;
  }
}

float complex mod_map(modulation_type_t type, unsigned int symbol)
{
  switch (type)
  {
    case MOD_BPSK:
    {
      if (symbol == 0)
        return (1.0f + 0.0f * I);  // +1 + 0j
      else if (symbol == 1)
        return (-1.0f + 0.0f * I); // -1 + 0j
      else 
        return 0.0f; // invalid point
    }
    case MOD_QPSK:
    {
      if (symbol > 3) return 0.0f;

      unsigned int i_bit = (symbol >> 1) & 1;
      unsigned int q_bit = symbol & 1;

      float i_val;
      float q_val;

      if (i_bit == 0) i_val = 1.0f;
      else if (i_bit == 1) i_val = -1.0f;
      if (q_bit == 0) q_val = 1.0f;
      else if (q_bit == 1) q_val = -1.0f;

      return (i_val + q_val * I) * INV_SQRT2;
    }
    case MOD_QAM16:
    {
      if (symbol > 15) return 0.0f + 0.0f * I;

      /* Gray-coded 2-bit PAM levels: 00->+3, 01->+1, 11->-1, 10->-3 */
      static const float pam4[4] = { 3.0f, 1.0f, -3.0f, -1.0f };
      float i_val = pam4[(symbol >> 2) & 0x3u];
      float q_val = pam4[symbol & 0x3u];

      return (i_val + q_val * I) * INV_SQRT10;

    default:
      return 0.0f + 0.0 * I;
    }
  }
}

/*
int mod_demap(modulation_type_t type, float complex rx)
{

}

int modulate(
    const uint8_t *bits, 
    size_t nbits, 
    float complex *symbols, modulation_type_t type)
{

// maybe add a modulation fucntion for each type, will be easier to manage a few specific fucntions than one big function with a switch statement

}

int demodulate(
    const float complex *symbols, 
    size_t nsymbols, 
    uint8_t *bits, modulation_type_t type)
{

}
*/

