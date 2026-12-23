#ifndef FILTERING_H
#define FILTERING_H

#include <complex.h>
#include <stddef.h>
#include <stdint.h>

// Design root-Nyquist raised-cosine filter
//  k      : samples/symbol
//  m      : symbol delay
//  beta   : rolloff factor (0 < beta <= 1)
//  dt     : fractional sample delay
//  h      : output coefficient buffer (length: 2*k*m+1)
int rrcos(unsigned int k, unsigned int m, float beta, float dt, float complex *h);


#endif