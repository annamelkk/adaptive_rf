#ifndef FILTERING_H
#define FILTERING_H

#include <complex.h>
#include <stddef.h>
#include <stdint.h>
#include <math.h>


size_t rrc_num_taps(unsigned int span, unsigned int sps);   // span*sps + 1
int    rrc_design(double beta, unsigned int span, unsigned int sps, float *h);

#endif
