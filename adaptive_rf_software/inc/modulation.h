#ifndef MODULATION_H
#define MODULATION_H

#include <complex.h>
#include <stddef.h>
#include <stdint.h>
#include <math.h>

typedef enum {
    MOD_BPSK,
    MOD_QPSK,
    MOD_QAM16,
} modulation_type_t;

// ----------------------- Generic Functions -------------------------

// bits per symbol for each modulation type
int mod_bits_per_symbol(modulation_type_t type);

/* Create a mapping from a symbol index to a complex constellation point for the given modulation type.
*  *type     : the modulation type (MOD_BPSK, MOD_QPSK, MOD_QAM16)
*  *symbol   : the symbol index (0 to 2^k - 1, where k is the number of bits per symbol)
*  returns   : the complex constellation point corresponding to the symbol index
*/
float complex mod_map(modulation_type_t type, unsigned int symbol);
int mod_demap(modulation_type_t type, float complex rx);


/* Create a mapping from a sequence of bits to a sequence of complex constellation points for the given modulation type.
*  *bits     : a pointer to an array of bits (0 or 1) (input)
*  *nbits    : the number of bits in the input array
*  *symbols  : a pointer to an array of complex symbols (output)
*  *type     : the modulation type (MOD_BPSK, MOD_QPSK, MOD_QAM16)
*  returns   : the number of symbols written to the output array, or -1 on error
*/
int modulate(const uint8_t *bits, size_t nbits, 
    float complex *symbols, modulation_type_t type);

int demodulate(const float complex *symbols, size_t nsymbols, 
    uint8_t *bits, modulation_type_t type);


// ----------------------- BPSK -------------------------

/* for soft demodulation, calculate the log-likelihood ratio (LLR) for a received BPSK symbol 
*  *rx       : the received complex symbol
*  returns   : the log-likelihood ratio (LLR) for the received symbol
*/
float log_likelihood_ratio_bpsk(float complex rx);
int bpsk_modulate(const uint8_t *bits, size_t nbits, float complex *symbols);
int bpsk_demodulate(const float complex *symbols, size_t nsymbols, uint8_t *bits);
int bpsk_soft_demodulate(const float complex *symbols, size_t nsymbols, uint8_t *soft_bits);

// ----------------------- QPSK -------------------------
int qpsk_modulate(const uint8_t *bits, size_t nbits, float complex *symbols);
int qpsk_demodulate(const float complex *symbols, size_t nsymbols, uint8_t *bits);
int qpsk_soft_demodulate(const float complex *symbols, size_t nsymbols, uint8_t *bits, uint8_t *soft_bits);

int qam16_modulate(const uint8_t *bits, size_t nbits, float complex *symbols);
int qam16_demodulate(const float complex *symbols, size_t nsymbols, uint8_t *bits);

#endif
