#pragma once

#include <span>

namespace pitch {

// Tolerance, in cents, around [fmin, fmax] within which yin() may still return an estimate.
// Absorbs float rounding of f0 at the range edges; see the return-value notes on yin().
inline constexpr float kRangeToleranceCents = 0.1f;

// Estimate f0 of one frame with YIN (de Cheveigné & Kawahara, 2002).
// Mirrors python/yin_ref.py:yin.
//
// frame:      mono samples; frame size >= ceil(sr / fmin) + 2.
// sr:         sample rate in Hz; sr > 0.
// fmin, fmax: search range in Hz; fmin > 0; fmax > 0; fmax <= sr/2; fmax > fmin.
// threshold:  absolute threshold on d'(tau); threshold >= 0.
// throws:     std::invalid_argument: if any precondition above is violated.
//
// Returns f0 in Hz, or NaN if the frame is silent or unvoiced. For a periodic frame with
// true fundamental f:
//   - f in [fmin, fmax] (inclusive): f is detected.
//   - f within kRangeToleranceCents outside fmin or fmax: either NaN or a correct estimate.
//     This band absorbs float rounding at the edges; which one you get is unspecified.
//   - f further below fmin: NaN.
//   - f further above fmax: NaN, or a subharmonic (f/2, f/3, ...) that lies in
//     [fmin, fmax] (YIN's octave error; accuracy degrades far above fmax).
//     Choose fmax above the highest expected pitch.
float yin(std::span<const float> frame, float sr, float fmin, float fmax, float threshold = 0.1f);

} // namespace pitch
