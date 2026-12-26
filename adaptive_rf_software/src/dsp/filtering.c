#include "filtering.h"

#define PI 3.14159265358979323846

// Root raised cosine filter

size_t rrc_num_taps(unsigned int span, unsigned int sps)
{
    return (size_t)(span*sps + 1); // the filter needs a single center tap and equal numbers of taps on each side,
                                    // so the total must be odd, and span*sps must be even
}

int rrc_design(double beta, unsigned int span, unsigned int sps, float *h)
{
  if (h == NULL) return -1; // pointer check
  if (!(beta > 0.0 && beta <= 1.0)) return -1; // beta must be in (0, 1]
  if (sps < 1 || span < 1 || (span*sps)%2 ) return -1; // sps and span must be positive, and span*sps must be even

  size_t n    = rrc_num_taps(span, sps);
  double half = (double) ((n - 1) / 2);
 
  double energy = 0.0;

  for (size_t i = 0; i < n; i++)
  {
    double t = ((double)i - half) / (double)sps;
    double v;
    // use root raisde cosine formula to calculate the filter coefficients
    if (fabs(t) < 1e-12)
      v = 1.0 - beta + 4.0 * beta / PI;
    else if (fabs(fabs(t) - 1 / (4.0 * beta)) < 1e-9)
      v =  (beta / sqrt(2.0)) * (
        (1 + 2.0 / PI) * sin(PI / (4.0 * beta))
        + (1 - 2.0 / PI) * cos(PI / (4.0 * beta)));
    else
      v = ( sin(PI * t * (1.0 - beta)) + 4.0 * beta * t * cos(PI * t * (1.0 + beta)) )
      / ( PI * t * (1.0 - (4.0 * beta * t) * (4.0 * beta * t)) );

    // store the coefficient and accumulate the energy for normalization
    h[i] = v; 
    energy += v * v;
  }
  // normalize the filter coefficients so that the total energy is 1
  double norm = sqrt(energy);

  for (size_t i = 0; i < n; i++) h[i] = h[i] / norm;
  
  // return the number of taps in the filter
  return (int)n;
}


// Whitening filter


