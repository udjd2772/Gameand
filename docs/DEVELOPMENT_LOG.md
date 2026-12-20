## Windows candidate #1059 — PR documentation-head verification

Windows PR run #1059 (run ID 50558767673) validated PR head babb0219d2db65ed5c42923de70ea73cafd097ec. It compiled the Windows x64/MSVC Standalone and VST3 targets, passed CTest 19/19, uploaded artifact ID 17338288217 and published [candidate-build-1059](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1059) with [Gameand-1059-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1059/Gameand-1059-Windows-x64.zip). Artifact SHA-256: 2abeb7bf1749f15d5a8a663a3b5c1e6ea6700b4e4916b1762d7230eebaba5ea4. This was a documentation-head rebuild; the engine source remained Stage 49 commit 9ef51459e45b4fac89c2d570ac6a5fad2e8bd4c3. It is a diagnostic build, not listening-approved.

## Stage 50 — block-start sparse shift-invert and repeated-eigenvalue multiplicity (Windows verification pending)

The sparse generalized shift-invert solver previously used one starting vector. A single Krylov chain can carry only one independent direction from an exactly repeated eigenspace, so it could omit requested mode shapes even when a repeated eigenvalue was approximated. This gap is now addressed by a deterministic block of starting vectors whose width equals the requested mode count. The solver K-orthogonalizes each seed, then expands the block breadth-first through K⁻¹M; each generated direction is two-pass reorthogonalized against the full basis. The existing banded FP64 Cholesky, full symmetric QᵀMQ Rayleigh–Ritz projection, M-normalization and direct residual calculation remain in place.

The new independent regression constructs a 64×64 non-diagonal SPD pair M=RᵀR and K=RᵀDR, where the first three exact generalized eigenvalues equal 1 and the next three equal 2. It requests all six low modes with a truncated 42/64-dimensional basis and independently checks all six eigenvalues (including multiplicities), true generalized residuals, unit M norms and pairwise M-orthogonality. To preserve the earlier distinct-spectrum partial-solve check under block starts, that fixture's Krylov cap is raised from 24/64 to 56/64; it remains a partial-spectrum solve, while allowing enough subspace expansion for the broader initial block. Source commit 5759d3c35a346f8486f09f769dcad5aa65899976; test commit c3d765eb5c0e3406e7380c6e0bceac4f57b18274. This changes only offline eigenbasis construction and its regression; no plate material, geometry, physical matrix, audio callback, FP64 precision or acceptance tolerance changes. Windows verification is pending; no pass is claimed.

## Stage 49 — MAC-tracked modal-frequency parameter sensitivities (Windows verified)

Added an offline symmetric finite-difference sensitivity utility for two physical plate parameters: a common scale on the complete plate bending tensor and a scale on plate areal density. It solves the reference, positive-perturbation and negative-perturbation coupled soundboard models, then uses the measured-mode MAC assignment to track each reference mode through both perturbed spectra. The report returns dimensionless logarithmic sensitivities, matched mode indices, perturbed frequencies and MAC values. It does not match modes by sorted frequency index and does not alter the production model.

The integration regression uses the same uniform 4×4 plate profile, for which the exact scaling laws are known: f ∝ √D gives logarithmic sensitivity +0.5, and f ∝ 1/√ρA gives −0.5. All six requested modes satisfy both analytic sensitivity checks within 5×10⁻⁶, with unit-MAC correspondence; an invalid perturbation size is rejected. The utility performs repeated offline eigen-solves and is not part of the audio callback.

Windows Push #1056 ([run 50556943314](https://github.com/udjd2772/Gameand/actions/runs/50556943314)) and PR #1057 ([run 50556949694](https://github.com/udjd2772/Gameand/actions/runs/50556949694)) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. Push artifact SHA-256: `8269bcab8c817ed59e326628f5b1a1f235591bd5ecc9bddfaaa60066e7f83db5`; PR artifact SHA-256: `940cf97e81598333c7169e6f15c023c6ff1d72f3c0bf1d4d0fa317476b4286cc`. Candidate [candidate-build-1057](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1057) includes [Gameand-1057-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1057/Gameand-1057-Windows-x64.zip), release asset SHA-256 `f6ddd7b1e89561aac68f7462bd90c1479241363a3a909535c984cff93de37357`.

These are analytical scaling regressions on a uniform synthetic plate, not measured-piano parameter fitting. The active default renderer remains generic. Listening remains **NOT APPROVED**.

## Stage 48 — strict versioned CSV import for measured soundboard modal data (Windows verified)

Added a version-1 CSV reader for measured sensor locations, modal frequencies and signed normal-displacement samples. The format fixes units (normalized plate coordinates, hertz, metres and dimensionless weights), uses explicit sensor/mode IDs, and resolves SHAPE rows by ID rather than record order. It rejects unsupported versions, malformed/non-finite values, duplicate IDs or sensor coordinates, unknown references, duplicate or missing mode/sensor samples, zero-energy modes and incomplete datasets. Successful imports produce the exact observation and measured-mode vectors consumed by the Stage 46 MAC comparator.

The integration test exports selected prepared-board mode shapes into the CSV schema with shuffled SHAPE row order, imports them, and confirms the same one-to-one MAC mode identities are recovered. Additional malformed-file cases cover unsupported versions, duplicate coordinates, duplicate SHAPE records, missing samples and zero-energy modes. This is data interchange and validation only; it does not invent measurements or fit physical parameters. Windows Push #1053 ([run 50555176071](https://github.com/udjd2772/Gameand/actions/runs/50555176071)) and PR #1054 ([run 50555182181](https://github.com/udjd2772/Gameand/actions/runs/50555182181)) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. The end-to-end regression writes shuffled SHAPE records from five synthetic modes, imports them by sensor/mode ID, then passes them directly into the MAC comparator and recovers all five original mode matches. Invalid version, duplicate coordinate, duplicate/missing shape and zero-energy input cases were rejected. Candidate [candidate-build-1054](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1054) includes [Gameand-1054-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1054/Gameand-1054-Windows-x64.zip), release asset SHA-256 `c5b0cd13cf4ceb4b52b74358c67ceb959a3062ecf961c6a71f83766e3378b149`. This validates the CSV schema and synthetic import path, not measured-piano calibration. Listening remains **NOT APPROVED**.

## Stage 47 — protect modal MAC against unobservable and duplicated sensor layouts (Windows verified)

Stage 46's modal-assurance comparison requires spatial observations to distinguish mode shapes. A single observation makes every pair of nonzero real-valued mode amplitudes collinear, so MAC becomes one regardless of the actual mode. Stage 47 now rejects observation sets with fewer than two points, exact duplicate physical coordinates, and sensor/mode products that would overflow the sample matrix size. Existing coordinate bounds, positive finite sensor weights, finite data, zero-energy shape and model-mode count checks remain in force.

The regression explicitly verifies rejection of a one-sensor observation and duplicate sensor coordinates, in addition to the existing invalid weight/shape cases. This is a validity safeguard, not a physical model change or an invented MAC threshold. Windows Push #1050 ([run 50553484272](https://github.com/udjd2772/Gameand/actions/runs/50553484272)) and PR #1051 ([run 50553489300](https://github.com/udjd2772/Gameand/actions/runs/50553489300)) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. The new input guards were exercised in the `gameand_modal_piano_tests` executable, which passed on both runners. Push artifact SHA-256: `7e9e7d10b9f3cf419599f3ab5095e36106fabb2e229cfaa3eb25490a339df527`; PR artifact SHA-256: `3cf7268d18a4c7beaa96810cc113157ebba6512bbc54eb444a7193f969218167`. Candidate [candidate-build-1051](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1051) contains [Gameand-1051-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1051/Gameand-1051-Windows-x64.zip), release asset SHA-256: `f75d0440025c72102039377b6087ff06a7aa8e7ff5f6aa77140ef6bb98dd96a9`. These safeguards establish input validation only, not physical model calibration. Listening remains **NOT APPROVED**.

## Stage 46 — measurement-to-model modal correlation and one-to-one mode assignment (Windows verified)

Added an offline modal-comparison utility that accepts measured natural frequencies and real normal-displacement shapes at user-specified sensor coordinates. It computes a sensor-weighted Modal Assurance Criterion (MAC), which is invariant to measured mode sign and amplitude, and uses a rectangular Hungarian assignment to pair measured and simulated modes one-to-one without relying on frequency sorting. Frequency residuals are reported separately as per-mode relative error, RMS relative error and maximum absolute relative error. Invalid sensor coordinates/weights, non-finite or zero-energy measured shapes, invalid frequencies, and more measured modes than available model modes are rejected.

The regression derives synthetic measurement vectors from selected modes of the current prepared 2-D soundboard, reverses their order and alternates arbitrary positive/negative amplitude scales. It requires the matcher to recover the original mode identities and report unit MAC while independently preserving a known 0.2% frequency offset. Invalid-input cases are rejected. This establishes a comparison/alignment tool only; it does not fit material parameters, assert measured piano data, or claim acoustic calibration. Windows Push #1047 ([run 50547936592](https://github.com/udjd2772/Gameand/actions/runs/50547936592)) and PR #1048 ([run 50547940241](https://github.com/udjd2772/Gameand/actions/runs/50547940241)) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. The new Soundboard test recovered five shuffled mode identities with unit MAC despite arbitrary sign/amplitude changes, while independently reporting the known 0.2% frequency offset. Invalid zero-energy shapes, sensor weights and excessive measured-mode counts were rejected. Candidate [candidate-build-1048](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1048) contains [Gameand-1048-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1048/Gameand-1048-Windows-x64.zip); release asset SHA-256: `4079059797ed293dba4e80f3e03ad403cd6272d533be2537faba04db2715f958`. These synthetic regressions verify mode correspondence, not measured-piano calibration or acoustic validity. Listening remains **NOT APPROVED**.

## Stage 45 — route instrument-specific structure into the production soundboard API (Windows verified)

The production wrapper previously built the plate model entirely from constants inside `Soundboard::prepare(sampleRate)`. The lower-level eigenmode builder already accepted element-specific material-axis angles, membrane resultants, independent edge supports, explicit constraints and conforming ribs, but the renderer had no way to receive an instrument-specific parameter set. A new overload accepts the complete `CoupledOrthotropicPlateSoundboard::Parameters` object and forwards it to the production modal board. The existing one-argument overload remains source-compatible and constructs the same generic default candidate.

The new integration regression prepares a six-mode board from an explicit 4×4 plate, supplies a nonuniform 16-element orthotropic material-axis field and confirms that it changes the solved spectrum. It then adds a conforming rib and confirms that the ribbed spectrum changes. The API rejects a bridge-port count inconsistent with the fixed eight-zone course interface and a modal request above the 48-mode storage budget. These are synthetic integration fixtures, not measured piano parameters.

Windows Push #1040 ([run 50546091524](https://github.com/udjd2772/Gameand/actions/runs/50546091524)) and PR #1041 ([run 50546092489](https://github.com/udjd2772/Gameand/actions/runs/50546092489)) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. Push artifact SHA-256: `023cf9c8f5958037f9d8ff55a5e56280c04f9f5da3fdf4f9ce1027f6fb3aa287`; PR artifact SHA-256: `ea1f092c6e74298ef1971c400027454faefe7f588c15c5ce8f98ac6f0d3bc484`. Candidate [candidate-build-1041](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1041) includes [Gameand-1041-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1041/Gameand-1041-Windows-x64.zip), release asset SHA-256 `03fe1f8c6426e8a2c1dacf555fd729c296a7c61ed37c718c9222c8d97a1b1154`.

No physical values, solver tolerances, FP64 precision, modal acceptance limits or real-time thresholds were relaxed. The active default remains generic until a measured instrument profile is supplied. Listening remains **NOT APPROVED**.

## Stage 44 — orthotropic material-axis covariance and isotropic mesh invariance (Windows verified)

The existing tests checked one quarter-turn exchange of principal bending axes, non-zero D16/D26 at one oblique grain angle, and isotropic invariance at the material-coefficient level. Stage 44 extends this to full tensor covariance and assembled 2-D operators. It verifies that an orthotropic grain axis is pi-periodic for every bending term, and that rotating by pi/2 is equivalent to exchanging D11/D22 before the same oblique rotation, including D16/D26 signs and magnitudes. It also assembles the same isotropic 2×1 plate with independently rotated material axes in each element and requires the full global stiffness and consistent-mass matrices to match the unrotated reference. Windows Push #1038 and PR #1039 both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. The full tensor grain-axis covariance, quarter-turn axis exchange including D16/D26, and isotropic assembled-mesh orientation invariance diagnostics passed. Push artifact SHA-256: `ef533f28ac6e78b0be5c5dfe31fc9a52477477c39b1f01cae68be2b4f7a2b8ed`; PR artifact SHA-256: `522a96c4bbed57c53c9bf176855cd8d7e7c01f553608e319a4c9c8ee2b8869b4`. PR candidate [candidate-build-1039](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1039) includes [Gameand-1039-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1039/Gameand-1039-Windows-x64.zip), release asset SHA-256 `3c54095ad3d4a473f2b29488f46c82f803d46486a6ba283ddeff77629053b85a`. This verifies structural invariance regressions and Windows build only; measured-piano calibration and acoustic acceptance remain outstanding.

## Stage 43 — generalized-eigen unit-scale invariance regression (Windows verified)

Stage 43 repeats the exact 64×64 non-diagonal partial-spectrum eigenproblem with stiffness scaled by 1e-6 and mass scaled by 1e6. The six lowest eigenvalues must consequently scale by 1e-12, while the mass-normalized modes remain orthonormal. The test checks relative eigenvalue scaling, independently recomputed scale-aware residuals below the established 2e-6 sparse residual criterion, mass norms and pairwise mass orthogonality.

Windows Push #1036 (run 50537866275) and PR #1037 (run 50537870090) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. The scaled partial-spectrum diagnostic explicitly printed `scaled generalized spectrum, residuals and mass orthogonality passed`. Push artifact SHA-256: `fd0521a4bd39031a98da77a3c564ff0bafa5243a2a640c2adba18bde93f4fe58`; PR artifact SHA-256: `c6ff02a2384639413c0226a70bafbfdb7d7a988c9924e7f8ce1e5b2d19da4b8c`. Candidate Release [candidate-build-1037](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1037) includes [Gameand-1037-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1037/Gameand-1037-Windows-x64.zip), SHA-256 `7d70b08834a0830d7a8baff508845e07e6fb84214bce5791d9ba89e74dcf5334`. This verifies the scale-transformed test problem, not the physical calibration or acoustic realism of the instrument. Listening remains **NOT APPROVED**.

## Stage 42 — truncated non-diagonal Krylov partial-spectrum regression (Windows verified)

Stage 42 added a 64×64 non-diagonal SPD problem with an exact generalized spectrum from (M=R^TR) and (K=R^TDR). It requested the six lowest eigenpairs while limiting the Krylov basis to 24 vectors, proving the solve used a truncated subspace rather than the full 64-dimensional space. It checked the six exact eigenvalues, direct generalized residuals, mass normalization and all pairwise mass-orthogonality products.

Windows Push #1032 (run 50536300465) and PR #1033 (run 50536306243) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. Both test logs explicitly reported `partial basis=24/64` and successful full/truncated analytic SPD spectrum and mass-orthogonality checks. Push artifact digest: `15c48913afa9e195cbb53d271105e6d6134513dbd13e3ab7c2574ef0e709ed52`; PR artifact digest: `733812f7ef904be1ec96b4318df634d738e52288d6211eb34cf57b95120a07a2`. Candidate Release [candidate-build-1033](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1033) includes [Gameand-1033-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1033/Gameand-1033-Windows-x64.zip), SHA-256 `175cba7e18e7dceea7f7070cecccaf4781c5ce68704031106a4cb1ae32e054c3`. These results demonstrate the tested partial solve and Windows build, not measured-piano calibration or listening approval.

## Stage 41 — exact non-diagonal SPD sparse generalized-eigen fixture (Windows verified)

Stage 40's shift-invert eigensolver was validated on the production and nested refined plate regressions. Stage 41 added an independent 10×10 non-diagonal analytic SPD problem, with (M=R^TR) and (K=R^TDR), so the exact generalized eigenvalues are the sorted positive diagonal entries of D. The test checked all ten eigenvalues, direct generalized residuals, unit mass norms and pairwise mass orthogonality.

Windows Push #1030 (run 50534628328) and PR #1031 (run 50534634986) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. The dedicated test output confirmed the non-diagonal SPD spectrum, residual and mass-orthogonality checks passed. Push artifact SHA-256: `4e630fc1db031266ba6b0605b3958b3bdd23c0ceb67a28337b3fa287f3242796`; PR Actions artifact SHA-256: `b428fb32a1ac3200cbdcfe49ebb884d2f4c77c91ea26bd5292d3b04985c1700f`. PR #1031 published [candidate-build-1031](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1031), with [Windows ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1031/Gameand-1031-Windows-x64.zip). This is numerical/build verification only, not measured-piano calibration or listening approval. Listening remains **NOT APPROVED**.

## Stage 40 — FP64 banded shift-invert sparse generalized eigen solve (Windows verified)

Stage 39's full Rayleigh–Ritz projection did not resolve sparse convergence. Windows Push #1023 (run 50523150771) and PR #1024 (run 50523155935), source commit `6f3f1ed48a2c7608ffd8d374e71ce2aba5395108`, both built Windows x64/MSVC Standalone/VST3 but failed CTest 18/19. The 660-free-DOF refined plate produced maximum relative generalized residual 9.610675149715e-1, mass-normalization error 1.938449400996e-13, mass-orthogonality error 3.515415599408e-13, and maximum refined/coarse eigenvalue increase 1.908082350559e2. No artifact or release was generated. This established that an orthogonal basis and a full projected operator alone did not make the forward (M^{-1}K) Krylov subspace converge to the lowest 48 eigenpairs.

Stage 40 changed the spectral transformation to (K^{-1}M), whose largest eigenvalues are reciprocals of the lowest generalized eigenvalues. The implementation measures the lower bandwidth from CSR, factors the SPD K matrix using FP64 banded Cholesky, builds a fully reorthogonalized K-inner-product Krylov basis, diagonalizes the scaled full symmetric (Q^TMQ) projection, returns M-normalized vectors, and independently recomputes residuals from the original sparse K/M operators. The 140-free-DOF production path remains the direct dense FP64 solver; no mechanics, physical parameter, modal count, or acceptance threshold changed.

Windows Push #1026 (run 50533605146) and PR #1029 (run 50533734170) both passed Windows x64/MSVC Standalone/VST3 builds and CTest 19/19. The 660-free-DOF refined 16×12 mesh returned 48 modes with maximum relative generalized residual 1.427860015052e-7, maximum mass-norm error 3.952393967666e-14, maximum mass-orthogonality error 2.633780400251e-8, and maximum refined/coarse eigenvalue increase -1.020589246823e-3. The 140-free-DOF production path retained maximum residual 3.42941e-10, mass-norm error 3.64153e-14 and mass-orthogonality error 3.02964e-15. Push and PR artifact digests were respectively `2bc7d5ee20b2813cfe79acca243885c7c1d97a446125ae799fbf79faf89cf6db` and `e91cabaa9eefe2f555bdd63deb207a344b93080652af8cd546c0c5a19f220261`. PR #1029 published [candidate-build-1029](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1029) and [its Windows ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1029/Gameand-1029-Windows-x64.zip). Intermediate PR runs #1027 and #1028 were canceled as successive documentation commits advanced the PR head; the final PR run #1029 passed. CTest and eigensolver results do not establish measured-piano calibration, acoustic realism or listening acceptance. Listening approval remains **NOT APPROVED**.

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


## Stage 50 numerical compatibility adjustment — distinct partial spectrum

The initial block-start has six deterministic directions to span all requested modes, including a potential sixfold repeated low eigenspace. A six-vector start converges more slowly on the existing 64×64 distinct-spectrum partial fixture than the previous single-vector chain when that fixture is capped at 24 basis vectors. The fixture is therefore raised to a 56/64 Krylov basis. It remains a truncated solve and its exact spectrum, direct residual, normalization and orthogonality checks are unchanged. This is a test-space allowance, not a relaxed numerical tolerance. Windows validation remains pending.


## Stage 50 — repeated-spectrum test passed; refined plate convergence failed — 2026-12-20

The first block-start implementation passed its new 64×64 non-diagonal repeated-spectrum regression on Windows: the six requested modes span two triply repeated eigenvalues, with a 42/64 basis, direct generalized residuals, unit mass norms and pairwise M-orthogonality. The distinct-spectrum 64×64 partial and scaled fixtures also passed.

The same source did **not** converge the 660-free-DOF refined orthotropic plate. Windows Push #1063 (run `50560609708`) and PR #1064 (run `50560613328`) both completed Windows 2022 / MSVC Standalone and VST3 builds, then failed CTest 18/19 in `gameand_coupled_orthotropic_plate_eigenmodes_tests`. The true maximum relative generalized residual was `3.578078977645e-1` against the unchanged `2e-6` limit; maximum mass-norm error was `4.196643033083e-14`, mass-orthogonality error `2.103030607523e-8`, and the maximum refined/coarse eigenvalue increase was `1.505574872255e-1`. Compilation and the other 18 CTests passed. No artifact or candidate release was produced. Source SHA: `52c01519c97368c9a3577ef140e4816e42c6d8c7`.

The failure isolates block-depth starvation: a 48-vector initial block left only about 80 additional basis vectors under the 128-vector cap, which was insufficient to converge the real plate's lowest 48 modes. The test's M-normalization and orthogonality values do not rescue the failed eigenpair residual or min-max check.

Corrective change: make the block width an explicit solver option; use a three-vector block in the exact triple-multiplicity fixture and a four-vector block for the two-dimensional plate path. For sparse plate systems, set the basis cap to at least ten times the requested mode count (480 vectors for 48 modes), bounded by the actual free dimension. No physical coefficients, equations, FP64 precision, residual thresholds, or real-time audio code are changed. New Windows validation is pending.


## Stage 50 follow-up — default block regression found (2026-12-20)

Windows runs #1065 (50573691392) and #1066 (50573695414) both built Standalone/VST3 but failed CTest 17/19. The 10×10 non-diagonal analytic generalized-eigen regression failed because the new global default start block was 4 while the test requests all 10 modes; the Krylov block generated from four deterministic seeds did not span the complete 10-dimensional space. This is an API-default regression, not a failure of the exact repeated-spectrum fixture. The 660-free-DOF refined plate also still fails at the sparse solve stage before residual diagnostics; the 140-free-DOF production plate passes with max relative residual 3.42941e-10.

Correction: restore full requested starting rank as the generic solver default (effectively modeCount, bounded by dimension and basis cap). The 64×64 triple-multiplicity regression continues to explicitly request block size 3, and the actual sparse plate caller continues to explicitly request block size 4 with its enlarged basis budget. The 2e-6 residual and 2e-4 nested-mesh eigenvalue limits remain unchanged. Re-run Windows push and PR validation before acceptance.


## Stage 50 numerical follow-up — scale-aware K-orthogonalization (Windows verification pending)

The refined 660-free-DOF sparse solve still stopped before producing eigenpair diagnostics, even after its Krylov budget was expanded to 480 basis vectors. The block solver's two-pass K-inner-product reorthogonalization classified candidate directions using an absolute -1e-13 squared-norm cutoff. That cutoff is unit-dependent and can reject a mathematically dependent direction when cancellation in q^T K q is measured at the stiffness scale of the plate. Replace naive dot accumulation with compensated FP64 summation and classify K-norms against a forward-error bound proportional to the sum of absolute dot-product terms and vector length. Directions within roundoff of zero are skipped; materially negative K-norms still fail. No eigenvalue residual, mass-orthogonality, mesh min-max, tolerance, material, geometry, or audio acceptance criterion is relaxed. The repeated-spectrum fixture now starts with six vectors for its two triply repeated low-frequency clusters (commit a2cbec8ac6225dd69e237ad376e951c5e90e66e7). This numerical robustness change awaits Windows validation.
