#ifndef PLUTO_H
#define PLUTO_H

#include <stddef.h>
#include <stdint.h>
#include <complex.h>

/// implementation is hidden in pluto.c 
typedef struct pluto pluto_t;

typedef struct {
    double frequency;
    double sample_rate;
    double bandwidth;
    double gain;
} pluto_rx_config_t;

typedef struct {
    double frequency;
    double sample_rate;
    double bandwidth;
    double attenuation;
} pluto_tx_config_t;

// coonnection and initialization
int pluto_create_context(pluto_t **pluto, const char *uri);
int pluto_find_devices(pluto_t *pluto);

// configuration
int pluto_set_rx(pluto_t *pluto, const pluto_rx_config_t *config);
int pluto_set_tx(pluto_t *pluto, const pluto_tx_config_t *config);

// streaming
int pluto_create_rx_buffer(pluto_t *pluto, size_t samples);
int pluto_create_tx_buffer(pluto_t *pluto, size_t samples);

int pluto_receive(
    pluto_t *pluto,
    float complex *samples,
    size_t count
);

int pluto_transmit(
    pluto_t *pluto,
    const float complex *samples,
    size_t count
);

// cleanup
void pluto_destroy(pluto_t *pluto);

#endif
