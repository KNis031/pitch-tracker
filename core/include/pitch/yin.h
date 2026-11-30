#pragma once

#include <span>

namespace pitch {

// Estimate f0 of one frame with YIN (de Cheveigné & Kawahara, 2002).
// Mirrors python/yin_ref.py:yin.
//
// frame:      mono samples; frame size >= ceil(sr / fmin) + 2.
// sr:         sample rate in Hz; sr > 0.
// fmin, fmax: search range in Hz; fmin > 0; fmax > 0; fmax <= sr/2; fmax > fmin.
// threshold:  absolute threshold on d'(tau); threshold > 0.
// throws:     std::invalid_argument: if any precondition above is violated.
//
// Returns f0 in Hz, or NaN if the frame is silent, unvoiced or f0 outside [fmin, fmax].
float yin(std::span<const float> frame, float sr, float fmin, float fmax, float threshold = 0.1f);

} // namespace pitch
