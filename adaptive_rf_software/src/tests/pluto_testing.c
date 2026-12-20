#include "pluto.h"
#include <stdio.h>
#include <math.h>

#define N 4096

int main(void)
{
  pluto_t *p;
  if (pluto_create_context(&p, "ip:192.168.2.1") < 0) return 1;
  if (pluto_find_devices(p) < 0) return 1;

  // use your struct's actual field names
  pluto_rx_config_t rxc = { .sample_rate = 2500000, .bandwidth = 2000000,
                            .lo_hz = 2400000000LL, .gain_db = 30 };
  pluto_tx_config_t txc = { .sample_rate = 2500000, .bandwidth = 2000000,
                            .lo_hz = 2400000000LL, .atten_db = 10 }; // 30 = 30 dB attenuation

  if (pluto_set_rx(p, &rxc) < 0) { fprintf(stderr, "set_rx failed\n"); return 1; }
  if (pluto_set_tx(p, &txc) < 0) { fprintf(stderr, "set_tx failed\n"); return 1; }
  if (pluto_create_rx_buffer(p, N) < 0) { fprintf(stderr, "rx buf failed\n"); return 1; }
  if (pluto_create_tx_buffer(p, N, true) < 0) { fprintf(stderr, "tx buf failed\n"); return 1; }

  // test tone: 64 whole cycles in the buffer, so it repeats seamlessly
  float complex tx[N], rx[N];
  for (int n = 0; n < N; n++)
    tx[n] = 0.5f * cexpf(I * 2.0f * (float)M_PI * 64.0f * n / N);

  if (pluto_transmit(p, tx, N) < 0) { fprintf(stderr, "transmit failed\n"); return 1; }

  pluto_receive(p, rx, N);                       // discard the first block
  if (pluto_receive(p, rx, N) < 0) { fprintf(stderr, "receive failed\n"); return 1; }

  float pwr = 0;
  FILE *f = fopen("rx.csv", "w");
  for (int n = 0; n < N; n++) {
    fprintf(f, "%f,%f\n", crealf(rx[n]), cimagf(rx[n]));
    pwr += crealf(rx[n])*crealf(rx[n]) + cimagf(rx[n])*cimagf(rx[n]);
  }
  fclose(f);
  printf("average power: %f\n", pwr / N);

  pluto_destroy(p);
  return 0;
}
