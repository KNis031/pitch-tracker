// Tests for pitch/units.h.

#include "pitch/units.h"

#include <catch2/catch_message.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <limits>

using Catch::Matchers::WithinAbs;

TEST_CASE("cents of known intervals", "[units]") {
    CHECK(pitch::cents(440.0f, 440.0f) == 0.0f);
    CHECK_THAT(pitch::cents(880.0f, 440.0f), WithinAbs(1200.0, 1e-3));    // octave up
    CHECK_THAT(pitch::cents(220.0f, 440.0f), WithinAbs(-1200.0, 1e-3));   // octave down
    CHECK_THAT(pitch::cents(466.16376f, 440.0f), WithinAbs(100.0, 1e-3)); // semitone (A#4)
    CHECK_THAT(pitch::cents(659.25511f, 440.0f), WithinAbs(700.0, 1e-3)); // fifth (E5)
}

TEST_CASE("shift_cents of known intervals", "[units]") {
    CHECK(pitch::shift_cents(440.0f, 0.0f) == 440.0f);
    CHECK_THAT(pitch::shift_cents(440.0f, 1200.0f), WithinAbs(880.0, 1e-3));
    CHECK_THAT(pitch::shift_cents(440.0f, -1200.0f), WithinAbs(220.0, 1e-3));
    CHECK_THAT(pitch::shift_cents(440.0f, 100.0f), WithinAbs(466.16376, 1e-3));
}

TEST_CASE("cents and shift_cents are inverses", "[units]") {
    const float f = GENERATE(27.5f, 440.0f, 4186.0f); // A0, A4, C8: the piano range
    const float c = GENERATE(-2400.0f, -50.0f, -0.1f, 0.1f, 50.0f, 2400.0f);

    CAPTURE(f, c);
    CHECK_THAT(pitch::cents(pitch::shift_cents(f, c), f), WithinAbs(c, 1e-3));
}

TEST_CASE("cents returns NaN for NaN or non-positive input", "[units]") {
    constexpr float kNaN = std::numeric_limits<float>::quiet_NaN();
    CHECK(std::isnan(pitch::cents(kNaN, 440.0f)));
    CHECK(std::isnan(pitch::cents(440.0f, kNaN)));
    CHECK(std::isnan(pitch::cents(0.0f, 440.0f)));
    CHECK(std::isnan(pitch::cents(440.0f, 0.0f)));
    CHECK(std::isnan(pitch::cents(-440.0f, 440.0f)));
}
