# Gameand — physical piano instrument

Gameand is a Windows x64 / MSVC piano-synthesis project. Its current source branch builds a JUCE Standalone application and VST3 instrument. The instrument is generated from mechanical states rather than a piano recording.

<badge>Engineering candidate — not listening-approved</badge>

## Current verified candidate

- Source branch: `physics/soundboard-modal-redesign`
- Source commit: `94e7146daf44722abb35db7279904aa2dde10017`
- Pull request: [#4](https://github.com/udjd2772/Gameand/pull/4), open against `main`
- Windows PR validation: [run #1014](https://github.com/udjd2772/Gameand/actions/runs/50512677732) — build passed, CTest 19/19 passed, ZIP uploaded and candidate release published.
- Windows push validation: [run #1013](https://github.com/udjd2772/Gameand/actions/runs/50512673960) — build passed, CTest 19/19 passed and ZIP uploaded.
- Candidate ZIP: [Gameand-1014-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1014/Gameand-1014-Windows-x64.zip).

CI success proves the named build and numerical regressions only. It does not constitute listening approval.

## Active engine

The processor supports the A0–C8 note range. Each note is prepared off the audio thread as a one-, two-, or three-string course with shared hammer contact, nonlinear felt response, a course bridge coordinate, and register-specific string parameters.

All active notes interact with one shared, two-dimensional orthotropic soundboard:

- A structured 8×6 rectangular plate mesh.
- Four C1 Hermite degrees of freedom per node: transverse displacement and its two slopes and mixed derivative.
- Coupled orthotropic Kirchhoff–Love bending stiffness, with the off-diagonal bending terms retained.
- Explicit clamped-perimeter constraints for the current generic plate setup.
- A mass-normalized, FP64 generalized eigenbasis with 48 requested modes at 48 kHz.
- Eight spatial bridge-force / response ports.
- A sample-exact zero-order-hold (ZOH) state transition for each damped modal oscillator. Both displacement and physical velocity are propagated.
- Separate midpoint displacement and interval-average force-conjugate velocity maps. The latter is used for exact discrete port-work accounting.
- A baffled front-face radiation approximation with propagation delay.

The board currently uses a generic rectangular spruce parameter set. Its dimensions, support conditions, modal shapes and radiation are not a measurement-derived fit to a named piano.

## Windows build

The CI workflow uses Visual Studio 2022 x64:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure --verbose --parallel 2
```

The authoritative workflow is [Windows Build and Test](https://github.com/udjd2772/Gameand/actions/workflows/windows.yml).

## Current numerical evidence

The latest production plate regression reports 48 modes, 252 full degrees of freedom, and 140 free degrees of freedom. The maximum relative generalized-eigenpair residual is (3.42941\times10^{-10}); maximum mass-normalization error is (3.64153\times10^{-14}); maximum mass-orthogonality error is (3.02964\times10^{-15}).

The actual JUCE MIDI A4 course-bridge estimate is 440.285 Hz, within the unchanged ±1% source-pitch gate. The radiated-pressure periodicity diagnostic is a separate acoustic-output measurement and is not substituted for the source-pitch test.

## Remaining acceptance work

A production-ready piano still requires an identified instrument's measured board geometry and modal data, bridge mobility/admittance, calibrated string and hammer parameters, validated case/lid and rear-side radiation, and listening assessment. The current candidate is **not approved for listening or musical use**.

See [current status](docs/STATUS.md), [architecture](docs/ARCHITECTURE.md), [research traceability](docs/RESEARCH_TRACEABILITY.md), and [listening procedure](docs/LISTENING_TEST.md).
