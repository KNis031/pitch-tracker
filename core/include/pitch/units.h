#pragma once

namespace pitch {
// Interval from ref to f in cents (1200 per octave). Positive if f is higher.
// NaN if f or ref is NaN or <= 0.
float cents(float f, float ref);
// f shifted by c cents (negative = down).
float shift_cents(float f, float c);
} // namespace pitch
