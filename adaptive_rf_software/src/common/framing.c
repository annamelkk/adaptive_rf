#include "framing.h"

#include <stddef.h>
#include <stdint.h>

uint16_t crc16(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }

}

size_t   bytes_to_bits(const uint8_t *bytes, size_t n, uint8_t *bits)   // MSB first
{
    size_t bit_idx = 0;
    for (size_t b = 0; b < n; b++)
    {
        for (int i = 7; i >= 0; i--)
        {
            bits[bit_idx++] = (bytes[b] >> i) & 1;
        }
    }
    return bit_idx;
}

size_t   bits_to_bytes(const uint8_t *bits, size_t nbits, uint8_t *bytes)
{    
    size_t byte_idx = 0;

    for (size_t b = 0; b < nbits; b+= 8)
    {
        uint8_t value = 0;
        for (int i = 0; i < 8 && (b + i) < nbits; i++)
        {
            value |= (bits[b + i] & 1) << (7 - i);
        }
        bytes[byte_idx] = value;
        byte_idx++;
    }
    return byte_idx;
}

// PAYLOAD LENGTH + PAYLOAD + CRC16 

int      frame_build_tx(const uint8_t *payload, size_t len, const float *h, size_t ntaps,
                        unsigned sps, float complex *wave, size_t max_samples)
{
                            
}


int      frame_parse_rx(const float complex *wave, size_t nsamples, const float *h, size_t ntaps,
                       unsigned sps, uint8_t *payload, size_t max_payload)
{

}