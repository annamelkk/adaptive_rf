#include "pluto.h"

#include <iio.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include <complex.h>

// ADALM PLUTO devices
#define AD9361_PHY_DEV "ad9361-phy"
#define AD9361_RX_DEV  "cf-ad9361-lpc"
#define AD9361_TX_DEV  "cf-ad9361-dds-core-lpc"


// settings for transmitting and receiving
#define RX_FULL_SCALE 2048.0f  // turn ADC's int16 into floats
#define TX_SCALE      16384.0f // turn floats into int16 for DAC


struct pluto {
    // main IIO context
    struct iio_context *ctx;

    // IIO devices
    struct iio_device *phy;
    struct iio_device *rx_device;
    struct iio_device *tx_device;

    // RX channels
    struct iio_channel *rx_i;
    struct iio_channel *rx_q;

    // TX channels 
    struct iio_channel *tx_i;
    struct iio_channel *tx_q;

    // streaming buffers
    struct iio_buffer *rx_buffer;
    struct iio_buffer *tx_buffer;

    // sample buffers
    size_t rx_samples;
    size_t tx_samples;
};

// coonnection and initialization
int pluto_create_context(pluto_t **pluto, const char *uri)
{
  if (!pluto || !uri) return -1;

  *pluto = calloc(1, sizeof(pluto_t)); // init with 0s
  if (!*pluto) return -1;

  (*pluto)->ctx = iio_create_context_from_uri(uri);

  if (!(*pluto)->ctx)
  {
    fprintf(stderr, "Error, unable to create context. \n");
    free(*pluto);
    *pluto=NULL;
    return -1;
  }
  return 0;
}

int pluto_find_devices(pluto_t *pluto) // find phy and rx steraming device
{
  if (!pluto || !pluto->ctx) return -1;

  pluto->phy = iio_context_find_device(pluto->ctx, AD9361_PHY_DEV);
  pluto->rx_device = iio_context_find_device(pluto->ctx, AD9361_RX_DEV);
  pluto->tx_device = iio_context_find_device(pluto->ctx, AD9361_TX_DEV);

  if (!pluto->phy || !pluto->rx_device || !pluto->tx_device)
  {
    fprintf(stderr, "Error, device not found. \n");
    return -1;
  }
  printf("Located RX streaming device: %s\n", iio_device_get_name(pluto->rx_device));

  return 0;
}

// configure RX channel
int pluto_set_rx(pluto_t *pluto, const pluto_rx_config_t *config)
{
  if (!pluto || !pluto->ctx || !config) return -1;

  struct iio_channel *phy_rx = iio_device_find_channel(pluto->phy, "voltage0", false); // input channel
  struct iio_channel *lo_rx = iio_device_find_channel(pluto->phy, "altvoltage0", true); // output channel for LO frequency

  if (!phy_rx || !lo_rx) 
  {
    // fprintf(stderr, "Error, RX PHY channel not found. \n");
    return -1;
  }

  // set the sample rate, bandwidth, gain, and LO frequency for RX
  if (iio_channel_attr_write_longlong(
    phy_rx, "sampling_frequency", config->sample_rate) < 0) return -1;

  if (iio_channel_attr_write_longlong(
    phy_rx, "rf_bandwidth", config->bandwidth) < 0) return -1;

  if (iio_channel_attr_write(
    phy_rx, "gain_control_mode", "manual") < 0) return -1;
  
  if (iio_channel_attr_write_double(
    phy_rx, "hardwaregain", config->gain_db) < 0) return -1;
  
  if (iio_channel_attr_write_longlong(lo_rx, "frequency", config->lo_hz) < 0) return -1;

  // find the RX channels for I and Q
  pluto->rx_i = iio_device_find_channel(pluto->rx_device, "voltage0", false);
  pluto->rx_q = iio_device_find_channel(pluto->rx_device, "voltage1", false);

  if (!pluto->rx_i || !pluto->rx_q) return -1;


  return 0;
}

// configure TX channel
int pluto_set_tx(pluto_t *pluto, const pluto_tx_config_t *config)
{
  if (!pluto || !pluto->ctx || !config) return -1;

  struct iio_channel *phy_tx = iio_device_find_channel(pluto->phy, "voltage0", true); // basebamd data streaming (DAC/ADC), output
  struct iio_channel *lo_tx = iio_device_find_channel(pluto->phy, "altvoltage1", true); // alternating voltage signals
    if (!phy_tx || !lo_tx)
  {
    // fprintf(stderr, "Error, TX PHY channel not found. \n");
    return -1;
  }

  if (iio_channel_attr_write_longlong(
    phy_tx, "sampling_frequency", config->sample_rate) < 0) return -1;

  if (iio_channel_attr_write_longlong(
    phy_tx, "rf_bandwidth", config->bandwidth) < 0) return -1;

  if (iio_channel_attr_write_double(
    phy_tx, "hardwaregain", -config->atten_db) < 0) return -1; // hardwaregain value in libiio is - for TX
  
  if (iio_channel_attr_write_longlong(
    lo_tx, "frequency", config->lo_hz) < 0) return -1;

  // find the TX channels for I and Q
  pluto->tx_i = iio_device_find_channel(pluto->tx_device, "voltage0", true);
  pluto->tx_q = iio_device_find_channel(pluto->tx_device, "voltage1", true);

  if (!pluto->tx_i || !pluto->tx_q) return -1;

  return 0;
}



// streaming

/* IIO buffer allocates memory for continous data transfer for input (ADC)
 * and output (DAC). Buffers collect batches of samples for tranfering data.
 * Yhis helps to avoid CPU overhead.
  */

// create RX buffer
int pluto_create_rx_buffer(pluto_t *pluto, size_t samples_count)
{
  if (!pluto || !pluto->rx_device || !pluto->rx_i || !pluto->rx_q) return -1;

  iio_channel_enable(pluto->rx_i);
  iio_channel_enable(pluto->rx_q);

  // create a non-cyclic buffer for RX samples
  pluto->rx_buffer = iio_device_create_buffer(pluto->rx_device, samples_count, false);

  if (!pluto->rx_buffer)
  {
    // fprintf(stderr, "Error, failed to create RX buffer. \n");
    return -1;
  }

  pluto->rx_samples = samples_count;

  return 0;
}

// create TX buffer
int pluto_create_tx_buffer(pluto_t *pluto, size_t samples_count, bool cyclic)
{
  if (!pluto || !pluto->tx_device || !pluto->tx_i || !pluto->tx_q) return -1;

  iio_channel_enable(pluto->tx_i);
  iio_channel_enable(pluto->tx_q);

  // create a buffer for TX samples, cyclic or non-cyclic
  pluto->tx_buffer = iio_device_create_buffer(pluto->tx_device, samples_count, cyclic);

  if (!pluto->tx_buffer)
  {
    // fprintf(stderr, "Error, failed to create TX buffer. \n");
    return -1;
  }

  pluto->tx_samples = samples_count;

  return 0;
}


// returns number of samples received, or <0 on error
int pluto_receive(pluto_t *pluto, float complex *samples, size_t count)
{
  if (!pluto || !pluto->rx_buffer || !samples || count != pluto->rx_samples) return -1;

  ssize_t bytes = iio_buffer_refill(pluto->rx_buffer); // fetches samples from hardware to destinaiton
  if (bytes < 0) return (int)bytes;

  const int16_t *raw = iio_buffer_first(pluto->rx_buffer, pluto->rx_i); // frist sample of the channel
  for (size_t n = 0; n < count; n++)
    samples[n] = (raw[2*n] + I * raw[2*n + 1]) / RX_FULL_SCALE;

  return (int)count;
}

// for float to in conversion
static int16_t clip16(float x)
{
  if (x > 32767.0f) return 32767;
  if (x < -32768.0f) return -32768;
  return (int16_t)lrintf(x); // round to nearest int
}

int pluto_transmit(pluto_t *pluto, const float complex *samples, size_t count)
{
  if (!pluto || !pluto->tx_buffer || !samples || count != pluto->tx_samples) return -1;

  // starting from the first sample of the TX buffer, 
  // convert float complex samples to int16_t and store in buffer
  int16_t *raw = iio_buffer_first(pluto->tx_buffer, pluto->tx_i);
  for (size_t n= 0; n < count; n++)
  {
    // interleaved IQ, Is are even indexes, Qs are odd indexes
    raw[2*n] = clip16(crealf(samples[n]) * TX_SCALE); // extract real and imaginaey parts
    raw[2*n +1] = clip16(cimagf(samples[n]) * TX_SCALE);
  }
    // send to radio
    ssize_t push = iio_buffer_push(pluto->tx_buffer);
    if (push < 0) return (int)push; // push failed, return neg error code
    return 0;
}


// cleanup
void pluto_destroy(pluto_t *pluto)
{
  if (!pluto) return;

  if (pluto->tx_buffer) iio_buffer_destroy(pluto->tx_buffer);
  if (pluto->rx_buffer) iio_buffer_destroy(pluto->rx_buffer);
  if (pluto->tx_i) iio_channel_disable(pluto->tx_i);
  if (pluto->tx_q) iio_channel_disable(pluto->tx_q);
  if (pluto->rx_i) iio_channel_disable(pluto->rx_i);
  if (pluto->rx_q) iio_channel_disable(pluto->rx_q);
  if (pluto->ctx)  iio_context_destroy(pluto->ctx);
  free(pluto);
}
