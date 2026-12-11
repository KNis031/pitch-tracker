# Devlog

**2026-11-10**: NumPy YIN reference (`python/yin_ref.py`) done: steps 1–5, unvoiced/silence handling; sine sweep 60–900 Hz within 0.01 c. Found librosa's +1–22 c bias: its difference function zero-pads past the frame (adds energy of the last τ samples). Added ruff.
Next: Catch2 via FetchContent, port YIN to C++ in `core/`, sine tests in ctest (B1).
Blocking: nothing.

**2026-12-11**: B1 done (PR #3 merged). C++ YIN in `core/` matches the Python reference to < 0.0002 c, with a documented contract in `yin.h` (0.1 c edge tolerance, octave error above fmax) plus `pitch/units.h`; 14 Catch2 tests incl. missing fundamental. Tried double accumulators: no gain; the remaining ≤ 0.08 c error is parabolic-interpolation bias.
Next: B2, GitHub Actions CI (macOS/Ubuntu/Windows) running ctest, badge in README.
Blocking: nothing.
