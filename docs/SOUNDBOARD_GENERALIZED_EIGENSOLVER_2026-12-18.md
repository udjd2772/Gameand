# Production orthotropic plate generalized eigenbasis

## Model and discretization

The production soundboard is a two-dimensional orthotropic Kirchhoff–Love plate. The structured mesh uses four C1 Hermite degrees of freedom at each node: transverse displacement (w), slopes (w_x,w_y), and mixed derivative (w_{xy}). Element stiffness retains the complete orthotropic bending tensor, including mixed bending terms. Consistent mass is assembled from the configured areal density.

The current production setup is an 8×6 element rectangular plate, 1.70 m × 1.30 m, with 7.0 kg/m² areal density, generic spruce elastic inputs, uniform material-axis angle, and explicit clamped-perimeter degrees of freedom. The full matrix dimension is 252 and the free dimension is 140.

## Generalized problem

The offline solver constructs symmetric stiffness and mass matrices and solves

[
K\phi_m=\lambda_m M\phi_m,\qquad f_m=\frac{\sqrt{\lambda_m}}{2\pi}.
]

Returned eigenvectors are mass-normalized. The production request is 48 lowest modes. A dense FP64 Cholesky-whitened symmetric solve is used for supported small systems; the sparse generalized eigensolver remains available for larger systems. The solver computes direct residuals against the assembled sparse operators.

## Windows verification

Push #1013 and PR #1014 both passed the Windows x64/MSVC build and CTest 19/19. The production basis had:
- maximum relative generalized eigenpair residual: 3.42941e-10;
- maximum mass-normalization error: 3.64153e-14;
- maximum off-diagonal mass-orthogonality error: 3.02964e-15.

The soundboard state transition and bridge-port maps consume this same eigenbasis. No separate modal frequency or mode-shape bank is used for radiation.

## Limitations

The present rectangular geometry and clamped edge condition are generic. The production material/geometry is not fitted to a named piano. Instrument-specific rim/rib/frame/bridge geometry, modal shapes, modal residues, measured point mobility, damping and acoustic radiation remain to be identified and validated.


## Sparse-path mesh-refinement verification — Stage 38

The production 8×6 grid has 140 free DOFs and uses the direct dense FP64 solver. The sparse generalized Lanczos route is selected above 512 free DOFs. Stage 38 adds a nested 16×12 grid (660 free DOFs) to exercise that route on the actual orthotropic plate finite-element assembly, not only a small diagonal matrix.

The regression recomputes true generalized residuals from the assembled constrained sparse K/M matrices, mass normalization and pairwise mass orthogonality for all 48 modes, and compares eigenvalue ordering with the nested 8×6 space. Windows validation is pending; accuracy is not inferred from Lanczos residual estimates alone.


## Stage 38 failure and Stage 39 correction — sparse projection

Windows Push #1021 and PR #1022 compiled successfully but each failed the 660-free-DOF refined-grid generalized residual check (CTest 18/19). The prior implementation fully reorthogonalized its basis in the M inner product but still diagonalized an assumed tridiagonal projection. Iterative PCG error in the inner M solve introduces non-neighbour terms, so this projection was not the full Ritz operator.

Stage 39 retains the full symmetric QᵀKQ projection, caches Kq and Mq products, uses two-pass M-orthogonalization, and reports true Euclidean norms of Kx−λMx recomputed against the original sparse matrices. The independent test threshold remains unchanged at 2e-6. Windows validation is pending.


## Stage 39 Windows failure and Stage 40 shift-invert redesign — 2026-12-20

The Stage 39 full Rayleigh–Ritz projection was not sufficient to converge the lowest 48 eigenpairs of the 660-free-DOF nested plate. Windows Push #1023 (run 50523150771) and PR #1024 (run 50523155935) both built successfully but failed CTest 18/19. The independently recomputed maximum relative generalized residual was 9.610675149715e-1; mass-normalization and mass-orthogonality errors were 1.938449400996e-13 and 3.515415599408e-13, while the refined/coarse eigenvalue ordering check measured a maximum increase of 1.908082350559e2. The solver returned an orthonormal subspace, but not the requested low-frequency eigenspace. No artifact was produced.

Stage 40 changes the spectral transformation to shift-invert: for Kφ=λMφ, solve K⁻¹Mφ=μφ, where the largest μ correspond to the lowest λ=1/μ. The planned sparse path factors the assembled banded SPD K using FP64 banded Cholesky, forms a K-orthonormal Krylov basis, and applies a full symmetric QᵀMQ projection. Eigenvectors are scaled to unit generalized mass and their true residuals are recomputed with the original sparse K/M operators. The test thresholds remain unchanged. The solver runs during offline preparation, not in the audio callback. Windows verification is pending.


## Stage 40 implementation — K-inverse M shift-invert — 2026-12-20

Stage 40 implementation is committed at `e36f75468c103813af1ff0d6ec63eed568172528`. The sparse path now factors the measured CSR bandwidth of K using FP64 banded Cholesky, applies K⁻¹M in a K-orthonormal Krylov basis, diagonalizes the scaled full QᵀMQ projection, returns M-normalized eigenvectors, and recomputes true Kφ−λMφ residuals. Windows Push #1026 (run 50533605146) and PR #1027 (run 50533609056) are currently in progress; test acceptance is not yet known. The refined-grid limits remain unchanged: relative generalized residual below 2e-6, mass norm/orthogonality errors below 2e-7, and no more than 2e-4 relative increase of the first 48 eigenvalues compared with the nested coarse grid. No acoustic or listening acceptance is implied.


## Stage 40 Windows verification — shift-invert sparse eigensolve

**2026-12-20 — Stage 40: FP64 banded shift-invert sparse generalized eigensolver (Windows verified):** The Stage 39 forward (M^{-1}K) Krylov path and the subsequent full (Q^TKQ) projection still failed to converge the lowest 48 modes on the 660-free-DOF refined grid. Stage 40 switches to (K^{-1}M), so the lowest generalized eigenvalues become the largest reciprocal eigenvalues. It factors the measured CSR bandwidth of the assembled SPD stiffness matrix with FP64 banded Cholesky, builds a fully reorthogonalized K-inner-product basis, diagonalizes the scaled full symmetric (Q^TMQ) projection, M-normalizes the returned modes, and recomputes true residuals from the original sparse K/M operators. The unchanged Windows CTest 19/19 passed on Push #1026 ([run 50533605146](https://github.com/udjd2772/Gameand/actions/runs/50533605146)) and PR #1029 ([run 50533734170](https://github.com/udjd2772/Gameand/actions/runs/50533734170)); both Standalone/VST3 builds also passed. For the nested 16×12, 884-full/660-free-DOF plate, 48 modes, 128 Krylov vectors: maximum relative generalized residual (1.427860015052\times10^{-7}), maximum mass-norm error (3.952393967666\times10^{-14}), maximum mass-orthogonality error (2.633780400251\times10^{-8}), and maximum refined/coarse eigenvalue increase (-1.020589246823\times10^{-3}). All remain inside the original acceptance limits (2\times10^{-6}), (2\times10^{-7}), and (2\times10^{-4}), respectively. The unchanged 140-free-DOF production dense path measured residual (3.42941\times10^{-10}), mass-norm error (3.64153\times10^{-14}), and mass-orthogonality (3.02964\times10^{-15}). Push artifact SHA-256: `2bc7d5ee20b2813cfe79acca243885c7c1d97a446125ae799fbf79faf89cf6db`; PR artifact SHA-256: `e91cabaa9eefe2f555bdd63deb207a344b93080652af8cd546c0c5a19f220261`. The PR published [candidate-build-1029](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1029), with [Windows ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1029/Gameand-1029-Windows-x64.zip). PR runs #1027 and #1028 were canceled as subsequent documentation commits advanced the PR head; #1029 is the successful final PR validation. These tests establish numerical eigensolver convergence and build validity only, not acoustic realism or listening acceptance. Listening approval remains **NOT APPROVED**.

## Stage 41 independent analytic regression

A 10×10 non-diagonal SPD generalized problem is added using (M=R^TR), (K=R^TDR). Its exact spectrum is the positive diagonal of D. The Windows regression will check all eigenvalues, direct residuals, M-normalization and pairwise M-orthogonality to independently validate the banded Cholesky and shift-invert projection, separate from the assembled plate model. Verification is pending.


## Stage 41 — independent non-diagonal SPD regression (Windows verified)

The sparse shift-invert solver is checked against an exact 10×10 non-diagonal SPD generalized problem, with (M=R^TR) and (K=R^TDR). Windows Push #1030 and PR #1031 passed Standalone/VST3 builds and CTest 19/19. The regression verified all ten exact eigenvalues, directly recomputed generalized residuals, unit mass norms and pairwise mass orthogonality.

## Stage 42 — truncated partial-spectrum regression (Windows verification pending)

The next independent fixture uses a 64×64 non-diagonal SPD matrix pair with a known exact spectrum. It requests only the six lowest modes and limits the Krylov basis to 24 vectors, explicitly verifying a truncated solve rather than a full-space diagonalization. It checks exact eigenvalues, direct generalized residuals, mass normalization and pairwise mass orthogonality. The intended residual acceptance is 1e-6; Windows verification is pending.


## Stage 42 — truncated non-diagonal partial-spectrum regression (Windows verified)

A 64×64 non-diagonal SPD generalized problem with exact spectrum was solved for only the six lowest eigenpairs using a Krylov basis capped at 24 vectors. Windows Push #1032 and PR #1033 both passed Standalone/VST3 builds and CTest 19/19. Both logs reported `partial basis=24/64`, with the direct residual, mass-normalization and orthogonality checks passing. This verifies the tested truncated fixture, not arbitrary-size convergence or physical calibration.

## Stage 43 — unit-scale invariance regression (Windows verification pending)

The same 64×64 partial-spectrum problem is repeated with K scaled by 1e-6 and M by 1e6, so its exact generalized eigenvalues must be scaled by 1e-12. The test checks eigenvalue scaling, relative residuals against the unchanged 2e-6 sparse acceptance limit, mass normalization and pairwise mass orthogonality at 1e-9. Windows verification is pending.


## Stage 44 — material-axis covariance and assembled isotropic rotation invariance (Windows verification pending)

The material regression now checks pi-periodicity of the complete orthotropic bending tensor and the equivalence between a 90-degree axis rotation and swapping the principal longitudinal/transverse bending rigidities before an oblique rotation. All transformed D11/D22/D12/D16/D26/D66 and mixed coefficients are compared. The 2-D mesh regression assembles an isotropic plate with distinct material-axis angles in adjacent elements and compares both global stiffness and consistent-mass operators against the unrotated plate. Windows verification is pending.


## Stage 50 — block-start shift-invert and repeated-eigenvalue multiplicity (Windows verification pending)

The sparse solver now starts with a deterministic block containing as many vectors as requested modes, K-orthogonalizes the block, and expands it through K⁻¹M while retaining two-pass reorthogonalization against the full basis. A single-start Krylov method could supply only one vector from an exactly repeated eigenspace. The new 64×64 non-diagonal SPD fixture has exact spectrum (1, 1, 1, 2, 2, 2, …), requests the lowest six modes with a truncated 42-vector basis, and independently checks all six eigenvalues, true Kφ−λMφ residuals, M-normalization and pairwise M-orthogonality. The separate distinct-spectrum 64×64 partial fixture retains a truncated solve but raises its Krylov cap to 56/64 to accommodate the multi-vector start. Solver commit 5759d3c; regression commit c3d765e. Windows verification is pending. This test is an analytic numerical fixture, not a measured piano model.


## Stage 50 Windows result and block-depth correction — 2026-12-20

The first block-start implementation passed its new 64×64 non-diagonal repeated-spectrum regression on Windows: the six requested modes span two triply repeated eigenvalues, with a 42/64 basis, direct generalized residuals, unit mass norms and pairwise M-orthogonality. The distinct-spectrum 64×64 partial and scaled fixtures also passed.

The same source did **not** converge the 660-free-DOF refined orthotropic plate. Windows Push #1063 (run `50560609708`) and PR #1064 (run `50560613328`) both completed Windows 2022 / MSVC Standalone and VST3 builds, then failed CTest 18/19 in `gameand_coupled_orthotropic_plate_eigenmodes_tests`. The true maximum relative generalized residual was `3.578078977645e-1` against the unchanged `2e-6` limit; maximum mass-norm error was `4.196643033083e-14`, mass-orthogonality error `2.103030607523e-8`, and the maximum refined/coarse eigenvalue increase was `1.505574872255e-1`. Compilation and the other 18 CTests passed. No artifact or candidate release was produced. Source SHA: `52c01519c97368c9a3577ef140e4816e42c6d8c7`.

The failure isolates block-depth starvation: a 48-vector initial block left only about 80 additional basis vectors under the 128-vector cap, which was insufficient to converge the real plate's lowest 48 modes. The test's M-normalization and orthogonality values do not rescue the failed eigenpair residual or min-max check.

Corrective change: make the block width an explicit solver option; use a three-vector block in the exact triple-multiplicity fixture and a four-vector block for the two-dimensional plate path. For sparse plate systems, set the basis cap to at least ten times the requested mode count (480 vectors for 48 modes), bounded by the actual free dimension. No physical coefficients, equations, FP64 precision, residual thresholds, or real-time audio code are changed. New Windows validation is pending.
