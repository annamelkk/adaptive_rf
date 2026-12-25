#include "modulation.h"

#define INV_SQRT2 0.70710678118654752440f
#define INV_SQRT10 0.31622776601683793320f

static const float qam16_level[4] = { 3.0f, 1.0f, -3.0f, -1.0f };

static unsigned int qam16_axis_demap(float x)
{
  if (x > 2.0f) return 0; // +3 is 00
  if (x > 0.0f) return 1; // +1 is 01
  if (x > -2.0f) return 3; // -1 is 11
  return 2; // -3 is 10
}

int mod_bits_per_symbol(modulation_type_t type)
{
  switch (type)
  {
    case MOD_BPSK: return 1;
    case MOD_QPSK: return 2;
    case MOD_QAM16: return 4;
    default: return -1;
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

      float i_val = qam16_level[(symbol >> 2) & 0x3u];
      float q_val = qam16_level[symbol & 0x3u];

      return (i_val + q_val * I) * INV_SQRT10;

    default:
      return 0.0f + 0.0 * I;
    }
  }
}


int mod_demap(modulation_type_t type, float complex rx)
{
  float real = crealf(rx);
  float imag = cimagf(rx);

  switch (type)
  {
    case MOD_BPSK:
    {
      if (real > 0.0f) return 0;
      else return 1;
    }
    case MOD_QPSK:
    {
      int i_bit; int q_bit;
      if (real > 0.0f) i_bit = 0;
      else i_bit = 1;
      if (imag > 0.0f) q_bit = 0;
      else q_bit = 1;

      return (i_bit << 1) | q_bit;
    }
    case MOD_QAM16:
    {
      unsigned int i_bits = qam16_axis_demap(real / INV_SQRT10);
      unsigned int q_bits = qam16_axis_demap(imag / INV_SQRT10);

      return (i_bits << 2) | q_bits;
    }
    default:
      return -1;
  }
}



int modulate(const uint8_t *bits, size_t nbits, 
    float complex *symbols, modulation_type_t type)
{
  int k = mod_bits_per_symbol(type);
  if (k < 0 || bits == NULL || symbols == NULL) return -1;
  if (nbits % k != 0) return -1;

  size_t nsymbols = nbits / k;

  for (size_t s = 0; s < nsymbols; s++)
  {
    unsigned int index = 0;
    for (int b = 0; b < k; b++)
    {
      index |= (bits[s * k + b] & 1) << (k - 1 - b);
    }
    symbols[s] = mod_map(type, index);
  }
  return (int)nsymbols;

}


int demodulate(const float complex *symbols, size_t nsymbols, 
    uint8_t *bits, modulation_type_t type)
{
  int k = mod_bits_per_symbol(type);
  if (k < 0 || bits == NULL || symbols == NULL) return -1;

  for (size_t s = 0; s < nsymbols; s++)
  {
    int index = mod_demap(type, symbols[s]);
    if (index < 0) return -1;
    for (int b = 0; b < k; b++)
    {
      bits[s * (size_t)k + (size_t)(b)] = (uint8_t)(((unsigned int)index >> (k - 1 - b)) & 1u);
    }
  }
  return (int)nsymbols;
}



