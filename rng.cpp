#include "dmath.h"
#include "rng.h"

#include <cmath>

namespace {
std::uint64_t state = 0;
constexpr std::uint64_t increment = 1442695040888963407ULL;
bool hasSpare = false;
float spare = 0;
}

namespace rng {
// PCG32 XSH-RR, with one fixed odd stream increment.
std::uint32_t next() {
    const std::uint64_t previous = state;
    state = previous * 6364136223846793005ULL + increment;
    const auto bits = static_cast<std::uint32_t>(((previous >> 18) ^ previous) >> 27);
    const auto rotation = static_cast<unsigned>(previous >> 59);
    return (bits >> rotation) | (bits << ((32 - rotation) & 31));
}

void seed(std::uint32_t value) {
    state = increment + value;
    next();
    hasSpare = false;
}

double normal(double mean, double sigma) {
    // Preserve the original polar method and the precision of its cached sample.
    if (hasSpare) {
        hasSpare = false;
        return spare * sigma + mean;
    }
    double x, y, radius;
    do {
        x = 2.0 * (next() / 4294967296.0) - 1.0;
        y = 2.0 * (next() / 4294967296.0) - 1.0;
        radius = x*x + y*y;
    } while (radius >= 1.0 || radius == 0.0);
    const double scale = std::sqrt(-2.0 * dmath::log(radius) / radius);
    spare = static_cast<float>(x * scale);
    hasSpare = true;
    return y * scale * sigma + mean;
}
}
