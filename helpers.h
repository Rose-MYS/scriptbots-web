#ifndef HELPERS_H
#define HELPERS_H
#include "rng.h"
#include <math.h>

// Uniform random fraction using the 24 significant bits of a float.
inline float randf(float a, float b) {
    const float fraction = (rng::next() >> 8) * (1.0f / 16777216.0f);
    return (b-a)*fraction + a;
}

inline int randi(int a, int b) {
    return a + static_cast<int>(rng::next() % (b-a));
}

inline double randn(double mu, double sigma) {
    return rng::normal(mu, sigma);
}

//cap value between 0 and 1
inline float cap(float a){ 
	if (a<0) return 0;
	if (a>1) return 1;
	return a;
}
#endif