## Latest Windows validation — candidate-build-1115 / 1116 pending

- Source commit: `fe021b50d8b55230ce3b7579e8e7bba8d8927bef` on `physics/soundboard-modal-redesign`; PR [#4](https://github.com/udjd2772/Gameand/pull/4) remains open.
- Windows Push #1115: [run 51252300281](https://github.com/udjd2772/Gameand/actions/runs/51252300281) — Configure in progress at last inspection; Standalone/VST3 build, CTest, artifact and release are pending.
- Windows PR #1116: [run 51252308354](https://github.com/udjd2772/Gameand/actions/runs/51252308354) — cancelled after the PR branch advanced to a documentation-only commit; no completed CTest result, artifact or candidate Release.
- Documentation-policy Push #1147 ([run](https://github.com/udjd2772/Gameand/actions/runs/51252300231)) and PR #1148 ([run](https://github.com/udjd2772/Gameand/actions/runs/51252308356)) both passed.
- The current correction retains the converged 8×8 inverse-Broyden Jacobian between adjacent samples while the active course/contact set remains stable. Note On/retrigger/voice stealing, Note Off, CC64 changes, voice retirement and a failed solve invalidate it. The physical residual, FP64, 32-iteration cap, 1e-13 relative tolerance, trust region and exactly 256 voices are unchanged.
- Previous PR #1114 ([run 50828627024](https://github.com/udjd2772/Gameand/actions/runs/50828627024)) built Standalone/VST3 but failed CTest 18/19: one sample in the sustained 256-voice render exhausted 32 iterations. It produced no artifact or release.
- The new regression retains 256 active voices over 64 consecutive 64-sample blocks. It is a functional solver gate, not a performance gate or acoustic approval. Listening approval remains **NOT APPROVED**.
## Previous validation — candidate-build-1105 (numerical solver verification; not listening-approved)
## Previous Stage 50 record — refined plate convergence pending
nding

- Source commit: `adaa472a9ec8d285dc37136f46436304c282a933` on `physics/soundboard-modal-redesign`; PR [#4](https://github.com/udjd2772/Gameand/pull/4) remains open.
- Windows Push #1102: [run 50724590761](https://github.com/udjd2772/Gameand/actions/runs/50724590761) — pending at Configure when last inspected.
- Windows PR #1103: [run 50724597569](https://github.com/udjd2772/Gameand/actions/runs/50724597569) — pending at Configure when last inspected.
- Documentation policy Push #1128 and PR #1129 both passed.
- This commit corrects the sparse generalized eigensolver's invalid early rejection of a narrow starting block and adds a 10×10 non-diagonal full-spectrum regression with a two-vector start. Full physics/processor CTest and artifacts are pending. No build pass or binary is claimed yet.
- MIDI/audio routing and the fixed 256-voice contract are unchanged. The processor's actual one-sample 256-active-voice MIDI render is included in the test suite. Listening approval remains **NOT APPROVED**.

## Previous Stage 50 record — refined plate convergence pending

Windows Push #1063 (run 50560609708) and PR #1064 (run 50560613328) built Standalone/VST3 but failed CTest 18/19 on the 660-free-DOF refined plate eigenpair residual (max relative residual 3.578078977645e-1; required below 2e-6). The new 64×64 non-diagonal exact repeated-eigenvalue fixture passed for two triply repeated eigenvalues, including residual, mass-normalization and orthogonality checks. The failure was insufficient Krylov expansion depth from a 48-vector block under a 128-vector cap. The correction uses a three-vector block in the repeated fixture and a four-vector block plus at least 10× mode-count basis cap for the actual sparse plate path. Windows revalidation remains pending; runs #1065/#1066 exposed a generic 10×10 full-spectrum default-block regression, now corrected. Refined 660-DOF plate convergence is still unresolved; no artifact or release exists. Latest previously verified binary remains candidate #1059 (Stage 49 engine).

# Gameand — physical piano instrument

Gameand is a Windows x64 / MSVC piano-synthesis project. Its current source branch builds a JUCE Standalone application and VST3 instrument. The instrument is generated from mechanical states rather than a piano recording.

<badge>Engineering candidate — not listening-approved</badge>

## Current verified candidate

- Engine source commit: `9ef51459e45b4fac89c2d570ac6a5fad2e8bd4c3` on `physics/soundboard-modal-redesign` (Stage 49 engine).
- Pull request: [#4](https://github.com/udjd2772/Gameand/pull/4), open against `main`.
- Windows Push #1056: [run 50556943314](https://github.com/udjd2772/Gameand/actions/runs/50556943314) and PR #1057: [run 50556949694](https://github.com/udjd2772/Gameand/actions/runs/50556949694) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19.
- Windows PR #1059: [run 50558767673](https://github.com/udjd2772/Gameand/actions/runs/50558767673) rebuilt the unchanged Stage 49 engine on documentation head babb0219d2db65ed5c42923de70ea73cafd097ec; CTest 19/19, artifact and diagnostic Release passed.
- Latest verified candidate: [candidate-build-1059](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1059), [Windows ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1059/Gameand-1059-Windows-x64.zip).
- Stages 45–49 expose instrument-specific soundboard inputs, MAC-based modal correspondence and validation, versioned measured-mode CSV import, and MAC-tracked modal-frequency sensitivity analysis.
- Stage 49 verified the analytical uniform-plate logarithmic sensitivities: +0.5 for common bending-rigidity scale and −0.5 for areal-density scale, for all six requested modes within 5×10⁻⁶.
- The active default renderer still uses generic structural values. CI and analytic synthetic regressions do not establish measured-piano calibration or listening approval.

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
