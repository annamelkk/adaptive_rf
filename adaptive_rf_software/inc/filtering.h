#ifndef FILTERING_H
#define FILTERING_H

#include <complex.h>
#include <stddef.h>
#include <stdint.h>
#include <math.h>

// RRC filter
// the filter covers span periods of symbols, from -span/2 to +span/2 around the center.
size_t rrc_num_taps(unsigned int span, unsigned int sps);   // span*sps + 1
int    rrc_design(double beta, unsigned int span, unsigned int sps, float *h);


// Whitening filter
size_t whitening_filter(const uint8_t *data, );


#endif
