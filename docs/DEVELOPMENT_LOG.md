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
