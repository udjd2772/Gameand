# Gameand — physical piano instrument

Gameand is a Windows x64 / MSVC piano-synthesis project. Its current source branch builds a JUCE Standalone application and VST3 instrument. The instrument is generated from mechanical states rather than a piano recording.

<badge>Engineering candidate — not listening-approved</badge>

## Current verified candidate

- Source branch: `physics/soundboard-modal-redesign`
- Pull request: [#4](https://github.com/udjd2772/Gameand/pull/4), open against `main`.
- Windows Push #1026: [run 50533605146](https://github.com/udjd2772/Gameand/actions/runs/50533605146) — Windows x64/MSVC Standalone/VST3 build, CTest 19/19, artifact collection/upload passed.
- Windows PR #1029: [run 50533734170](https://github.com/udjd2772/Gameand/actions/runs/50533734170) — Windows x64/MSVC Standalone/VST3 build, CTest 19/19, artifact upload and candidate Release passed.
- Candidate Release: [candidate-build-1029](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1029).
- Windows ZIP: [Gameand-1029-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1029/Gameand-1029-Windows-x64.zip).
- PR Actions artifact digest: `sha256:e91cabaa9eefe2f555bdd63deb207a344b93080652af8cd546c0c5a19f220261`.
- Stage 40 refined 660-DOF solver metrics: max relative generalized residual 1.42786e-7; mass norm error 3.95239e-14; mass orthogonality error 2.63378e-8; refined/coarse eigenvalue increase -0.1021%. Production 140-DOF solver remains at 3.42941e-10 max relative residual.
- **Stage 41 verification pending:** add a non-diagonal 10×10 analytic SPD generalized eigen regression; no binary from this new test change is accepted until Windows CTest is complete.

CI success proves only the named build and numerical regressions. It does not constitute acoustic or listening approval.

## Active engine

The processor supports the A0–C8 note range. Each note is prepared off the audio thread as a one-, two-, or three-string course with shared hammer contact, nonlinear felt response, a course bridge coordinate, and register-specific string parameters.

All active notes interact with one shared, two-dimensional orthotropic soundboard:

- An 8×6 structured C1 Hermite plate mesh.
- Four degrees of freedom per node: transverse displacement, two slopes and the mixed derivative.
- Coupled orthotropic Kirchhoff–Love bending stiffness with the full cross-terms.
- Explicit clamped-perimeter constraints for the current generic plate geometry.
- A mass-normalized FP64 generalized eigenbasis with 48 modes at 48 kHz.
- Eight spatial bridge-force and response ports.
- An exact zero-order-hold (ZOH) state transition propagating both displacement and physical velocity.
- Separate midpoint displacement and interval-average force-conjugate velocity maps. The interval-average value is used for discrete port-work accounting.
- A baffled front-face radiation approximation with propagation delay.

The current board uses a generic rectangular spruce parameter set. Its dimensions, support conditions, modal shapes and radiation are not a measurement-derived fit to a named piano.

## Windows build

The CI workflow uses Visual Studio 2022 x64:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure --verbose --parallel 2
```

The authoritative workflow is [Windows Build and Test](https://github.com/udjd2772/Gameand/actions/workflows/windows.yml).

## Current numerical evidence

The production plate regression reports 48 modes, 252 full degrees of freedom and 140 free degrees of freedom. The maximum relative generalized-eigenpair residual is (3.42941\times10^{-10}); maximum mass-normalization error is (3.64153\times10^{-14}); maximum mass-orthogonality error is (3.02964\times10^{-15}).

The actual JUCE MIDI A4 course-bridge estimate is 440.285 Hz, within the unchanged ±1% source-pitch gate. Radiated-pressure periodicity is a separate acoustic-output diagnostic and is not substituted for the source-pitch test.

## Remaining acceptance work

A production-ready piano still requires an identified instrument's measured board geometry and modal data, bridge mobility/admittance, calibrated string and hammer parameters, validated case/lid and rear-side radiation, and listening assessment. The current candidate is **not approved for listening or musical use**.

See [current status](docs/STATUS.md), [architecture](docs/ARCHITECTURE.md), [research traceability](docs/RESEARCH_TRACEABILITY.md), and [listening procedure](docs/LISTENING_TEST.md).
