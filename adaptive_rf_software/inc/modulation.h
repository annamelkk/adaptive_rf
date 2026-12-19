#ifndef MODULATION_H
#define MODULATION_H

#include <complex.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    MOD_BPSK,
    MOD_QPSK,
    MOD_QAM
} modulation_type_t;

typedef struct {
    modulation_type_t type;
    unsigned int order;  // BPSK=2, QPSK=4, 16-QAM=16
} modulation_config_t;

int modulate(
    const uint8_t *bits,
    size_t nbits,
    float complex *symbols,
    modulation_config_t config
);

int demodulate(
    const float complex *symbols,
    size_t nsymbols,
    uint8_t *bits,
    modulation_config_t config
);

#endif
