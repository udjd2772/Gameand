# Gameand development log

This log records the current physical-engine implementation stages and their verified outcomes. The source of truth is the branch head linked below; the listening decision remains separate from build and numerical verification.

## Stage 29 — direct FP64 generalized eigensolve

The production plate solver was changed to compute the lowest requested generalized eigenpairs with a direct FP64 Cholesky-whitened symmetric solve for supported small systems, retaining the sparse route for larger systems. The tests evaluate the assembled generalized eigenpair residuals, mass normalization and mutual mass orthogonality.

## Stage 30 — production plate compliance in note tuning

The per-key string tension solve was connected to the same prepared production plate used by the renderer. It evaluates key-position modal residues and incorporates plate compliance with the bridge contact spring.

## Stage 31 — exact spring/plate condensation

The spring/plate interface contribution was corrected using the exact complex rank-one Schur condensation. The approximation was not converted into a fitted pitch multiplier; the A4 acceptance interval stayed unchanged.

## Stage 32 — exact sampled midpoint transfer

The key-tuning calculation was aligned to the actual sample-domain midpoint displacement used by the board/course port. The per-key solve uses the production modal basis and eight-zone interpolation.

## Stage 33 — exact ZOH state transition

Each damped plate mode now propagates both displacement and velocity under force held constant for one output interval. The eight-port midpoint and interval-average velocity maps, modal storage, forced-interval loss and per-key sampled transfer all use that same state-space realization.

Windows evidence: Push #1011 and PR #1012 both built Standalone/VST3 and passed CTest 19/19. The actual A4 course-bridge estimate was 440.285 Hz. The 48-mode eigenbasis maximum relative residual was 3.42941e-10; mass-normalization and orthogonality errors were 3.64153e-14 and 3.02964e-15.

## Stage 34 — exact endpoint velocity API

Removed the remaining displacement-difference estimate from the physical bridge-velocity observation. The public point-velocity API now projects the propagated modal velocity state. The separate interval-average velocity remains the variable for force-conjugate port work. Added independent analytic endpoint-velocity tests for both a small plate fixture and the production board.

Windows evidence: Push #1013 and PR #1014 both built Standalone/VST3 and passed CTest 19/19. The actual A4 course-bridge estimate remained 440.285 Hz. The maximum relative plate eigenpair residual remained 3.42941e-10. The candidate ZIP was published from the PR run.

## Current source and acceptance status

- Source: `94e7146daf44722abb35db7279904aa2dde10017`.
- Branch: `physics/soundboard-modal-redesign`.
- PR #4 remains open; it has not been merged.
- Current Windows artifact: [candidate-build-1014](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1014).
- The model remains generic and awaits instrument-specific physical/acoustic calibration.
- Listening approval remains **NOT APPROVED**.
