# Development status

## Stage 0 — Windows project bootstrap
- [x] JUCE-based Windows standalone and VST3 project structure.
- [x] GitHub-hosted Windows 2022 configure/build and artifact upload verified.
- [x] Research and architecture notes.

## Stage 1 — first physical string solver prototype
- [x] Fixed-size, allocation-free stiff-string state arrays.
- [x] Centered finite-difference propagation with tension and bending stiffness.
- [x] Frequency-dependent loss terms (sigma0 / sigma1).
- [x] Nonlinear felt-hammer contact prototype with hammer mass, velocity, compression exponent, and contact damping.
- [x] Explicit stability guard rejects parameter/sample-rate combinations outside the conservative bound.
- [x] Windows CI unit-test target added for finite output, nonzero hammer-to-string energy transfer, reset behavior, and invalid geometry.
- [ ] Windows CI must pass for the new solver before this stage is considered verified.
- [ ] Solver is not yet connected to the plugin's MIDI voice path.
- [ ] Single-string prototype only: string courses, bridge, soundboard, dampers, pedals, sympathetic coupling, and radiation remain unimplemented.

## Truthful completion criteria

A successful CMake build proves compilation only. A successful unit test proves only the assertions it executes. Neither proves acoustic equivalence to a grand piano. Acoustic validation requires reference measurements, modal/partial/decay comparisons, listening tests, and documented parameter provenance.

No recorded piano audio, multisamples, SoundFonts, or prerecorded wavetables are used as musical tone sources.
