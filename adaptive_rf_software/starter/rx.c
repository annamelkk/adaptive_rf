/*
  init copied from pluto_init.c file
*/

#include <iio.h>
#include <stdio.h>
#include <stdlib.h>


// ---- RX ATTRIBUTES? ------

#define FREQUENCY     2440000000LL
#define SAMP_RATE     1000000LL
#define BW            1000000LL
#define RX_GAIN_DB    70.0
#define NUM_SAMPS     10000U // the compiler will implicitly convert this to size_t
                             // since the buffer function expects it


int main(void)
{
  // basically set device communication context orinak ip, usb address idk 
  struct iio_context *ctx = iio_create_context_from_uri("ip:192.168.2.1");
  if (!ctx)
  {
    fprintf(stderr, "Error, unable to create context. \n");
    return EXIT_FAILURE;
  }

  /* 
   * after succ setting context parse the control deivce ie phy and RX ADC streaminf device
   * phy sets frequency, gain, sample rate
   * rx_dev captures the raw ADC sample stream
  */
  struct iio_device *phy = iio_context_find_device(ctx, "ad9361-phy");
  struct iio_device *rx_dev = iio_context_find_device(ctx, "cf-ad9361-lpc");
  if (!phy || !rx_dev)
  {
    fprintf(stderr, "device not found. \n");
    iio_context_destroy(ctx);
    return EXIT_FAILURE;
  }
  printf("located RX streaming device : %s\n", iio_device_get_name(rx_dev));

  // local oscillator configuration
  struct iio_channel *rx_lo = iio_device_find_channel(phy, "altvoltage0", true);
  if (rx_lo)
  {
    iio_channel_attr_write_longlong(rx_lo, "frequency", FREQUENCY); // 2.44 GHz as in simulations in GNU Radio
    long long current_freq = 0;
    iio_channel_attr_read_longlong(rx_lo, "frequency", &current_freq);
    printf("RX LO freq set to: %lld Hz \n", current_freq);
  }

  // channel parameter configuration (voltage0 was input)
  struct iio_channel *phy_rx = iio_device_find_channel(phy, "voltage0", false);
  iio_channel_attr_write_longlong(phy_rx, "sampling_frequency", SAMP_RATE);
  iio_channel_attr_write_longlong(phy_rx, "rf_bandwidth", BW);
  iio_channel_attr_write(phy_rx, "gain_control_mode", "manual");
  iio_channel_attr_write_double(phy_rx, "hardwaregain", RX_GAIN_DB);

  // enable I and Q streaming
  struct iio_channel *rx_i = iio_device_find_channel(rx_dev, "voltage0", false);
  struct iio_channel *rx_q = iio_device_find_channel(rx_dev, "voltage1", false);
  iio_channel_enable(rx_i);
  iio_channel_enable(rx_q);

  // buffer for samples
  struct iio_buffer *rx_buf = iio_device_create_buffer(rx_dev, NUM_SAMPS, false); 
  if (!rx_buf)
  {
    fprintf(stderr, "could not create RX buffer\n");
    iio_context_destroy(ctx);
    return 1;
  }

  // receciver 
  ssize_t nbytes = iio_buffer_refill(rx_buf);
  if (nbytes < 0) fprintf(stderr, "error refilling buffer: %z\n", nbytes);
  else
  {
    ptrdiff_t step = iio_buffer_step(rx_buf);
    char *p_dat = (char *)iio_buffer_first(rx_buf, rx_i);
    char *p_end = (char *)iio_buffer_end(rx_buf);

    int count = 0;
    for (; p_dat < p_end && count < 10; p_dat += step, count++)
    {
      int16_t i_val = ((int16_t *)p_dat)[0];
      int16_t q_val = ((int16_t *)p_dat)[1];
      printf("[%d] %d + %dj\n", count, i_val, q_val);
    }
  }

  iio_context_destroy(ctx);
  iio_buffer_destroy(rx_buf);
  return EXIT_SUCCESS;
}

