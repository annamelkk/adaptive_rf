// Simple Pluto transmitter that cycles through BPSK -> QPSK -> 16-QAM,
// and plots the transmitted symbols (constellation) live in gnuplot.
// No pulse shaping, no framing: random bits -> symbols -> each symbol held
// for SPS samples (rectangular pulse) -> pluto_transmit.
//
// build (from project root):
//   gcc -Wall -Wextra -std=gnu11 -Iinc src/tests/tx_modulation_switch.c src/hardware/pluto.c src/modulation/modulation.c -o build/tx_modulation_switch -liio -lm

#include "pluto.h"
#include "modulation.h"

#include <complex.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define N             4096          // samples per TX buffer
#define SPS           4             // samples per symbol (symbol is held, not filtered)
#define NSYM          (N / SPS)     // symbols per buffer
#define BUFS_PER_MOD  1000          // buffers sent before switching (~1.6 s each)
#define AMPLITUDE     0.5f          // float 1.0 -> half scale in pluto_transmit
#define PLOT_EVERY    50            // plot one buffer out of this many (~80 ms)
#define AXIS_LIMIT    1.4           // plot range (symbols have unit average energy)

static volatile sig_atomic_t stop = 0;

static void on_sigint(int sig)
{
  (void)sig;
  stop = 1;
}

static const char *mod_name(modulation_type_t t)
{
  switch (t)
  {
    case MOD_BPSK:  return "BPSK";
    case MOD_QPSK:  return "QPSK";
    case MOD_QAM16: return "16-QAM";
    default:        return "?";
  }
}

int main(void)
{
  signal(SIGINT, on_sigint);

  pluto_t *p;
  if (pluto_create_context(&p, "ip:192.168.2.1") < 0) return 1;
  if (pluto_find_devices(p) < 0) return 1;

  // LO at 2.44 GHz so the whole 2.5 MHz-wide signal stays inside 2400-2483.5 MHz.
  // 40 dB attenuation keeps the radiated power very low.
  pluto_tx_config_t txc = { .sample_rate = 2500000, .bandwidth = 2000000,
                            .lo_hz = 2440000000LL, .atten_db = 40 };

  if (pluto_set_tx(p, &txc) < 0) { fprintf(stderr, "set_tx failed\n"); return 1; }
  if (pluto_create_tx_buffer(p, N, false) < 0) { fprintf(stderr, "tx buf failed\n"); return 1; }

  FILE *gp = popen("gnuplot -persist", "w");
  if (!gp) { fprintf(stderr, "could not start gnuplot\n"); return 1; }
  fprintf(gp, "set size ratio -1\n");
  fprintf(gp, "set grid\n");
  fprintf(gp, "set xlabel 'I'\n");
  fprintf(gp, "set ylabel 'Q'\n");
  fprintf(gp, "set xrange [-%g:%g]\n", AXIS_LIMIT, AXIS_LIMIT);
  fprintf(gp, "set yrange [-%g:%g]\n", AXIS_LIMIT, AXIS_LIMIT);

  const modulation_type_t mods[] = { MOD_BPSK, MOD_QPSK, MOD_QAM16 };
  const int nmods = (int)(sizeof mods / sizeof mods[0]);

  uint8_t       bits[NSYM * 4];     // room for the largest case (4 bits/symbol)
  float complex symbols[NSYM];
  float complex wave[N];

  srand(1);

  while (!stop)
  {
    for (int m = 0; m < nmods && !stop; m++)
    {
      int k = mod_bits_per_symbol(mods[m]);
      printf("transmitting %s\n", mod_name(mods[m]));

      for (int b = 0; b < BUFS_PER_MOD && !stop; b++)
      {
        size_t nbits = (size_t)NSYM * (size_t)k;
        for (size_t i = 0; i < nbits; i++)
          bits[i] = (uint8_t)((rand() >> 8) & 1);

        int nsym = modulate(bits, nbits, symbols, mods[m]);
        if (nsym != NSYM) { fprintf(stderr, "modulate returned %d\n", nsym); stop = 1; break; }

        // plot the symbols that are about to be transmitted
        if (b % PLOT_EVERY == 0)
        {
          fprintf(gp, "set title 'Transmitted: %s'\n", mod_name(mods[m]));
          fprintf(gp, "plot '-' with points pt 7 ps 0.5 notitle\n");
          for (int s = 0; s < NSYM; s++)
            fprintf(gp, "%f %f\n", crealf(symbols[s]), cimagf(symbols[s]));
          fprintf(gp, "e\n");
          fflush(gp);
        }

        // hold each symbol for SPS samples
        for (int s = 0; s < NSYM; s++)
          for (int r = 0; r < SPS; r++)
            wave[s * SPS + r] = AMPLITUDE * symbols[s];

        if (pluto_transmit(p, wave, N) < 0) { fprintf(stderr, "transmit failed\n"); stop = 1; break; }
      }
    }
  }

  pclose(gp);
  pluto_destroy(p);
  return 0;
}