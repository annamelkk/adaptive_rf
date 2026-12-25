#ifndef FRAMING_H
#define FRAMING_H

#include <stddef.h>
#include <stdint.h>
#include <complex.h>

uint16_t crc16(const uint8_t *data, size_t len);
size_t   bytes_to_bits(const uint8_t *bytes, size_t n, uint8_t *bits);   // MSB first
size_t   bits_to_bytes(const uint8_t *bits, size_t nbits, uint8_t *bytes);
int      frame_build_tx(const uint8_t *payload, size_t len, const float *h, size_t ntaps,
                        unsigned sps, float complex *wave, size_t max_samples);
int      frame_parse_rx(const float complex *wave, size_t nsamples, const float *h, size_t ntaps,
                       unsigned sps, uint8_t *payload, size_t max_payload);
#endif