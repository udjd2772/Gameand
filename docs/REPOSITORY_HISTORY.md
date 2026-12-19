# Repository state and branch record

**Current audit:** 2026-12-20  
**Repository:** `udjd2772/Gameand`  
**Working branch:** `physics/soundboard-modal-redesign`  
**Physical engine commit:** `94e7146daf44722abb35db7279904aa2dde10017`  
**Documentation-alignment base:** `cec0c55ab9c0bd6f8a2b1357861052f1b0ded205`  
**Pull request:** [#4](https://github.com/udjd2772/Gameand/pull/4), open against `main`.

## Current implementation

The active production soundboard is a two-dimensional orthotropic Kirchhoff–Love plate assembled with C1 Hermite finite elements and solved as a generalized symmetric eigenproblem. The current production configuration uses an 8×6 mesh, clamped perimeter constraints, a 48-mode FP64 basis and eight bridge ports. Sample-domain board dynamics use an exact ZOH displacement/velocity state transition.

The active note path uses prepared one-, two- or three-string courses with a shared hammer/felt state and course bridge coordinate. The processor solves active course reactions against the common affine board-port response before advancing the shared board once.

## Latest source and CI evidence

- Stage 33 ZOH soundboard state: commit `9408d5239fbb8c0b7acfc47bbcf3c53eb040fa44`.
- Stage 34 exact endpoint velocity: commit `94e7146daf44722abb35db7279904aa2dde10017`.
- Windows Push #1013: [run 50512673960](https://github.com/udjd2772/Gameand/actions/runs/50512673960), success, CTest 19/19.
- Windows PR #1014: [run 50512677732](https://github.com/udjd2772/Gameand/actions/runs/50512677732), success, CTest 19/19.
- Documentation alignment PR #1015: [run 50514053027](https://github.com/udjd2772/Gameand/actions/runs/50514053027), success, CTest 19/19, artifact and candidate Release published.
- Latest candidate: [candidate-build-1015](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1015).

## Acceptance status

PR #4 has not been merged. Successful Windows runs establish only the build and named numerical regressions. Board geometry, material parameters and radiation remain generic rather than fitted to one measured piano. Full instrument energy calibration and human listening assessment remain open.
