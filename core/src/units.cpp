#include "pitch/units.h"

#include <cmath>
#include <limits>

namespace pitch {

float cents(float f, float ref) {
    if (f <= 0.0f || ref <= 0.0f) {
        return std::numeric_limits<float>::quiet_NaN();
    }
    return 1200.0f * std::log2(f / ref);
}

float shift_cents(float f, float c) {
    return f * std::pow(2.0f, c / 1200.0f);
}
} // namespace pitch
