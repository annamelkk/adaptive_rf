#include "modulation.h"

/*
      if (symbol == 0)
        return (1.0f + 0.0f * I);  // +1 + 0j
      else if (symbol == 1)
        return (-1.0f + 0.0f * I); // -1 + 0j
      else 
        return 0.0f; // invalid point
*/

int bpsk_modulate(const uint8_t *bits, size_t nbits, float complex *symbols)
{
    if (bits == NULL || symbols == NULL) return -1;

    for (size_t i = 0; i < nbits; i++)
    {
        if (bits[i] == 0) symbols[i] = (1.0f + 0.0f * I);  // +1 + 0j
        else if (bits[i] == 1) symbols[i] = (-1.0f + 0.0f * I); // -1 + 0j
        else return -2; // out of range
    }
    return 0;
}


int bpsk_demodulate(const float complex *symbols, size_t nsymbols, uint8_t *bits)
{
    if (symbols == NULL || bits == NULL) return -1;

    for (size_t i = 0; i < nsymbols; i++)
    {
        if (crealf(symbols[i]) > 0) bits[i] = 0;
        else if (crealf(symbols[i]) < 0) bits[i] = 1;
        else return -2;
    }
    return 0; 
}

float log_likelihood_ratio_bpsk(float complex rx)
{
    float gamma = 0.4f;
    // For BPSK, the LLR is 2 * Re(rx), for BPSK with noise variance sigma^2,
    // the LLR is (2 * Re(rx)) / sigma^2, gamma = 1/(2*sigma^2)
    return -2.0f * crealf(rx) * gamma;
}

int bpsk_soft_demodulate(const float complex *symbols, size_t nsymbols, uint8_t *soft_bits)
{
    if (symbols == NULL || soft_bits == NULL) return -1;

    for (size_t i = 0; i < nsymbols; i++)
    {
        float llr = log_likelihood_ratio_bpsk(symbols[i]);
        if (llr > 0) soft_bits[i] = 0;
        else if (llr < 0) soft_bits[i] = 1;
        else return -2;
    }
   return 0;
}
