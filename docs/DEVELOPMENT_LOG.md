## Stage 40 — shift-invert sparse generalized eigen solve (Windows verification pending)

Stage 39 retained the full symmetric QᵀKQ projection but the Windows refined-mesh regression still failed. Push #1023 (Actions run 50523150771) and PR #1024 (run 50523155935), source commit `6f3f1ed48a2c7608ffd8d374e71ce2aba5395108`, both built Windows x64/MSVC Standalone and VST3, then failed CTest 18/19. The 660-free-DOF refined plate produced maximum relative generalized residual 9.610675149715e-1, mass-normalization error 1.938449400996e-13, mass-orthogonality error 3.515415599408e-13, and maximum refined/coarse eigenvalue increase 1.908082350559e2. No artifact or release was generated. This demonstrates that retaining the full projected operator repaired the projection truncation but did not make the 128-vector forward M⁻¹K Krylov space converge to the lowest 48 eigenpairs.

Stage 40's numerical correction is to target the lowest generalized eigenpairs through the largest eigenvalues of K⁻¹M. Factor the banded SPD stiffness matrix K in FP64, apply K⁻¹M through banded triangular solves, build a K-orthonormal Krylov basis with full two-pass reorthogonalization, diagonalize the full symmetric QᵀMQ projection, recover λ=1/μ, mass-normalize each returned mode, and independently recompute its residual from the original sparse K/M operators. The refined-grid residual limit (2e-6), mass-normalization/orthogonality limits (2e-7), and nested-grid eigenvalue-ordering limit (2e-4) are not relaxed. Add a non-diagonal analytic SPD generalized-eigen fixture so the sparse solver is not validated only on diagonal matrices. The implementation is committed as `e36f75468c103813af1ff0d6ec63eed568172528`. ${stageNote}

## Stage 39 — preserve the full sparse projected operator

The first 660-free-DOF refined-grid run exposed a real defect in the larger-system eigensolver: its basis was fully reorthogonalized in the mass inner product, but the reduced operator was still assumed to be tridiagonal. The inner \(M^{-1}K\) applications use iterative PCG, so finite solve error creates non-neighbour terms in \(Q^T K Q\). Discarding those terms corrupted the Ritz eigenpairs. Windows Push #1021 and PR #1022 both compiled Standalone/VST3 but failed the same CTest at the direct refined-grid generalized residual check (18/19 passed).

The solver now keeps cached \(M q_j\) and \(K q_j\) vectors, performs two-pass full M-orthogonalization without repeating sparse products for each basis vector, forms the full symmetric Rayleigh–Ritz matrix \(Q^T K Q\), and computes each reported residual directly from the original sparse K and M matrices. This preserves FP64 mechanics and parameters and does not loosen the \(2\times10^{-6}\) independent residual criterion.

Windows verification is pending. The Stage 38 failure remains part of the record; no release or artifact was created by runs #1021/#1022.

## Stage 38 — nested-grid validation of the sparse generalized eigensolver

Added an exact 2× dyadic refinement of the same 2-D orthotropic Kirchhoff–Love plate, from 8×6 to 16×12 C1 Hermite elements. The refined model has 884 full and 660 free degrees of freedom, so it deliberately crosses the 512-DOF dense/sparse dispatch threshold and invokes the sparse generalized Lanczos path.

The test requests the same 48 lowest modes, independently rebuilds the constrained sparse K/M operators, and recomputes every \`K*phi-lambda*M*phi\` residual from those operators. It also checks unit generalized mass norms, all pairwise mass-orthogonality products and the nested-space min-max requirement that no refined eigenvalue exceed its coarse counterpart. The physical equations, plate parameters, internal FP64 precision, material orientation and clamped boundary conditions are unchanged.

Windows validation is pending. No sparse-path accuracy or mesh-refinement outcome is claimed until the Windows run completes.

## Stage 37 — separate iteration and converged fixed-point residual reporting

The first Stage 36 log reported the largest force residual seen across all fixed-point trials. That value included the initial zero-force guess (about 1.83 N) and therefore was not the final converged residual. The diagnostic now reports both the maximum intermediate iteration residual and the maximum residual at the converged trial, so the solver's actual sample-port tolerance can be reviewed directly. The mechanics and convergence tolerance are unchanged. Windows verification: Push #1019 and PR #1020 both passed Windows x64/MSVC Standalone/VST3 and CTest 19/19. The production diagnostic reported maximum converged force residuals of 1.42108547e-14 / 1.42108547e-14 / 1.77635684e-14 N at 1×/2×/4×, distinct from the 1.82695414 / 1.82680782 / 1.82677107 N maximum across all intermediate trials.

## Stage 36 — actual production course/48-mode soundboard energy diagnostic

Added a 1,024-sample, per-output-sample energy diagnostic using the actual three-string course model and production 48-mode, eight-port orthotropic soundboard. It repeats with 1×/2×/4× course integration refinement while keeping the same 48 kHz production plate transition and modal basis.

The test reproduces the processor's common-force fixed-point solve: each course trial starts from the same pre-sample state, receives the plate's affine midpoint displacement and interval-average force-conjugate velocity, then returns its sample-average contact force. The converged course state is committed once and the same eight-zone force vector advances the board once.

The combined energy calculation replaces the course's held-midpoint interface spring potential with the actual board boundary displacement at each sample boundary. It records separately course stored-energy change, plate ZOH stored-energy change, course dissipation, plate dissipation, board/course port-work mismatch, signed hammer-contact audit terms, and raw/adjusted global residuals. Results are printed at all three refinement factors. No arbitrary global energy tolerance has been introduced; this first pass measures the full production residual and its components before defining a physically justified acceptance limit.

Windows evidence: Push #1017 and PR #1018 both passed the Windows x64/MSVC Standalone/VST3 build and CTest 19/19. Maximum raw global residuals were 1.16894535e-6 / 1.17975885e-6 / 1.18248441e-6 J at 1×/2×/4×. Maximum adjusted residuals after subtracting the signed hammer-contact audit were 2.79780063e-8 / 8.89521598e-9 / 6.28974150e-9 J; accumulated absolute adjusted residual decreased from 6.26622276e-6 J to 2.24535025e-6 J. Maximum board/course port-work mismatch was 2.21922632e-19 J. No global energy tolerance was invented. Listening approval remains **NOT APPROVED**.

# Gameand development log

This log records the active physical-engine implementation stages and their verified outcomes. Build/numerical success and acoustic listening approval are separate decisions.

## Stage 29 — direct FP64 generalized eigensolve

The production plate solver was changed to compute the lowest requested generalized eigenpairs with a direct FP64 Cholesky-whitened symmetric solve for supported small systems, retaining the sparse route for larger systems. Tests evaluate generalized residuals, mass normalization and mass orthogonality.

## Stage 30 — production plate compliance in note tuning

The per-key string-tension solve was connected to the same prepared production plate used by the renderer. It evaluates key-position modal residues and incorporates plate compliance with the bridge contact spring.

## Stage 31 — exact spring/plate condensation

The spring/plate interface contribution was corrected using the exact complex rank-one Schur condensation. No empirical pitch multiplier was introduced.

## Stage 32 — exact sampled midpoint transfer

The key-tuning calculation was aligned to the actual sample-domain midpoint displacement used by the board/course port. The per-key solve uses the production modal basis and eight-zone interpolation.

## Stage 33 — exact ZOH state transition

Each damped plate mode now propagates both displacement and velocity under force held constant for one output interval. The eight-port midpoint and interval-average velocity maps, modal storage, forced-interval loss and per-key sampled transfer all use the same state-space realization.

Windows evidence: Push #1011 and PR #1012 both built Standalone/VST3 and passed CTest 19/19. The actual A4 course-bridge estimate was 440.285 Hz. The 48-mode eigenbasis maximum relative residual was 3.42941e-10; mass-normalization and orthogonality errors were 3.64153e-14 and 3.02964e-15.

## Stage 34 — exact endpoint velocity API

Removed the remaining displacement-difference estimate from the physical bridge-velocity observation. The public point-velocity API now projects the propagated modal velocity state. The separate interval-average velocity remains the variable for force-conjugate port work. Added independent analytic endpoint-velocity tests for both a small plate fixture and the production board.

Windows evidence: Push #1013 and PR #1014 both built Standalone/VST3 and passed CTest 19/19. The A4 course-bridge estimate remained 440.285 Hz. The candidate ZIP was published from PR #1014.

## Stage 35 — align research and repository records with the active engine

Updated the README, status, research and donor-engine audit so they describe the current two-dimensional orthotropic plate, simultaneous eight-zone port solve and exact ZOH state. The research record now distinguishes local discrete port-work closure from the still-open complete nonlinear instrument energy ledger, and identifies instrument-specific geometry, measured modal data and acoustic calibration as remaining gates.

Windows validation of the documentation-alignment base: PR #1015 passed Windows x64/MSVC Configure, Standalone/VST3 build, CTest 19/19, artifact upload and candidate Release publication. Candidate: [candidate-build-1015](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1015).

## Current source and acceptance state

- Physical engine commit: `94e7146daf44722abb35db7279904aa2dde10017`.
- Documentation-alignment base: `cec0c55ab9c0bd6f8a2b1357861052f1b0ded205`.
- Branch: `physics/soundboard-modal-redesign`.
- PR #4 remains open and has not been merged.
- Latest Windows candidate: [candidate-build-1015](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1015).
- The structural and radiation parameters remain generic rather than fitted to one measured piano.
- Listening approval remains **NOT APPROVED**.
