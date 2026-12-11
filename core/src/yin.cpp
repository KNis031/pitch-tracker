#include "pitch/yin.h"
#include "pitch/units.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

// YIN, de Cheveigné & Kawahara (2002), "YIN, a fundamental frequency estimator for speech and
// music", JASA 111(4). Port of python/yin_ref.py; step numbers below follow the paper.

namespace pitch {
namespace {
// Returned for silent, unvoiced or out-of-range frames.
constexpr float kNaN = std::numeric_limits<float>::quiet_NaN();

// Frame is unvoiced if the best d'(tau) >= kUnvoicedRatio * threshold.
// Own heuristic, not from the paper (which always returns an estimate).
constexpr int kUnvoicedRatio = 3;

// d(tau) and d'(tau) for consecutive lags, index j <-> lag tau_min + j.
struct CmndResult {
    std::vector<float> d;
    std::vector<float> d_prime;
};

void validate_args(float sr, float fmin, float fmax, float threshold) {
    if (fmax <= 0 || fmin <= 0 || sr <= 0) {
        throw std::invalid_argument("sr, fmin and fmax must be greater than 0");
    }
    if (threshold < 0) {
        throw std::invalid_argument("threshold must be greater than or equal to 0");
    }
    if (fmin >= fmax) {
        throw std::invalid_argument("fmax must be greater than fmin");
    }
    if (2.0f * fmax > sr) {
        throw std::invalid_argument("fmax must be at most sr / 2 (Nyquist)");
    }
}

// True if every sample is exactly zero. Then d = 0 for all lags and d' = 0/0, so YIN is undefined.
bool is_silent(std::span<const float> window) {
    return std::ranges::all_of(window, [](float x) { return x == 0.0f; });
}

// Step 2: difference function d(tau), eq. (6), with a fixed window of w_len samples.
// Compares frame[0, w_len) with frame[tau, tau + w_len); needs w_len + tau samples.
float difference(std::span<const float> frame, std::size_t tau, std::size_t w_len) {
    float d = 0.0f;
    for (std::size_t i = 0; i < w_len; i++) {
        const float diff = frame[i] - frame[i + tau];
        d += diff * diff;
    }
    return d;
}

// Step 3: cumulative mean normalized difference d'(tau), eq. (8), for lags
// tau_min .. tau_min + tau_len - 1. The mean in eq. (8) runs over all lags from 1, so
// d(1) .. d(tau_min - 1) are summed first even though they are not returned.
CmndResult cumulative_mean_normalized_difference(std::span<const float> frame, std::size_t tau_min,
                                                 std::size_t w_len, std::size_t tau_len) {
    std::vector<float> d(tau_len);
    std::vector<float> d_prime(tau_len);
    float running_sum = 0.0f;
    for (std::size_t i = 1; i < tau_min; i++) {
        running_sum += difference(frame, i, w_len);
    }

    for (std::size_t j = 0; j < tau_len; j++) {
        const std::size_t tau = tau_min + j;
        d[j] = difference(frame, tau, w_len);
        running_sum += d[j];
        d_prime[j] = d[j] * static_cast<float>(tau) / running_sum;
    }
    return CmndResult{std::move(d), std::move(d_prime)};
}

// Step 4: absolute threshold (Sec. II.D). Index of the first local minimum of d' below
// threshold, tested against both neighbours, so the first and last index are never returned.
// nullopt if there is none.
std::optional<std::size_t> absolute_threshold(std::span<const float> d_prime, float threshold) {
    for (std::size_t j = 0; j < d_prime.size(); j++) {
        // Candidate is j - 1, with neighbours j - 2 and j.
        if (j > 1 && d_prime[j - 1] < threshold && d_prime[j] >= d_prime[j - 1] &&
            d_prime[j - 2] > d_prime[j - 1]) {
            return j - 1;
        }
    }
    return std::nullopt;
}

// Fallback for step 4 when no dip is below threshold: index of the global minimum of d'.
std::size_t global_min(std::span<const float> d_prime) {
    const auto min_it = std::ranges::min_element(d_prime);
    return static_cast<std::size_t>(std::distance(d_prime.begin(), min_it));
}

// Step 5: parabolic interpolation (Sec. II.E). Vertex abscissa of the parabola through
// (x-1, y_left), (x, y_mid), (x+1, y_right). Returns x unchanged if the parabola has no
// minimum or the vertex lies >= 1 sample from x (the points do not bracket a minimum).
float parabolic_interpolation(std::size_t x, float y_left, float y_mid, float y_right) {
    const float denom = (y_left - 2.0f * y_mid + y_right);
    if (denom <= 0.0f) {
        return static_cast<float>(x);
    }
    const float shift = 0.5f * (y_left - y_right) / denom;
    if (std::abs(shift) < 1.0f) {
        return static_cast<float>(x) + shift;
    }
    return static_cast<float>(x);
}
} // namespace

float yin(std::span<const float> frame, float sr, float fmin, float fmax, float threshold) {
    validate_args(sr, fmin, fmax, threshold);

    // Lags are extended by one on each side (ext_tau_min .. ext_tau_max) so every candidate
    // in [tau_min, tau_max] has two neighbours for the local-min test and the interpolation.
    // The Nyquist check guarantees tau_min >= 2, so tau_min - 1 cannot underflow.
    const std::size_t tau_min = static_cast<std::size_t>(std::floor(sr / fmax));
    const std::size_t tau_max = static_cast<std::size_t>(std::ceil(sr / fmin));
    const auto ext_tau_min = tau_min - 1;
    const auto ext_tau_max = tau_max + 1;
    if (frame.size() < ext_tau_max + 1) {
        throw std::invalid_argument("frame must have at least tau_max + 2 samples");
    }

    const std::size_t w_len = frame.size() - ext_tau_max;
    if (is_silent(frame.first(w_len))) {
        return kNaN;
    }

    const std::size_t ext_tau_len = ext_tau_max - ext_tau_min + 1;

    const auto [d, d_prime] =
        cumulative_mean_normalized_difference(frame, ext_tau_min, w_len, ext_tau_len);
    const std::optional<std::size_t> dip_idx = absolute_threshold(d_prime, threshold);
    const std::size_t best_idx = dip_idx ? *dip_idx : global_min(d_prime);

    // Unvoiced: even the best dip is not periodic enough.
    if (d_prime[best_idx] >= threshold * kUnvoicedRatio) {
        return kNaN;
    }

    // Global min at an extra lag: d' still falling at the edge, f0 outside [fmin, fmax].
    if (best_idx == 0 || best_idx == ext_tau_len - 1) {
        return kNaN;
    }

    // Interpolate on raw d, not d', since d' biases the vertex (Sec. II.E).
    const float tau0 = parabolic_interpolation(ext_tau_min + best_idx, d[best_idx - 1], d[best_idx],
                                               d[best_idx + 1]);
    const float f0 = sr / tau0;
    if (f0 > shift_cents(fmax, kRangeToleranceCents) ||
        f0 < shift_cents(fmin, -kRangeToleranceCents)) {
        return kNaN;
    }

    return f0;
}
} // namespace pitch
