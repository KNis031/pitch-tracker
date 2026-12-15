# pitch-tracker

[![CI](https://github.com/KNis031/pitch-tracker/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/KNis031/pitch-tracker/actions/workflows/ci.yml)

Real-time pitch tracker and tuner. A from-scratch C++ implementation of the YIN pitch-detection
algorithm (de Cheveigné & Kawahara, 2002), developed against a NumPy reference and unit-tested
headlessly.

**Status:** the core YIN library is done (milestone B1). Every tested pitch from 50 Hz to 1 kHz
is detected within 1 cent (worst case 0.08 cents), and the C++ version matches the Python
reference to within 0.0002 cents.

**Roadmap:** a JUCE tuner plugin (note + cents display) next, then a small neural network
compared against YIN on accuracy and latency.

## Repository layout

```
core/      C++20 library (no JUCE, no audio I/O) + Catch2 tests
  include/pitch/yin.h     pitch::yin(): YIN f0 estimate for one frame, contract documented here
  include/pitch/units.h   cents / frequency conversions
python/    NumPy reference implementation (yin_ref.py) and a librosa comparison
```

## Build and run the tests

Requires CMake ≥ 3.22 and a C++20 compiler. Catch2 is fetched automatically.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Python reference

Requires Python ≥ 3.10. A virtual environment is recommended (and required for `pip install`
with Homebrew Python on macOS).

```sh
cd python
python -m venv .venv && source .venv/bin/activate
pip install -r requirements-dev.txt
python check_librosa.py   # sine sweep: yin_ref vs librosa vs ground truth, in cents
```
