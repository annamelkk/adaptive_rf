#ifndef SYNCHRONIZATION_H
#define SYNCHRONIZATION_H

#include <stddef.h>
#include <stdint.h>
#include <complex.h>
#include <stdbool.h>
#include <math.h>

double estimate_cfo(const float complex *x, size_t n, double fs, double max_cfo);
int    detect_preamble(...);   // design later
void   costas_run(const float complex *s, size_t n, const float *pre_sym, size_t npre,
                  float alpha, float beta, float complex *out);

#endif