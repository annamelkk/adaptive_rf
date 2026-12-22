#include "modulation.h"

#define INV_SQRT2 0.70710678118654752440f
#define LLR_SCALE 16

/*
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
*/

int qpsk_modulate(const uint8_t *bits, size_t nbits, float complex *symbols)
{
  if (bits == NULL || symbols == NULL) return -1;
  if (nbits % 2 != 0) return -1;

  size_t nsymbols = nbits / 2;
  float i_val = 0.0f;
  float q_val = 0.0f;

  for (size_t i = 0; i < nsymbols; i++)
    {
      if (bits[2*i] > 1 || bits[2*i + 1] > 1) return -1;

      if (bits[2*i] == 0) i_val = 1.0f;
      else if (bits[2 * i] == 1) i_val = -1.0f;
 
      if (bits[2*i + 1] == 0) q_val = 1.0f;
      else if (bits[2*i + 1] == 1) q_val = -1.0f;

      symbols[i] = (i_val + q_val * I) * INV_SQRT2;
    }
  return 0;
}

int qpsk_demodulate(const float complex *symbols, size_t nsymbols, uint8_t *bits)
{
  if (bits == NULL || symbols == NULL) return -1;

  for (size_t i = 0; i < nsymbols; i++)
  {
    float i_val = crealf(symbols[i]);
    float q_val = cimagf(symbols[i]);

    if (i_val == 0.0f || q_val == 0.0f) return -2;

    if (i_val < 0.0f) bits[2*i] = 1;
    else bits[2*i] = 0;
    if (q_val < 0.0f) bits[2*i + 1] = 1;
    else bits[2*i + 1] = 0;
  }
  return 0;
}


float log_likelihood_ratio_qpsk(float component)
{
    float gamma = 5.8f;
    return -2.0f * component * gamma;
}

static unsigned char quantize_llr(float llr)
{
    float value = 127.5f + LLR_SCALE * llr;

    if (value > 255.0f) value = 255.0f;
    if (value < 0.0f) value = 0.0f;

    return (uint8_t)(value + 0.5f);
}

int qpsk_soft_demodulate(const float complex *symbols,
                         size_t nsymbols,
                         uint8_t *bits,
                         uint8_t *soft_bits)
{
    if (symbols == NULL || bits == NULL || soft_bits == NULL) return -1;

    for (size_t i = 0; i < nsymbols; i++)
    {
        float i_val = crealf(symbols[i]);
        float q_val = cimagf(symbols[i]);

        float llr_i = log_likelihood_ratio_qpsk(i_val);
        float llr_q = log_likelihood_ratio_qpsk(q_val);

        soft_bits[2*i]     = quantize_llr(llr_i);
        soft_bits[2*i + 1] = quantize_llr(llr_q);

        if (i_val < 0.0f) bits[2*i] = 1;
        else bits[2*i] = 0;
        if (q_val < 0.0f) bits[2*i + 1] = 1;
        else bits[2*i + 1] = 0;
    }
    return 0;
}
