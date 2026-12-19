> **2026-12-20 — Stage 44: orthotropic material-axis covariance and isotropic mesh invariance regression added (Windows verification pending):** Added two independent physical-consistency checks. The material test verifies that rotating an orthotropic grain axis by 180 degrees leaves all transformed bending coefficients unchanged and that a 90-degree rotation is equivalent to swapping the principal longitudinal/transverse rigidities before the same oblique rotation, including D16/D26 couplings. The mesh test assembles a 2-D isotropic plate with different per-element material angles and verifies the global stiffness and consistent-mass matrices remain unchanged. Windows verification is pending; no Stage 44 result is claimed. Listening remains **NOT APPROVED**.

> **2026-12-20 — Stage 43: generalized-eigen unit-scale invariance regression (Windows verified):** Windows Push #1036 ([run 50537866275](https://github.com/udjd2772/Gameand/actions/runs/50537866275)) and PR #1037 ([run 50537870090](https://github.com/udjd2772/Gameand/actions/runs/50537870090)) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. The added 64×64 non-diagonal partial-spectrum fixture was repeated with K scaled by 1e-6 and M by 1e6; all six eigenvalues scaled by 1e-12, and the directly recomputed relative residual, mass normalization and mass orthogonality checks passed. The established 2e-6 sparse residual threshold was retained; solver tolerances and physical parameters were unchanged. Push artifact SHA-256: `fd0521a4bd39031a98da77a3c564ff0bafa5243a2a640c2adba18bde93f4fe58`; PR Actions artifact SHA-256: `c6ff02a2384639413c0226a70bafbfdb7d7a988c9924e7f8ce1e5b2d19da4b8c`. Candidate [candidate-build-1037](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1037) contains [Gameand-1037-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1037/Gameand-1037-Windows-x64.zip), asset SHA-256 `7d70b08834a0830d7a8baff508845e07e6fb84214bce5791d9ba89e74dcf5334`. Numerical and build verification does not establish measured-piano calibration, full acoustic validity or listening approval; the existing physical diagnostic labels remain pending. Listening remains **NOT APPROVED**.

> **2026-12-20 — Stage 42: truncated non-diagonal Krylov partial-spectrum regression (Windows verified):** Windows Push #1032 ([run 50536300465](https://github.com/udjd2772/Gameand/actions/runs/50536300465)) and PR #1033 ([run 50536306243](https://github.com/udjd2772/Gameand/actions/runs/50536306243)) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. The 64×64 analytic non-diagonal SPD fixture requested the six lowest eigenpairs with exactly 24 Krylov basis vectors, explicitly less than the 64-dimensional problem. Both logs reported `partial basis=24/64` and confirmed exact partial-spectrum, direct residual, mass-normalization and orthogonality checks. Push artifact digest: `15c48913afa9e195cbb53d271105e6d6134513dbd13e3ab7c2574ef0e709ed52`; PR Actions artifact digest: `733812f7ef904be1ec96b4318df634d738e52288d6211eb34cf57b95120a07a2`. Candidate [candidate-build-1033](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1033) published [Gameand-1033-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1033/Gameand-1033-Windows-x64.zip), release-asset SHA-256 `175cba7e18e7dceea7f7070cecccaf4781c5ce68704031106a4cb1ae32e054c3`. These checks validate the partial eigensolver fixture and Windows build only; physical calibration and listening approval remain outstanding.

> **2026-12-20 — Stage 41: exact non-diagonal SPD generalized-eigen regression (Windows verified):** Windows Push #1030 ([run 50534628328](https://github.com/udjd2772/Gameand/actions/runs/50534628328)) and PR #1031 ([run 50534634986](https://github.com/udjd2772/Gameand/actions/runs/50534634986)) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. The new 10×10 non-diagonal SPD case passed its exact-spectrum, directly recomputed (K\phi-\lambda M\phi) residual, unit mass-norm and pairwise mass-orthogonality checks. Push artifact SHA-256: `4e630fc1db031266ba6b0605b3958b3bdd23c0ceb67a28337b3fa287f3242796`; PR Actions artifact SHA-256: `b428fb32a1ac3200cbdcfe49ebb884d2f4c77c91ea26bd5292d3b04985c1700f`. PR candidate release [candidate-build-1031](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1031) includes [Gameand-1031-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1031/Gameand-1031-Windows-x64.zip), SHA-256 `c8d41e2203f47e1027b44fc95d2007b641ce942416833da827fbaef5bf5a1991`. These results verify build and numerical regressions only; no physical calibration or listening approval is implied. Listening remains **NOT APPROVED**.

> **2026-12-20 — Stage 40: FP64 banded shift-invert sparse generalized eigensolver (Windows verified):** The Stage 39 forward (M^{-1}K) Krylov path and the subsequent full (Q^TKQ) projection still failed to converge the lowest 48 modes on the 660-free-DOF refined grid. Stage 40 switches to (K^{-1}M), so the lowest generalized eigenvalues become the largest reciprocal eigenvalues. It factors the measured CSR bandwidth of the assembled SPD stiffness matrix with FP64 banded Cholesky, builds a fully reorthogonalized K-inner-product basis, diagonalizes the scaled full symmetric (Q^TMQ) projection, M-normalizes the returned modes, and recomputes true residuals from the original sparse K/M operators. The unchanged Windows CTest 19/19 passed on Push #1026 ([run 50533605146](https://github.com/udjd2772/Gameand/actions/runs/50533605146)) and PR #1029 ([run 50533734170](https://github.com/udjd2772/Gameand/actions/runs/50533734170)); both Standalone/VST3 builds also passed. For the nested 16×12, 884-full/660-free-DOF plate, 48 modes, 128 Krylov vectors: maximum relative generalized residual (1.427860015052\times10^{-7}), maximum mass-norm error (3.952393967666\times10^{-14}), maximum mass-orthogonality error (2.633780400251\times10^{-8}), and maximum refined/coarse eigenvalue increase (-1.020589246823\times10^{-3}). All remain inside the original acceptance limits (2\times10^{-6}), (2\times10^{-7}), and (2\times10^{-4}), respectively. The unchanged 140-free-DOF production dense path measured residual (3.42941\times10^{-10}), mass-norm error (3.64153\times10^{-14}), and mass-orthogonality (3.02964\times10^{-15}). Push artifact SHA-256: `2bc7d5ee20b2813cfe79acca243885c7c1d97a446125ae799fbf79faf89cf6db`; PR artifact SHA-256: `e91cabaa9eefe2f555bdd63deb207a344b93080652af8cd546c0c5a19f220261`. The PR published [candidate-build-1029](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1029), with [Windows ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1029/Gameand-1029-Windows-x64.zip). PR runs #1027 and #1028 were canceled as subsequent documentation commits advanced the PR head; #1029 is the successful final PR validation. These tests establish numerical eigensolver convergence and build validity only, not acoustic realism or listening acceptance. Listening approval remains **NOT APPROVED**.

> **2026-12-20 — Stage 39: retain full sparse Rayleigh–Ritz projection after Stage 38 exposed Lanczos truncation error (Windows verification pending):** Push #1021 and PR #1022 both compiled Windows x64/MSVC Standalone/VST3 successfully, but both failed CTest 18/19 at the new 660-free-DOF refined plate check. The production 140-free-DOF direct solve and the other 18 tests passed. The refined sparse solver's full M-reorthogonalization was paired with an assumed tridiagonal projection; inexact PCG solves leave non-neighbour projected coefficients, and discarding them produced generalized residuals above 2e-6. The sparse path now uses full symmetric Rayleigh–Ritz projection QᵀKQ and reports true residual norms recomputed from the original sparse K/M operators. Stage 39 Windows verification pending. No tolerance was relaxed. Listening approval remains **NOT APPROVED**.

> **2026-12-20 — Stage 38: refined-mesh sparse generalized eigen verification (Windows build pending):** Added a dyadic 2× refinement of the same 2-D orthotropic Kirchhoff–Love C1 Hermite plate, from 8×6 to 16×12 elements (884 full / 660 free DOFs). The refined grid crosses the 512-DOF dense/sparse dispatch threshold and exercises the sparse generalized Lanczos path with 48 requested modes. The regression independently assembles constrained K/M, recomputes every true generalized residual, mass norm and cross-mode mass product, and checks the min-max ordering against the nested coarse-grid space. Numerical acceptance and Windows CTest are pending; no frequency-convergence result is claimed before the run. Listening approval remains **NOT APPROVED**.

> **2026-12-20 — Stage 37: distinguish iteration residual from converged port residual (Windows verification passed):** Push #1019 and PR #1020 passed Windows x64/MSVC Standalone/VST3 and CTest 19/19. The actual 3-string/48-mode production energy diagnostic ran at 1×/2×/4× for 1,024 output samples. Maximum raw global residual was 1.16894535e-6 / 1.17975885e-6 / 1.18248441e-6 J; after subtracting the signed hammer-contact audit contribution, maximum adjusted residual was 2.79780063e-8 / 8.89521598e-9 / 6.28974150e-9 J. Accumulated absolute adjusted residual fell from 6.26622276e-6 J to 2.24535025e-6 J across 1×→4×. Board/course port-work mismatch remained at or below 2.21922632e-19 J. Stage 37 separately reports the maximum intermediate force residual (1.82695414 / 1.82680782 / 1.82677107 N) and the maximum residual at convergence (1.42108547e-14 / 1.42108547e-14 / 1.77635684e-14 N). Candidate build #1020: [run 50519988632](https://github.com/udjd2772/Gameand/actions/runs/50519988632), [Release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1020), ZIP SHA-256 digest \`2605567ab223593e5b93bac7c94d39b2d597ff72d7cc8c1b442cae8e91dc4166\`. No global energy acceptance tolerance is inferred. Listening approval remains **NOT APPROVED**.

> **2026-12-20 — Stage 36: actual production course/48-mode board global energy diagnostic (Windows verification passed):** Push #1017 and PR #1018 both passed Windows x64/MSVC Standalone/VST3 and CTest 19/19. The test uses the actual three-string course and production 48-mode, eight-port soundboard for 1,024 samples at 1×/2×/4× course integration refinement. Maximum raw global energy residuals were 1.16894535e-6 / 1.17975885e-6 / 1.18248441e-6 J. After subtracting the signed hammer-contact audit contribution, maximum adjusted residuals were 2.79780063e-8 / 8.89521598e-9 / 6.28974150e-9 J; accumulated absolute adjusted residual decreased from 6.26622276e-6 J at 1× to 2.24535025e-6 J at 4×. Maximum board/course port-work mismatch was 2.21922632e-19 J. Board modal damping loss was approximately 1.1504e-3 J over the diagnostic window; modeled course loss was zero in this deliberately lossless course configuration. These results measure interface closure and residual refinement; they do not establish complete calibrated-piano energy conservation. No global energy tolerance was invented. Listening approval remains **NOT APPROVED**.

# Current development status

**Status date:** 2026-12-20  
**Branch:** `physics/soundboard-modal-redesign`  
**Physical engine commit:** `94e7146daf44722abb35db7279904aa2dde10017`  
**Documentation-alignment base:** `cec0c55ab9c0bd6f8a2b1357861052f1b0ded205`  
**PR:** [#4](https://github.com/udjd2772/Gameand/pull/4), open against `main`.

## Latest Windows verification

| Check | Push #1013 | PR #1014 | PR #1015 |
|---|---:|---:|---:|
| Windows x64 / MSVC configure | Pass | Pass | Pass |
| Standalone and VST3 build | Pass | Pass | Pass |
| CTest | 19/19 | 19/19 | 19/19 |
| Windows artifact upload | Pass | Pass | Pass |
| Candidate Release | — | Published | Published |

Runs: [Push #1013](https://github.com/udjd2772/Gameand/actions/runs/50512673960) · [PR #1014](https://github.com/udjd2772/Gameand/actions/runs/50512677732) · [PR #1015](https://github.com/udjd2772/Gameand/actions/runs/50514053027).

Latest candidate: [candidate-build-1015](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1015), with [Windows x64 ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1015/Gameand-1015-Windows-x64.zip). It is an engineering candidate, not a listening-approved instrument.

## Active soundboard model

The production board is a two-dimensional orthotropic Kirchhoff–Love plate. The current generic setup uses an 8×6 structured mesh, four C1 Hermite degrees of freedom per node, explicit clamped-perimeter constraints, and a 48-mode mass-normalized generalized eigenbasis. At 48 kHz, the production basis has 252 full degrees of freedom and 140 free degrees of freedom.

The current parameter set is generic: 1.70 m × 1.30 m plate, 7.0 kg/m² areal density, spruce elastic inputs and a uniform material-axis angle. Eight spatial bridge ports connect the course bank to the board. The board does not yet represent a measured named piano's rim, rib network, bridge geometry or modal residues.

## Simultaneous port solve and ZOH dynamics

The processor solves the shared eight-zone course/board port before advancing either subsystem. Each fixed-point trial starts from identical pre-sample course states and uses the board's exact affine next-sample response. The converged course states are committed once, and the same reaction-force vector advances the plate.

Each damped plate mode uses an exact FP64 zero-order-hold transition for force held over one output sample. The board exposes:
- physical endpoint velocity from its propagated modal velocity state;
- interval-average, force-conjugate velocity for discrete input-work accounting;
- next-sample midpoint displacement for the course/board coupling solve.

These quantities are distinct and are tested independently. The modal energy ledger uses (E=\tfrac12(v^2+\omega^2q^2)), interval work (W=F(q_{n+1}-q_n)), and interval loss (D=E_n+W-E_{n+1}).

## Latest numerical diagnostics

- A4 course-bridge source estimate: **440.285 Hz**, target 440 Hz with unchanged ±1% acceptance.
- Course-bridge periodicity: **0.993847**.
- Radiated-pressure dominant-periodicity diagnostic: **436.38 Hz**, with pressure periodicity 0.997006. This is an output diagnostic, not the source-side pitch measurement.
- Maximum relative plate eigenpair residual: **3.42941e-10**.
- Maximum modal mass-normalization error: **3.64153e-14**.
- Maximum mass-orthogonality error: **3.02964e-15**.
- Single-note soundboard discrete port-work relative residual: **4.78155e-16**.
- Sixteen-note functional discrete port-work relative residual: **1.362e-13**.

Current Windows tests use functional and numerical acceptance, not render-time gates. The 12- and 16-note tests are functionality/work-identity checks.

## Open engineering gates

1. Fit geometry, support conditions, modal frequencies, mode shapes and bridge-point mobility to a named instrument's measurements.
2. Represent the actual rim, ribs, bridge line, crown and frame constraints in the structural model.
3. Validate full course/board/contact energy including hammer/felt storage, interface spring storage, plate damping and radiation.
4. Improve front/rear radiation, case/lid scattering and room response using measured acoustic data.
5. Complete real-instrument listening assessment.

**Listening approval: NOT APPROVED.**
