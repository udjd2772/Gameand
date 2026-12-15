# Development status

## Stage 0 — Windows project bootstrap
- [x] JUCE-based Windows standalone and VST3 project structure.
- [x] GitHub-hosted Windows 2022 configure/build workflow and artifact packaging path.
- [x] Research and architecture notes.

## Stage 1 — physical string / hammer prototype
- [x] Fixed-size state and scratch arrays; no render-thread allocation or locking in the solver.
- [x] Tension and bending-stiffness wave propagation with simply-supported end conditions.
- [x] Frequency-dependent loss with an implicit tridiagonal solve.
- [x] Nonlinear felt-hammer contact and hammer mass dynamics.
- [x] Adaptive spatial grid and internal substeps selected against a conservative explicit-wave stability bound.
- [x] MIDI note-on triggers pitch/velocity-scaled string voices; note-off increases viscous damping.
- [x] Six-voice prototype voice pool connected to the plugin audio callback.
- [x] High-register and release-path tests added.
- [x] Windows 2022 / MSVC build of Standalone and VST3 passed in Actions run [49528779208](https://github.com/udjd2772/Gameand/actions/runs/49528779208).
- [x] Physics unit-test step passed in the same Actions run.
- [ ] Listening review and CPU measurement on a real Windows host are still required.

## Current prototype limitations
- The six-voice pool is a listening/debugging limit, not the intended final piano polyphony.
- The key-to-string scale is provisional. String length, tension, linear density, bending stiffness, hammer felt parameters, and velocity mapping need calibration against measured piano data.
- The audio output currently uses a provisional gain/soft clip on bridge-proximal string velocity. It is not yet a physical bridge, soundboard, or radiated acoustic-pressure model.
- Sustain pedal, una-corda, damper contact, sympathetic string coupling, multi-string courses, bridge impedance, soundboard modes, cabinet radiation, and room response are not yet implemented.
- The upper register uses a coarser adaptive spatial grid where required for stability; high-frequency modal accuracy must be measured and improved.

## Listening build
The versioned listening build is **v0.1.0-alpha.1**. Download the `Gameand-Windows-x64` artifact from [Actions run 49528779208](https://github.com/udjd2772/Gameand/actions/runs/49528779208). The artifact is temporary and expires on 2026-12-29. See [docs/LISTENING_TEST.md](LISTENING_TEST.md) for the listening procedure and report low/middle/high notes, soft/strong velocities, release, chords, CPU use, and dropouts.

## Truthful completion criteria
A successful CMake build proves compilation only. A successful unit test proves only the assertions it executes. Neither proves acoustic equivalence to a grand piano. Acoustic validation requires reference measurements, modal/partial/decay comparisons, listening tests, CPU profiling, and documented parameter provenance.

No recorded piano audio, multisamples, SoundFonts, prerecorded wavetables, or convolution impulse responses are used as musical tone sources.

## Release policy
Each public test or stable build receives a distinct semantic version and a matching entry in [RELEASES.md](../RELEASES.md). The repository README links the latest version, its build/test run, and its download location. Alpha builds are explicitly marked as test builds; stable releases require broader acoustic validation and user listening review.
