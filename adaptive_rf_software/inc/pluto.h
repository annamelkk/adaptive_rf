#ifndef PLUTO_H
#define PLUTO_H

#include <stddef.h>
#include <stdint.h>
#include <complex.h>
#include <stdbool.h>

// implementation is hidden in pluto.c 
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

/* Create a new Pluto context and connect to the device at the given URI.
* *pluto    : a pointer to a pointer to a pluto_t structure
*  *uri      : a pointer to a string containing the URI
*/
int pluto_create_context(pluto_t **pluto, const char *uri);


int pluto_find_devices(pluto_t *pluto);

// configuration
int pluto_set_rx(pluto_t *pluto, const pluto_rx_config_t *config);
int pluto_set_tx(pluto_t *pluto, const pluto_tx_config_t *config);

// streaming
int pluto_create_rx_buffer(pluto_t *pluto, size_t samples);
int pluto_create_tx_buffer(pluto_t *pluto, size_t samples, bool cyclic);

/* Receive samples from the Pluto device into the provided buffer.
*  *samples  : a pointer to a buffer of complex float samples
*   count    : the number of samples to receive
*/
int pluto_receive(pluto_t *pluto, float complex *samples, size_t count);

// Transmit samples from the provided buffer to the Pluto device.
int pluto_transmit(pluto_t *pluto, const float complex *samples, size_t count);

// cleanup
void pluto_destroy(pluto_t *pluto);

#endif
