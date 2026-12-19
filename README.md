# Gameand — physical piano instrument

Gameand is a Windows x64 / MSVC piano-synthesis project. Its current source branch builds a JUCE Standalone application and VST3 instrument. The instrument is generated from mechanical states rather than a piano recording.

<badge>Engineering candidate — not listening-approved</badge>

## Current verified candidate

- Source branch: `physics/soundboard-modal-redesign`
- Source commit: `e5e781ed5840bcc5ee338ea4175561964122718c`
- Pull request: [#4](https://github.com/udjd2772/Gameand/pull/4), open against `main`.
- Windows Push #1036: [run 50537866275](https://github.com/udjd2772/Gameand/actions/runs/50537866275) — Windows x64/MSVC Standalone/VST3 build, CTest 19/19 and artifact upload passed.
- Windows PR #1037: [run 50537870090](https://github.com/udjd2772/Gameand/actions/runs/50537870090) — Windows x64/MSVC Standalone/VST3 build and CTest 19/19 passed; candidate Release published.
- Candidate Release: [candidate-build-1037](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1037).
- Windows ZIP: [Gameand-1037-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1037/Gameand-1037-Windows-x64.zip).
- Stage 43's six-mode/24-vector partial-spectrum test passed after K/M unit scaling by 1e-6/1e6; eigenvalue scaling, residuals and mass orthogonality passed.
- Stage 44 adds full tensor grain-axis covariance and isotropic assembled-mesh orientation invariance; Windows verification is pending.
- The Stage 40 refined-grid numerical results remain unchanged. CI success does not establish physical calibration or listening approval.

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
