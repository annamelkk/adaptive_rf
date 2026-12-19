#include "pluto.h"

#include <iio.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// ADALM PLUTO devices
#define AD9361_PHY_DEV "ad9361-phy"
#define AD9361_RX_DEV  "cf-ad9361-lpc"
#define AD9361_TX_DEV  "cf-ad9361-dds-core-lpc"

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

  if (!pluto->phy || !pluto->rx_device)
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

  struct iio_channel *phy_rx = iio_device_find_channel(pluto->phy, "voltage0", false); // input

  if (!phy_rx) 
  {
    // fprintf(stderr, "Error, RX PHY channel not found. \n");
    return -1;
  }

  if (iio_channel_attr_write_longlong(
    phy_rx, "sampling_frequency", config->sample_rate) < 0) return -1;

  if (iio_channel_attr_write_longlong(
    phy_rx, "rf_bandwidth", config->bandwidth) < 0) return -1;

  if (iio_channel_attr_write(
    phy_rx, "gain_control_mode", "manual") < 0) return -1;
  
  if (iio_channel_attr_write_double(
    phy_rx, "hardwaregain", config->srx_gain_db) < 0) return -1;
  
  pluto->rx_i = iio_device_find_channel(pluto->rx_device, "voltage0", false);
  pluto->rx_q = iio_device_find_channel(pluto->rx_device, "voltage1", false);
  
  return 0;
}

// configure TX channel
int pluto_set_tx(pluto_t *pluto, const pluto_tx_config_t *config)
{
  if (!pluto || !pluto->ctx) return -1;

  struct iio_channel *phy_tx = iio_device_find_channel(pluto->phy, "voltage0", true); // output

  if (!phy_tx)
  {
    // fprintf(stderr, "Error, TX PHY channel not found. \n");
    return -1;
  }

  if (iio_channel_attr_write_longlong(
    phy_tx, "sampling_frequency", config->sample_rate) < 0) return -1;

  if (iio_channel_attr_write_longlong(
    phy_tx, "rf_bandwidth", config->bandwidth) < 0) return -1;

  if (iio_channel_attr_write_double(
    phy_tx, "hardwaregain", -config->srx_gain_db) < 0) return -1; // hardwaregain value in libiio is - for TX
  
  pluto->tx_i = iio_device_find_channel(pluto->tx_device, "voltage0", true);
  pluto->tx_q = iio_device_find_channel(pluto->tx_device, "voltage1", true);
  
  return 0;
}



// streaming

// create RX buffer
int pluto_create_rx_buffer(pluto_t *pluto, size_t samples_count)
{
  if (!pluto || !pluto->rx_device || !pluto->rx_i || !pluto->rx_q) return -1;

  iio_channel_enable(pluto->rx_i);
  iio_channel_enable(pluto->rx_q);

  pluto->rx_buffer = iio_device_create_buffer(pluto->rx_device, samples_count, false);

  if (!pluto->rx_buffer)
  {
    // fprintf(stderr, "Error, failed to create RX buffer. \n");
    return -1;
  }

  return 0;
}


// create TX buffer
int pluto_create_tx_buffer(pluto_t *pluto, size_t samples_count)
{
  if (!pluto || !pluto->tx_device || !pluto->tx_i || !pluto->tx_q) return -1;

  iio_channel_enable(pluto->tx_i);
  iio_channel_enable(pluto->tx_q);

  pluto->tx_buffer = iio_device_create_buffer(pluto->tx_device, samples_count, false);

  if (!pluto->tx_buffer)
  {
    // fprintf(stderr, "Error, failed to create TX buffer. \n");
    return -1;
  }

  return 0;
}

// cleanup
void pluto_destroy(pluto_t *pluto)
{
  if (!pluto) return;

  if (pluto->ctx)
    iio_context_destroy(pluto->ctx);

  free(pluto);
}
