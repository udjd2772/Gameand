# Gameand — physical piano instrument

Gameand is a Windows x64 / MSVC piano-synthesis project. Its current source branch builds a JUCE Standalone application and VST3 instrument. The instrument is generated from mechanical states rather than a piano recording.

<badge>Engineering candidate — not listening-approved</badge>

## Current verified candidate

- Source branch: `physics/soundboard-modal-redesign`
- Source commit: `9ef51459e45b4fac89c2d570ac6a5fad2e8bd4c3` (Stages 45–49 verified)
- Pull request: [#4](https://github.com/udjd2772/Gameand/pull/4), open against `main`.
- Windows Push #1056: [run 50556943314](https://github.com/udjd2772/Gameand/actions/runs/50556943314) — Windows x64/MSVC Standalone/VST3 build, CTest 19/19 and artifact upload passed.
- Windows PR #1057: [run 50556949694](https://github.com/udjd2772/Gameand/actions/runs/50556949694) — Windows x64/MSVC Standalone/VST3 build, CTest 19/19, artifact upload and candidate Release passed.
- Candidate Release: [candidate-build-1057](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1057), [Windows ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1057/Gameand-1057-Windows-x64.zip).
- Stage 44 verifies full orthotropic grain-axis covariance and isotropic assembled-mesh orientation invariance.
- Stage 45 connects caller-supplied material-axis fields, membrane resultants, edge supports, constraints, ribs, bridge-port locations, damping and radiation to the Soundboard preparation API.
- Stage 46 adds verified offline sensor-weighted MAC mode-shape correlation and one-to-one matching to support future measured modal-data alignment.
- Stage 47 adds Windows-verified guards against under-observed and duplicated sensor layouts in the modal-correlation tool.
- Stage 48 adds a Windows-verified versioned CSV format and strict importer for measured modal sensor data, with IDs used to map shuffled shape rows.
- Stage 49 adds Windows-verified MAC-tracked finite-difference sensitivities for plate bending rigidity and areal density, including the analytical +0.5/−0.5 uniform-plate regression.
- Stage 46 adds sensor-weighted MAC mode-shape comparison and one-to-one mode assignment for aligning future measured modal data; Windows verification is pending.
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
