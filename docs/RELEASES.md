# Windows candidate releases

## Current candidate — candidate-build-1029 (Stage 40 numerically verified)

- Source branch: `physics/soundboard-modal-redesign`; PR #4 remains open against `main`.
- Windows Push #1026: [run 50533605146](https://github.com/udjd2772/Gameand/actions/runs/50533605146) — configure, Standalone/VST3 build, CTest 19/19, ZIP collection and upload passed.
- Windows PR #1029: [run 50533734170](https://github.com/udjd2772/Gameand/actions/runs/50533734170) — configure, Standalone/VST3 build, CTest 19/19, ZIP collection/upload and candidate Release publication passed.
- Refined 16×12 plate: 48 modes / 884 full / 660 free DOFs; max relative generalized residual 1.427860015052e-7; max mass norm error 3.952393967666e-14; max mass orthogonality error 2.633780400251e-8; max relative refined/coarse eigenvalue increase -1.020589246823e-3.
- Production 8×6 plate: 48 modes / 252 full / 140 free DOFs; max relative residual 3.42941e-10; mass norm error 3.64153e-14; mass orthogonality 3.02964e-15.
- Push artifact SHA-256: `2bc7d5ee20b2813cfe79acca243885c7c1d97a446125ae799fbf79faf89cf6db`; PR artifact SHA-256: `e91cabaa9eefe2f555bdd63deb207a344b93080652af8cd546c0c5a19f220261`.
- Candidate Release: [candidate-build-1029](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1029); [Windows ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1029/Gameand-1029-Windows-x64.zip).
- Stage 41 adds an independent non-diagonal SPD analytic regression; Windows verification is pending. The Stage 40 binary remains the latest verified candidate.
- Listening remains **NOT APPROVED**.

- Stage 39 source commit: `6f3f1ed48a2c7608ffd8d374e71ce2aba5395108`.
- Windows Push #1023: [run 50523150771](https://github.com/udjd2772/Gameand/actions/runs/50523150771) — Windows x64/MSVC configure and Standalone/VST3 build passed; CTest 18/19 failed on the 660-free-DOF sparse plate eigensolve.
- Windows PR #1024: [run 50523155935](https://github.com/udjd2772/Gameand/actions/runs/50523155935) — same build/test outcome.
- Refined 660-DOF diagnostics: relative generalized residual 9.610675149715e-1; mass-norm error 1.938449400996e-13; mass-orthogonality error 3.515415599408e-13; maximum refined/coarse eigenvalue increase 1.908082350559e2.
- Stage 40 source commit: `e36f75468c103813af1ff0d6ec63eed568172528`; Windows Push #1026 ([run 50533605146](https://github.com/udjd2772/Gameand/actions/runs/50533605146)) and PR #1027 ([run 50533609056](https://github.com/udjd2772/Gameand/actions/runs/50533609056)) are in progress.
- No artifact from the Stage 39 failures; Stage 40 artifact/release status is pending. Listening remains **NOT APPROVED**.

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
