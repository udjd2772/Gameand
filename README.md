# Gameand — physical piano instrument

Gameand is a Windows x64 / MSVC piano-synthesis project. Its current source branch builds a JUCE Standalone application and VST3 instrument. The instrument is generated from mechanical states rather than a piano recording.

<badge>Engineering candidate — not listening-approved</badge>

## Current verified candidate

- Source branch: `physics/soundboard-modal-redesign`
- Current source head: `68b106c89c7bebbba86df0acfd3a87c43e1e09df`
- Pull request: [#4](https://github.com/udjd2772/Gameand/pull/4), open against `main`
- Windows PR validation: [run #1020](https://github.com/udjd2772/Gameand/actions/runs/50519988632) — Windows x64/MSVC Standalone/VST3 build passed, CTest 19/19, artifact upload and candidate Release publication passed.
- Candidate Release: [candidate-build-1020](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1020).
- Windows ZIP: [Gameand-1020-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1020/Gameand-1020-Windows-x64.zip).
- Actions artifact digest: `sha256:2605567ab223593e5b93bac7c94d39b2d597ff72d7cc8c1b442cae8e91dc4166`.

**Current eigenvalue-verification work — Stage 40:** Stage 39's full QᵀKQ projection built successfully but still failed the 660-free-DOF sparse eigen regression on Windows Push #1023 and PR #1024 (CTest 18/19). The refined-grid maximum relative generalized residual was 0.9610675 despite mass-normalization and orthogonality errors below 4e-13; refined/coarse eigenvalue increase reached 190.808. No artifact was produced. Stage 40 committed source `e36f75468c103813af1ff0d6ec63eed568172528` and switches the sparse solver to K⁻¹M shift-invert with an FP64 banded Cholesky factor of K, K-orthogonal Krylov basis, scaled QᵀMQ projection and direct Kφ−λMφ residuals. Windows Push #1026 and PR #1027 are running; the 2e-6 residual threshold is unchanged.

CI success proves only the named build and numerical regressions. It does not constitute listening approval.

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
