# Architecture and staged implementation

## Product targets
- Windows x64 standalone instrument application.
- VST3 instrument for Windows DAWs.
- MIDI 1.0 note events, pitch bend, channel pressure, sustain pedal, and 88-key performance.
- All development/build/test/package jobs execute on GitHub-hosted Windows runners. Local compilation is explicitly outside acceptance.

## Signal path

MIDI/key action -> action/hammer model -> nonlinear hammer/string contact -> stiff-string course -> bridge force/velocity -> soundboard modal bank -> cabinet/air radiation -> stereo output.

## Physical subsystems

1. **Action and hammer:** key velocity and action geometry determine hammer velocity. Felt compression is nonlinear and dissipative; contact ends when compression returns to zero. Hammer mass, felt stiffness, hysteresis, and strike position are parameters.
2. **Strings:** per-key scale data includes speaking length, linear density, tension, bending stiffness, termination loss, and frequency-dependent damping. Use a stable finite-difference stiff-string solver or a mathematically equivalent digital waveguide. The implementation must expose dispersion and inharmonicity.
3. **String courses:** key zones select one, two, or three strings. Small tuning offsets create natural beating. Shared bridge/soundboard coupling allows sympathetic interaction.
4. **Bridge and soundboard:** bridge force excites a bank of orthogonal, damped modes. A modal model is the initial real-time reduction of the plate PDE; mode frequencies, damping, coupling, and radiation gains must be parameterized.
5. **Dampers and pedals:** note-off applies damper contact; CC64 changes damper state across the instrument. Half-pedal support is a later extension.
6. **Air, cabinet, room:** analytically modeled radiation and optional algorithmic room acoustics. Room effects must not conceal a weak or incorrect source model.

## Real-time constraints
- No heap allocation, blocking locks, file I/O, or unbounded work in the audio callback.
- Preallocate voice/string state; voice stealing must be deterministic.
- Support 44.1/48/88.2/96 kHz and mono/stereo layouts.
- Parameter changes must be smoothed where discontinuities would click.
- Deterministic offline renders are required for regression tests.

## Calibration and validation
A synthetic tone is not “accurate” merely because it sounds piano-like. Acceptance needs measured reference data from an identified acoustic grand piano, parameter fitting, per-register comparisons, and blinded listening. Record source instrument, microphone position, sample rate, and measurement conditions for every reference set. Do not commit copyrighted recordings without permission.

## Stages
- Stage 0: repository, CI, buildable plugin/app shell.
- Stage 1: stable stiff-string core, numerical unit tests, MIDI voice lifecycle.
- Stage 2: nonlinear hammer contact and velocity/strike-position response.
- Stage 3: 88-key scale table and 1/2/3-string courses.
- Stage 4: bridge and soundboard modal synthesis.
- Stage 5: damper, sustain/una-corda pedals, sympathetic resonance.
- Stage 6: cabinet radiation, stereo microphone perspectives, room model.
- Stage 7: calibration tooling, reference comparison, CPU optimization.
- Stage 8: Windows installer/package, DAW compatibility, release validation.

Each stage must have a passing GitHub Actions Windows build and automated tests before proceeding.