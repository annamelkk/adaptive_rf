#include "filtering.h"
#include <math.h>

#define PI 3.14159265358979323846

size_t rrc_num_taps(unsigned int span, unsigned int sps)
{
    return (size_t)(span*sps + 1);
}

int rrc_design(float beta, unsigned int span, unsigned int sps, float *h)
{
  if (h == NULL) return -1;
  if (beta <= 0 || beta > 1) return -1;
  if (sps < 1 || span < 1 || (span*sps)%2 ) return -1;

  size_t n    = rrc_num_taps(span, sps);
  long   half = n/2;
 
  double energy = 0.0;

  for (size_t i = 0; i < n; i++)
  {
    double t = ((double)i - (double)half) / (double)sps;
    double v;

    if (fabs(t) < 1e-12)
      v = 1.0 - beta + 4 * beta / PI;
    else if (fabs(fabs(t) - 1 / (4 * beta)) < 1e-9)
      v =  (beta / sqrt(2)) * (
        (1 + 2 / PI) * sin(PI / (4 * beta))
        + (1 - 2 / PI) * cos(PI / (4 * beta)));
    else
      v = ( sin(PI * t * (1.0 - beta)) + 4.0 * beta * t * cos(PI * t * (1.0 + beta)) )
      / ( PI * t * (1.0 - (4.0 * beta * t) * (4.0 * beta * t)) );

    h[i] = (float)v; 
    energy += v * v;
  }
  for (size_t i = 0; i < n; i++)
  {
    double norm = sqrt(energy);
    h[i] = h[i] / norm;
  }
  return (int)n;
}
