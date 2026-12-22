#ifndef MODULATION_H
#define MODULATION_H

#include <complex.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    MOD_BPSK,
    MOD_QPSK,
    MOD_QAM16,
} modulation_type_t;

int           mod_bits_per_symbol(modulation_type_t type);
float complex mod_map(modulation_type_t type, unsigned int symbol);
int           mod_demap(modulation_type_t type, float complex rx);

/*
int modulate(
    const uint8_t *bits, 
    size_t nbits, 
    float complex *symbols, modulation_type_t type);

int demodulate(
    const float complex *symbols, 
    size_t nsymbols, 
    uint8_t *bits, modulation_type_t type);
*/

// ----------------------- BPSK -------------------------
float log_likelihood_ratio_bpsk(float complex rx);
int bpsk_modulate(const uint8_t *bits, size_t nbits, float complex *symbols);
int bpsk_demodulate(const float complex *symbols, size_t nsymbols, uint8_t *bits);
int bpsk_soft_demodulate(const float complex *symbols, size_t nsymbols, uint8_t *soft_bits);

// ----------------------- QPSK -------------------------
int qpsk_modulate(const uint8_t *bits, size_t nbits, float complex *symbols);
int qpsk_demodulate(const float complex *symbols, size_t nsymbols, uint8_t *bits);


int qam16_modulate(const uint8_t *bits, size_t nbits, float complex *symbols);
int qam16_demodulate(const float complex *symbols, size_t nsymbols, uint8_t *bits);

#endif
