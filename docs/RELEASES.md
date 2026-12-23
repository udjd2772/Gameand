# Current validation — candidate-build-1115 / 1116 pending

- Source commit: `fe021b50d8b55230ce3b7579e8e7bba8d8927bef`, branch `physics/soundboard-modal-redesign`, PR [#4](https://github.com/udjd2772/Gameand/pull/4).
- Windows Push #1115: [run 51252300281](https://github.com/udjd2772/Gameand/actions/runs/51252300281) — Windows x64/MSVC job is at Configure; Standalone/VST3 build, CTest, artifact upload and Release steps are pending.
- Windows PR #1116: [run 51252308354](https://github.com/udjd2772/Gameand/actions/runs/51252308354) — Windows x64/MSVC job is at Configure; Standalone/VST3 build, CTest, artifact upload and candidate Release steps are pending.
- Documentation policy Push #1147 ([run 51252300231](https://github.com/udjd2772/Gameand/actions/runs/51252300231)) and PR #1148 ([run 51252308356](https://github.com/udjd2772/Gameand/actions/runs/51252308356)) both passed.
- The source retains the converged 8×8 inverse-Broyden Jacobian between samples only while the active course/contact set is unchanged. MIDI voice and damper changes, voice retirement, or a failed solve invalidate the stored approximation. No physical coefficient, FP64 precision, 32-iteration ceiling, (10^{-13}) force residual tolerance, trust bound, discrete port-work tolerance or fixed 256-voice limit changes.
- Previous PR #1114 ([run 50828627024](https://github.com/udjd2772/Gameand/actions/runs/50828627024)) compiled Standalone/VST3 but failed CTest 18/19: the sustained 256-voice integration test recorded one non-converged sample at block 25 after the solver reached its 32-iteration limit. The other 18 tests passed. No artifact or candidate release was produced.
- #1115 and #1116 are still pending; no artifact or release is claimed until the complete Windows test and publication steps finish. All candidates remain **NOT APPROVED FOR LISTENING OR MUSICAL USE**.
# Superseded validation — candidate-build-1105

- Source commit: `2f5b2e8d83dcf1ffdc4b77b8ec8b7a0034748248`, branch `physics/soundboard-modal-redesign`, PR [#4](https://github.com/udjd2772/Gameand/pull/4).
- Windows Push #1105: [run 50728024497](https://github.com/udjd2772/Gameand/actions/runs/50728024497) — Windows x64/MSVC Configure in progress at last inspection. Standalone/VST3 build, CTest, artifact upload and candidate Release are pending.
- Documentation policy Push #1132: [run 50728024576](https://github.com/udjd2772/Gameand/actions/runs/50728024576) — in progress at last inspection.
- The source correction re-computes sparse (K v) during K-orthogonalization and uses an absolute CSR quadratic-form roundoff bound. No physical model, audio callback, MIDI routing or polyphony value changed.
- Do not create or imply a candidate download until #1105 actually completes CTest and artifact publication. Listening approval remains **NOT APPROVED**.

## Failed candidate validations — candidate runs #1102 and #1104 (2026-12-21)

- Source: `adaa472a9ec8d285dc37136f46436304c282a933`, branch `physics/soundboard-modal-redesign`, PR #4.
- Windows Push #1102: [run 50724590761](https://github.com/udjd2772/Gameand/actions/runs/50724590761) — Windows x64/MSVC Configure and Standalone/VST3 build passed; CTest **18/19 failed**.
- Windows PR #1104: [run 50724749462](https://github.com/udjd2772/Gameand/actions/runs/50724749462) — Windows x64/MSVC Configure and Standalone/VST3 build passed; CTest **18/19 failed**.
- Sole failure in each: `gameand_coupled_orthotropic_plate_eigenmodes_tests`, refined 16×12 / 660-free-DOF sparse solve: `materially negative K-norm during Krylov expansion`.
- The production 48-mode / 140-free-DOF dense plate test passed with max relative residual 3.42941e-10. Independent sparse analytic tests and the 256-active-voice one-sample MIDI/audio integration test passed. This does not establish refined-grid convergence or sustained 256-voice rendering.
- No artifact upload or candidate Release was produced by either failed run.
- PR run #1103 ([run 50724597569](https://github.com/udjd2772/Gameand/actions/runs/50724597569)) was cancelled after the PR head advanced, before Windows build/test completed. No artifact or Release.
- Correction is committed at `2f5b2e8d83dcf1ffdc4b77b8ec8b7a0034748248`; Windows Push #1105 is pending. Do not relax residual or min-max acceptance thresholds.

# Windows candidate releases
ate builds #1102 / #1103 pending

- Source commit: `adaa472a9ec8d285dc37136f46436304c282a933`, branch `physics/soundboard-modal-redesign`, PR [#4](https://github.com/udjd2772/Gameand/pull/4).
- Windows Push #1102: [run 50724590761](https://github.com/udjd2772/Gameand/actions/runs/50724590761), run number 1102 — started; Configure was in progress at last inspection.
- Windows PR #1103: [run 50724597569](https://github.com/udjd2772/Gameand/actions/runs/50724597569), run number 1103 — started; Configure was in progress at last inspection.
- Documentation policy Push #1128 ([run](https://github.com/udjd2772/Gameand/actions/runs/50724590688)) and PR #1129 ([run](https://github.com/udjd2772/Gameand/actions/runs/50724597579)) both passed.
- No Windows build/test result, artifact digest or Release has been reported yet. Candidate #1102 / #1103 are pending, not successful. No binary may be treated as listening-approved.

# Windows candidate releases

## Current candidate — candidate-build-1059 (Stage 49 engine, documentation-head rebuild)

- PR head: babb0219d2db65ed5c42923de70ea73cafd097ec; the engine source is unchanged from Stage 49 commit 9ef51459e45b4fac89c2d570ac6a5fad2e8bd4c3.
- Windows PR #1059: [run 50558767673](https://github.com/udjd2772/Gameand/actions/runs/50558767673) — Windows x64/MSVC Standalone/VST3 build and CTest 19/19 passed.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/50558767673/artifacts/17338288217), ID 17338288217, SHA-256 2abeb7bf1749f15d5a8a663a3b5c1e6ea6700b4e4916b1762d7230eebaba5ea4.
- Candidate Release: [candidate-build-1059](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1059), with [Windows ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1059/Gameand-1059-Windows-x64.zip).
- This was a docs-only head rebuild; it did not modify the piano DSP. It is an engineering candidate and is not approved for listening or musical use.

## Previous candidate — candidate-build-1057 (Stages 45–49 engine verification)

- Candidate source commit: `9ef51459e45b4fac89c2d570ac6a5fad2e8bd4c3` on `physics/soundboard-modal-redesign`; PR #4 remains open against `main`.
- Windows Push #1056: [run 50556943314](https://github.com/udjd2772/Gameand/actions/runs/50556943314) — Windows x64/MSVC Standalone/VST3 build, CTest 19/19 and artifact upload passed.
- Windows PR #1057: [run 50556949694](https://github.com/udjd2772/Gameand/actions/runs/50556949694) — Windows x64/MSVC Standalone/VST3 build, CTest 19/19, artifact upload and candidate Release passed.
- Stage 49 sensitivity checks matched all six modes by spatial MAC and verified +0.5 bending-rigidity and −0.5 areal-density logarithmic sensitivities on the uniform synthetic plate.
- Push artifact SHA-256: `8269bcab8c817ed59e326628f5b1a1f235591bd5ecc9bddfaaa60066e7f83db5`; PR artifact SHA-256: `940cf97e81598333c7169e6f15c023c6ff1d72f3c0bf1d4d0fa317476b4286cc`.
- Candidate Release: [candidate-build-1057](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1057); [Windows ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1057/Gameand-1057-Windows-x64.zip), release asset SHA-256 `f6ddd7b1e89561aac68f7462bd90c1479241363a3a909535c984cff93de37357`.
- The active default renderer remains a generic model. No measured named-piano calibration or listening approval is claimed.


## Previous candidate — no Stage 39 artifact

- Source branch head before the correction: \`1a7ccb6a20567665f83ce8ad7dff1927a39f34b4\`.
- Windows Push #1021: [run 50522032465](https://github.com/udjd2772/Gameand/actions/runs/50522032465) — compile passed, CTest 18/19 failed on refined sparse generalized eigen residual.
- Windows PR #1022: [run 50522039266](https://github.com/udjd2772/Gameand/actions/runs/50522039266) — compile passed, CTest 18/19 failed on the same test.
- No candidate artifact or release was produced by either failed run.
- Correction: Stage 39 replaces the assumed tridiagonal Lanczos projection with the full symmetric Rayleigh–Ritz matrix and independently computed true generalized residuals. New Windows verification is pending.
- Listening approval remains **NOT APPROVED**.


## Previous candidate — candidate-build-1020

- Source commit: \`68b106c89c7bebbba86df0acfd3a87c43e1e09df\`.
- Branch: \`physics/soundboard-modal-redesign\`; PR #4 remains open.
- Windows PR run: [#1020 / 50519988632](https://github.com/udjd2772/Gameand/actions/runs/50519988632).
- Result: Windows x64/MSVC configure, Standalone/VST3 build and CTest 19/19 passed; artifact upload and candidate Release publication passed.
- Candidate Release: [candidate-build-1020](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1020).
- ZIP: [Gameand-1020-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1020/Gameand-1020-Windows-x64.zip).
- Actions artifact digest: \`sha256:2605567ab223593e5b93bac7c94d39b2d597ff72d7cc8c1b442cae8e91dc4166\`.

Stage 37's corrected residual reporting is verified by this run. The 1.8269 N value is the maximum across intermediate fixed-point trials; the maximum force residual at the converged trial is approximately 1.4e-14 N. The mechanics and tolerances were unchanged.

## Next verification — Stage 38 pending

A nested 16×12 element / 660-free-DOF orthotropic plate test now exercises the sparse generalized eigensolver and independently checks true K/M residuals, generalized mass normalization, mass orthogonality and min-max eigenvalue ordering against the 8×6 production grid. Windows build and CTest result pending.


## Previous candidate — candidate-build-1015

- Documentation-alignment base: `cec0c55ab9c0bd6f8a2b1357861052f1b0ded205`.
- Physical engine implementation: `94e7146daf44722abb35db7279904aa2dde10017`.
- Branch: `physics/soundboard-modal-redesign`; PR #4 remains open.
- Windows PR run: [#1015](https://github.com/udjd2772/Gameand/actions/runs/50514053027).
- Result: Windows x64/MSVC configure and Standalone/VST3 build passed; CTest 19/19; artifact upload and candidate Release publication passed.
- Candidate Release: [candidate-build-1015](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1015).
- ZIP: [Gameand-1015-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1015/Gameand-1015-Windows-x64.zip).

The documentation synchronization did not change physical engine equations. Stage 34's endpoint-velocity API and analytical regressions were previously validated by Windows Push #1013 and PR #1014.

## Physical diagnostics

- 48-mode plate generalized-eigenpair maximum relative residual: 3.42941e-10.
- Maximum mass-normalization error: 3.64153e-14.
- Maximum mass-orthogonality error: 3.02964e-15.
- Actual JUCE MIDI source-side A4 course-bridge estimate: 440.285 Hz.
- Single-note soundboard discrete port-work relative residual: 4.78155e-16.
- Sixteen-note functional port-work relative residual: 1.362e-13.

These are build and numerical-regression results. They do not constitute physical calibration or listening approval.


## Failed candidate builds — Stage 50 initial block-start (2026-12-20)

- Source branch: `physics/soundboard-modal-redesign`; source SHA: `52c01519c97368c9a3577ef140e4816e42c6d8c7`.
- Windows Push candidate #1063: [run 50560609708](https://github.com/udjd2772/Gameand/actions/runs/50560609708). Windows 2022 / MSVC Standalone and VST3 builds passed; CTest **18/19 failed** in the 660-free-DOF refined orthotropic plate eigensystem residual. No artifact/release.
- Windows PR candidate #1064: [run 50560613328](https://github.com/udjd2772/Gameand/actions/runs/50560613328). Same source/build and same 18/19 CTest outcome. No artifact/release.
- The 64×64 exact repeated-eigenvalue regression itself passed (threefold multiplicities at the two lowest eigenvalues, six requested modes, basis 42/64; residual, M-normalization and orthogonality checks passed). The failure was the real refined-plate sparse path: max relative residual (3.578078977645\times10^{-1}) versus unchanged (2\times10^{-6}), mass norm error (4.196643033083\times10^{-14}), mass orthogonality (2.103030607523\times10^{-8}), and max refined/coarse eigenvalue increase (1.505574872255\times10^{-1}).
- Correction is in progress: configurable start-block width, three-vector synthetic multiplicity fixture, four-vector actual plate block, and sparse basis cap at least (10\times) requested mode count (bounded by dimension). No tolerances or physical parameters are relaxed. New validation pending.


## Stage 50 follow-up failed builds (2026-12-20)

- Push #1065: [run 50573691392](https://github.com/udjd2772/Gameand/actions/runs/50573691392), Windows compile passed, CTest 17/19 failed.
- PR #1066: [run 50573695414](https://github.com/udjd2772/Gameand/actions/runs/50573695414), Windows compile passed, CTest 17/19 failed.
- Failures: sparse analytic 10×10 generalized eigen test ("non-diagonal analytic generalized eigen solve failed") and refined 660-free-DOF plate sparse solve. The 140-free-DOF dense production plate passed with max relative residual 3.42941e-10. Processor tests passed, including 1/6/12/16-note functional diagnostics.
- Fix: generic sparse solver default block restored to the full requested mode count; plate caller still explicitly selects 4, repeated-spectrum test explicitly selects 3. Revalidation pending; no artifact or listening approval.
