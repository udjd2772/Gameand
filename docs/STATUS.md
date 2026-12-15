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
- [ ] Latest Windows Actions build and tests must pass before the prototype is considered build-verified.
- [ ] Listening review and CPU measurement on a real Windows host are still required.

## Current prototype limitations
- The six-voice pool is a listening/debugging limit, not the intended final piano polyphony.
- The key-to-string scale is provisional. String length, tension, linear density, bending stiffness, hammer felt parameters, and velocity mapping need calibration against measured piano data.
- The audio output currently uses a provisional gain/soft clip on bridge-proximal string velocity. It is not yet a physical bridge, soundboard, or radiated acoustic-pressure model.
- Sustain pedal, una-corda, damper contact, sympathetic string coupling, multi-string courses, bridge impedance, soundboard modes, cabinet radiation, and room response are not yet implemented.
- The upper register uses a coarser adaptive spatial grid where required for stability; high-frequency modal accuracy must be measured and improved.

## Listening build
The Windows workflow builds both Standalone and VST3 and uploads the `Gameand-Windows-x64` artifact. Use the Standalone build with a MIDI input device, or load the VST3 in a DAW and route MIDI to it. Compare single notes and chords across low, middle, and high registers; test soft/strong velocities and note release; monitor CPU use and audio dropouts. Record the build run and machine/audio settings with any review.

## Truthful completion criteria
A successful CMake build proves compilation only. A successful unit test proves only the assertions it executes. Neither proves acoustic equivalence to a grand piano. Acoustic validation requires reference measurements, modal/partial/decay comparisons, listening tests, CPU profiling, and documented parameter provenance.

No recorded piano audio, multisamples, SoundFonts, prerecorded wavetables, or convolution impulse responses are used as musical tone sources.
