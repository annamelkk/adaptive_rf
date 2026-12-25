// Pluto transmitter that cycles BPSK -> QPSK -> 16-QAM with RRC pulse shaping.
//   window 0: transmitted symbols (constellation)
//   window 1: shaped I/Q waveform vs time, with the symbols marked at their instants
//
// The filter runs continuously across buffers (its history is kept between
// buffers), so there are no glitches at buffer boundaries.
//

#include "pluto.h"
#include "modulation.h"
#include "filtering.h"

#include <complex.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SAMPLE_RATE   2500000       // Hz, shared by TX and the plot time axis
#define N             4096          // samples per TX buffer
#define SPS           4             // samples per symbol
#define NSYM          (N / SPS)     // symbols per buffer
#define SPAN          12            // RRC length in symbols (SPAN*SPS must be even)
#define NTAPS         (SPAN * SPS + 1)
#define DELAY         ((NTAPS - 1) / 2)   // filter group delay in samples
#define BETA          0.35f         // RRC roll-off
#define BUFS_PER_MOD  1000          // buffers sent before switching (~1.6 s each)
// Unit-energy RRC taps give an RMS of about 0.5 here, the same level as the old
// unshaped version (symbols x 0.5). Peaks are higher, pluto_transmit clips at 2.0.
#define AMPLITUDE     1.0f
#define PLOT_EVERY    80           // plot one buffer out of this many (~0.25 s)
#define PLOT_SYMBOLS  256           // symbols drawn in the constellation per update
#define AXIS_LIMIT    1.4           // constellation range (unit average energy)
#define TIME_SAMPLES  100           // samples shown in the waveform panel
#define TIME_LIMIT    1.6           // waveform amplitude range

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

  // RRC taps, designed once
  float h[NTAPS];
  if (rrc_num_taps(SPAN, SPS) != NTAPS || rrc_design(BETA, SPAN, SPS, h) != NTAPS)
  { fprintf(stderr, "rrc_design failed\n"); return 1; }
  const float hc = h[DELAY];        // center tap: a symbol's contribution at its own instant

  pluto_t *p;
  if (pluto_create_context(&p, "ip:192.168.2.1") < 0) return 1;
  if (pluto_find_devices(p) < 0) return 1;

  // LO at 2.44 GHz so the whole signal stays inside 2400-2483.5 MHz.
  // Shaped bandwidth is about (1+BETA) x symbol rate = 1.35 x 625 kHz = 0.84 MHz.
  // 40 dB attenuation keeps the radiated power very low.
  pluto_tx_config_t txc = { .sample_rate = SAMPLE_RATE, .bandwidth = 2000000,
                            .lo_hz = 2440000000LL, .atten_db = 40 };

  if (pluto_set_tx(p, &txc) < 0) { fprintf(stderr, "set_tx failed\n"); return 1; }
  if (pluto_create_tx_buffer(p, N, false) < 0) { fprintf(stderr, "tx buf failed\n"); return 1; }

  FILE *gp = popen("gnuplot -persist", "w");
  if (!gp) { fprintf(stderr, "could not start gnuplot\n"); return 1; }
  fprintf(gp, "set grid\n");

  const modulation_type_t mods[] = { MOD_BPSK, MOD_QPSK, MOD_QAM16 };
  const int nmods = (int)(sizeof mods / sizeof mods[0]);

  uint8_t       bits[NSYM * 4];     // room for the largest case (4 bits/symbol)
  float complex symbols[NSYM];
  float complex wave[N];

  // ext = (NTAPS-1) samples of history, then the N new upsampled samples.
  // Zero at start, so the first buffer begins from silence.
  float complex ext[NTAPS - 1 + N];
  memset(ext, 0, sizeof ext);
  float complex *up = ext + (NTAPS - 1);   // up[-1], up[-2], ... are the history

  srand(1);
  int first_plot = 1;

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

        // upsample: one symbol every SPS samples, zeros in between
        memset(up, 0, N * sizeof *up);
        for (int s = 0; s < NSYM; s++)
          up[s * SPS] = symbols[s];

        // RRC filter. For n - j < 0 the sample comes from the previous buffer.
        for (int n = 0; n < N; n++)
        {
          float complex acc = 0.0f;
          for (int j = 0; j < NTAPS; j++)
            acc += h[j] * up[n - j];
          wave[n] = AMPLITUDE * acc;
        }

        // keep the last NTAPS-1 input samples as history for the next buffer
        memmove(ext, ext + N, (NTAPS - 1) * sizeof *ext);

        if (b % PLOT_EVERY == 0)
        {
          const double us_per_sample = 1e6 / SAMPLE_RATE;

          // window 0: constellation of the symbols about to be transmitted.
          // The window size is given only on the first update, so later updates
          // reuse the open window instead of resizing it.
          fprintf(gp, "set terminal qt 0 title 'Constellation: %s' noraise font 'Sans,10'%s\n",
                  mod_name(mods[m]), first_plot ? " size 500,500" : "");
          fprintf(gp, "set title 'Constellation (%s)'\n", mod_name(mods[m]));
          fprintf(gp, "set size ratio -1\n");
          fprintf(gp, "set xlabel 'I'\nset ylabel 'Q'\n");
          fprintf(gp, "set xrange [-%g:%g]\nset yrange [-%g:%g]\n",
                  AXIS_LIMIT, AXIS_LIMIT, AXIS_LIMIT, AXIS_LIMIT);
          fprintf(gp, "plot '-' with points pt 7 ps 0.5 notitle\n");
          for (int s = 0; s < PLOT_SYMBOLS; s++)
            fprintf(gp, "%f %f\n", crealf(symbols[s]), cimagf(symbols[s]));
          fprintf(gp, "e\n");

          // window 1: shaped I and Q. Circles mark each symbol at its instant
          // (sample s*SPS + DELAY), at height symbol x center tap.
          fprintf(gp, "set terminal qt 1 title 'Waveform: %s' noraise font 'Sans,10'%s\n",
                  mod_name(mods[m]), first_plot ? " size 700,400" : "");
          fprintf(gp, "set title 'Shaped waveform, RRC beta = %.2f (first %d samples)'\n",
                  (double)BETA, TIME_SAMPLES);
          fprintf(gp, "set size noratio\n");
          fprintf(gp, "set xlabel 'time (us)'\nset ylabel 'amplitude'\n");
          fprintf(gp, "set xrange [0:%g]\nset yrange [-%g:%g]\n",
                  TIME_SAMPLES * us_per_sample, TIME_LIMIT, TIME_LIMIT);
          fprintf(gp, "plot '-' with lines lw 2 lc rgb '#d62728' title 'I', "
                      "'-' with lines lw 2 lc rgb '#1f77b4' title 'Q', "
                      "'-' with points pt 6 ps 1.2 lc rgb '#d62728' notitle, "
                      "'-' with points pt 6 ps 1.2 lc rgb '#1f77b4' notitle\n");
          for (int n = 0; n < TIME_SAMPLES; n++)
            fprintf(gp, "%f %f\n", n * us_per_sample, crealf(wave[n]));
          fprintf(gp, "e\n");
          for (int n = 0; n < TIME_SAMPLES; n++)
            fprintf(gp, "%f %f\n", n * us_per_sample, cimagf(wave[n]));
          fprintf(gp, "e\n");
          for (int s = 0; s * SPS + DELAY < TIME_SAMPLES; s++)
            fprintf(gp, "%f %f\n", (s * SPS + DELAY) * us_per_sample,
                    AMPLITUDE * hc * crealf(symbols[s]));
          fprintf(gp, "e\n");
          for (int s = 0; s * SPS + DELAY < TIME_SAMPLES; s++)
            fprintf(gp, "%f %f\n", (s * SPS + DELAY) * us_per_sample,
                    AMPLITUDE * hc * cimagf(symbols[s]));
          fprintf(gp, "e\n");

          fflush(gp);
          first_plot = 0;
        }

        if (pluto_transmit(p, wave, N) < 0) { fprintf(stderr, "transmit failed\n"); stop = 1; break; }
      }
    }
  }

  pclose(gp);
  pluto_destroy(p);
  return 0;
}
