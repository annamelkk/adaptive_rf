#ifndef PLUTO_H
#define PLUTO_H

#include <stddef.h>
#include <stdint.h>
#include <complex.h>
#include <stdbool.h>

/// implementation is hidden in pluto.c 
typedef struct pluto pluto_t;

typedef struct {
  long long sample_rate;   // Hz
  long long bandwidth;     // Hz
  long long lo_hz;         // Hz
  double    gain_db;       // RX gain in dB (0 to ~70)
} pluto_rx_config_t;

typedef struct {
  long long sample_rate;
  long long bandwidth;
  long long lo_hz;
  double    atten_db;      // TX attenuation in dB, (0 to ~89)
} pluto_tx_config_t;


// coonnection and initialization
int pluto_create_context(pluto_t **pluto, const char *uri);
int pluto_find_devices(pluto_t *pluto);

// configuration
int pluto_set_rx(pluto_t *pluto, const pluto_rx_config_t *config);
int pluto_set_tx(pluto_t *pluto, const pluto_tx_config_t *config);

// streaming
int pluto_create_rx_buffer(pluto_t *pluto, size_t samples);
int pluto_create_tx_buffer(pluto_t *pluto, size_t samples, bool cyclic);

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
