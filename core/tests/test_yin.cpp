// Tests for pitch::yin, organised by the contract in pitch/yin.h.
//
// Tags: every test has [yin], plus one group tag:
//   [voiced]    periodic input inside [fmin, fmax] is detected accurately
//   [unvoiced]  silence / noise returns NaN
//   [range]     behaviour at and beyond the fmin / fmax edges
//   [args]      argument validation
// Run a group with e.g.  ./build/core/core_tests "[range]"

#include "pitch/units.h"
#include "pitch/yin.h"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>
#include <catch2/matchers/catch_matchers_templated.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr float kSr = 44100.0f;
constexpr std::size_t kFrame = 2048;
constexpr float kFmin = 50.0f;
constexpr float kFmax = 1000.0f;
constexpr float kAccuracyCents = 1.0f;
// Shortest frame yin() accepts for kSr / kFmin (see pitch/yin.h).
const std::size_t kMinFrame = static_cast<std::size_t>(std::ceil(kSr / kFmin)) + 2;

// CHECK_THAT(f0, WithinCents(ref, tol)): f0 is within tol cents of ref. NaN never matches.
struct WithinCentsMatcher : Catch::Matchers::MatcherGenericBase {
    WithinCentsMatcher(float ref, float tol) : m_ref(ref), m_tol(tol) {}
    bool match(float f) const { return std::abs(pitch::cents(f, m_ref)) < m_tol; }
    std::string describe() const override {
        std::ostringstream ss;
        ss << "is within " << m_tol << " cent(s) of " << m_ref << " Hz";
        return ss.str();
    }

  private:
    float m_ref, m_tol;
};

WithinCentsMatcher WithinCents(float ref, float tol) {
    return WithinCentsMatcher(ref, tol);
}

// True if f0 is within tol cents of a subharmonic freq / n (n = 2, 3, ...) in [kFmin, freq / 2].
bool is_subharmonic(float f0, float freq, float tol = kAccuracyCents) {
    for (int n = 2; freq / static_cast<float>(n) >= kFmin; ++n) {
        if (WithinCents(freq / static_cast<float>(n), tol).match(f0)) {
            return true;
        }
    }
    return false;
}

std::vector<float> sine(float freq, float amp = 0.5f, float phase = 0.0f, std::size_t n = kFrame,
                        float sr = kSr) {
    std::vector<float> y(n);
    const double w = 2.0 * std::numbers::pi * freq / sr;
    for (std::size_t i = 0; i < n; ++i)
        y[i] = amp * static_cast<float>(
                         std::sin(w * static_cast<double>(i) + static_cast<double>(phase)));
    return y;
}

std::vector<float> noise(unsigned int seed, float amp = 0.5f, std::size_t n = kFrame) {
    std::vector<float> y(n);
    std::mt19937 mt(seed);
    std::normal_distribution<float> d(0.0f, amp);
    for (std::size_t i = 0; i < n; ++i) {
        y[i] = d(mt);
    }
    return y;
}

std::vector<float> silence(std::size_t n = kFrame) {
    return std::vector<float>(n, 0.0f);
}

// Sum of harmonics k * f0 for k = 1, 2, ..., where amps[k - 1] is the amplitude of harmonic k.
// An amplitude of 0 leaves that harmonic out (e.g. amps[0] = 0: missing fundamental).
std::vector<float> harmonic_tone(float f0, std::span<const float> amps, std::size_t n = kFrame) {
    std::vector<float> y(n, 0.0f);
    for (std::size_t k = 0; k < amps.size(); ++k) {
        const auto partial = sine(f0 * static_cast<float>(k + 1), amps[k], 0.0f, n);
        for (std::size_t i = 0; i < n; ++i) {
            y[i] += partial[i];
        }
    }
    return y;
}

struct HarmonicCase {
    const char* name;
    std::vector<float> amps;
};
} // namespace

// ---------------------------------------------------------------------------
// [voiced]: f in [fmin, fmax] is detected
// ---------------------------------------------------------------------------

// Equal steps in cents, so every octave is covered equally densely. The last point is clamped
// to fmax, so both edges are included.
TEST_CASE("detects sines from fmin to fmax within 1 cent", "[yin][voiced]") {
    constexpr float kStepCents = 10.0f;
    const int n_steps = static_cast<int>(std::ceil(pitch::cents(kFmax, kFmin) / kStepCents));
    const int k = GENERATE_COPY(range(0, n_steps + 1));
    const float freq =
        std::min(pitch::shift_cents(kFmin, static_cast<float>(k) * kStepCents), kFmax);
    const float f0 = pitch::yin(sine(freq), kSr, kFmin, kFmax);

    CAPTURE(freq, f0);
    CHECK_THAT(f0, WithinCents(freq, kAccuracyCents));
}

// d' is normalised, so loudness must not matter, and quiet input must not count as silence.
TEST_CASE("detection does not depend on amplitude", "[yin][voiced]") {
    const float amp = GENERATE(1e-6f, 0.01f, 0.5f, 1.0f);
    const float freq = 440.0f;
    const float f0 = pitch::yin(sine(freq, amp), kSr, kFmin, kFmax);

    CAPTURE(amp, f0);
    CHECK_THAT(f0, WithinCents(freq, kAccuracyCents));
}

// Phase matters most at low f0: at fmin the analysis window holds only ~1.3 periods.
TEST_CASE("detection does not depend on starting phase", "[yin][voiced]") {
    const float freq = GENERATE(kFmin, 440.0f, kFmax);
    const int step = GENERATE(range(0, 12)); // 12 phases, 30 degrees apart
    const float phase = static_cast<float>(step) * 2.0f * std::numbers::pi_v<float> / 12.0f;
    const float f0 = pitch::yin(sine(freq, 0.5f, phase), kSr, kFmin, kFmax);

    CAPTURE(freq, phase, f0);
    CHECK_THAT(f0, WithinCents(freq, kAccuracyCents));
}

// YIN must report the fundamental (the common period of all partials), not the strongest partial.
TEST_CASE("detects the fundamental of harmonic tones", "[yin][voiced]") {
    const float freq = GENERATE(82.41f, 220.0f, 440.0f);
    const auto tone = GENERATE(values<HarmonicCase>({
        {"decaying harmonics", {0.5f, 0.25f, 0.125f}},
        {"2nd harmonic stronger than fundamental", {0.2f, 0.6f, 0.2f}},
        {"missing fundamental", {0.0f, 0.4f, 0.3f, 0.2f}},
    }));
    const float f0 = pitch::yin(harmonic_tone(freq, tone.amps), kSr, kFmin, kFmax);

    CAPTURE(tone.name, freq, f0);
    CHECK_THAT(f0, WithinCents(freq, kAccuracyCents));
}

// ---------------------------------------------------------------------------
// [unvoiced]: no periodicity -> NaN
// ---------------------------------------------------------------------------

TEST_CASE("returns NaN for silence", "[yin][unvoiced]") {
    const float f0 = pitch::yin(silence(), kSr, kFmin, kFmax);

    CAPTURE(f0);
    CHECK(std::isnan(f0));
}

TEST_CASE("returns NaN for white noise", "[yin][unvoiced]") {
    const unsigned int seed = GENERATE(range(0u, 10u));
    const float f0 = pitch::yin(noise(seed), kSr, kFmin, kFmax);

    CAPTURE(seed, f0);
    CHECK(std::isnan(f0));
}

// ---------------------------------------------------------------------------
// [range]: edges of [fmin, fmax]
// ---------------------------------------------------------------------------

// Clearly below fmin (more than the tolerance band) -> NaN.
TEST_CASE("returns NaN below fmin", "[yin][range]") {
    const float freq =
        GENERATE(range(10.f, kFmin - 1.0f, 5.0f),
                 values({pitch::shift_cents(kFmin, -2.0f * pitch::kRangeToleranceCents)}));
    const float f0 = pitch::yin(sine(freq), kSr, kFmin, kFmax);

    CAPTURE(freq, f0);
    CHECK(std::isnan(f0));
}

// Inside the +-kRangeToleranceCents band around each edge the outcome is unspecified, but it
// must be NaN or a correct estimate, never a wrong number.
TEST_CASE("within the edge tolerance band returns NaN or a correct estimate", "[yin][range]") {
    const float edge = GENERATE(kFmin, kFmax);
    const float side = GENERATE(-1.0f, 1.0f); // below / above the edge
    const float fraction = GENERATE(0.25f, 0.5f, 0.75f);
    const float freq = pitch::shift_cents(edge, side * fraction * pitch::kRangeToleranceCents);
    const float f0 = pitch::yin(sine(freq), kSr, kFmin, kFmax);

    CAPTURE(edge, side, fraction, freq, f0);
    CHECK((std::isnan(f0) || WithinCents(freq, kAccuracyCents).match(f0)));
}

// Clearly above fmax -> NaN, or YIN's octave error: a subharmonic f/n inside the range.
// Checked up to 4 * fmax (f/2 .. f/4); around 10 * fmax the subharmonic drifts past 1 cent.
TEST_CASE("returns NaN or a subharmonic above fmax", "[yin][range]") {
    constexpr float kStepCents = 25.0f;
    const float start = pitch::shift_cents(kFmax, 2.0f * pitch::kRangeToleranceCents);
    const int k = GENERATE(range(0, 2 * 1200 / 25 + 1)); // two octaves in kStepCents steps
    const float freq = pitch::shift_cents(start, static_cast<float>(k) * kStepCents);
    const float f0 = pitch::yin(sine(freq), kSr, kFmin, kFmax);

    CAPTURE(freq, f0);
    CHECK((std::isnan(f0) || is_subharmonic(f0, freq)));
}

// ---------------------------------------------------------------------------
// [args]: preconditions from pitch/yin.h
// ---------------------------------------------------------------------------

TEST_CASE("validates arguments", "[yin][args]") {
    const auto y = sine(440.0f);
    SECTION("fmax <= 0 throws") {
        REQUIRE_THROWS_AS(pitch::yin(y, kSr, kFmin, 0.0f), std::invalid_argument);
    }
    SECTION("fmin <= 0 throws") {
        REQUIRE_THROWS_AS(pitch::yin(y, kSr, 0.0f, kFmax), std::invalid_argument);
    }
    SECTION("sr <= 0 throws") {
        REQUIRE_THROWS_AS(pitch::yin(y, 0.0f, kFmin, kFmax), std::invalid_argument);
    }
    SECTION("threshold < 0 throws") {
        REQUIRE_THROWS_AS(pitch::yin(y, kSr, kFmin, kFmax, -1.0f), std::invalid_argument);
    }
    SECTION("fmin >= fmax throws") {
        REQUIRE_THROWS_AS(pitch::yin(y, kSr, kFmin, kFmin), std::invalid_argument);
    }
    SECTION("fmax above Nyquist throws") {
        REQUIRE_THROWS_AS(pitch::yin(y, kSr, kFmin, (kSr / 2.0f) + 1.0f), std::invalid_argument);
    }
    SECTION("frame of exactly the minimum length is accepted") {
        REQUIRE_NOTHROW(pitch::yin(sine(440.0f, 0.5f, 0.0f, kMinFrame), kSr, kFmin, kFmax));
    }
    SECTION("frame one sample shorter than the minimum throws") {
        REQUIRE_THROWS_AS(pitch::yin(sine(440.0f, 0.5f, 0.0f, kMinFrame - 1), kSr, kFmin, kFmax),
                          std::invalid_argument);
    }
}
