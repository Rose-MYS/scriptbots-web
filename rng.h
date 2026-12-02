#ifndef SCRIPTBOTS_RNG_H
#define SCRIPTBOTS_RNG_H

#include <cstdint>

namespace rng {
void seed(std::uint32_t value);
std::uint32_t next();
double normal(double mean, double sigma);
}

#endif
