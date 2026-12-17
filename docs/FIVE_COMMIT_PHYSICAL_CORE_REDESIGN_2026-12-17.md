# Five-commit physical-core redesign — 2026-12-17

## Scope and non-negotiable invariants

This plan caps the redesign series at **five substantive commits** on
`physics/monolithic-core-redesign`, based on source head
`84af129c50dc412cdf8ce57b1268eac1512bf531`. A commit is not a completion
claim. The engine is complete only when the physical model, numerical
verification, Windows build, performance gates and user listening acceptance
are all honestly classified. No acceptance result may be manufactured to fit
the commit limit.

Preserve throughout:

- FP64 for all mechanical states, coefficients, integration, modal projection,
  energy ledgers and internal audio signals. Conversion is permitted only at
  the final host output boundary.
- All 1,083 soundboard states and all eight spatial bridge zones.
- The user-selectable 32/64/128/256/384 voice ceiling, default 128. No
  automatic voice reduction, mode truncation, substep reduction or quality
  fallback.
- Allocation-free, lock-free audio callback behavior.
- Windows x64/MSVC Actions as the authoritative build/test environment.
- Every failure and every build run remains in the chronological record.
  CI success is not acoustic approval; no candidate is listening-approved
  without the user's explicit listening decision.

## Evidence forcing a redesign

At `84af129`, the production route still advances each course against a
sample-held board state and advances the shared board only after all voices.
This is not a simultaneous power-conjugate coupling scheme. The eight-course
synchronized reference closes its force and port-work equations, but its
4,096-sample test solve costs about 1,277 ms on the hosted Windows runner and
is not suitable for direct insertion into the callback.

The 2026-12-17 Windows run `50023007616` compiled Standalone and VST3 but
failed CTest 2/9:
- the eight-port energy-port reference omitted registration of the eight
  requested board-port projections, so its affine offsets remained stale;
- the 12-note processor render measured RTF 1.32952 and failed the existing
  real-time gate. Do not relax this threshold or claim a performance pass.

The board itself is also only a diagonal clamped-beam product approximation,
not a full coupled 2-D orthotropic plate eigensolution. The modal-formulation
audit explains the missing off-diagonal (D_{12}) and (D_{66}) coupling.
Its generic parameters and radiation transfer are not instrument-calibrated.

## Five-commit execution contract

### Commit 1 — Power-port contract and baseline integrity
- Give the board an explicit request-and-return API for next-sample affine
  power-port intercepts. A caller cannot read a stale intercept without
  registering the port for the next modal projection.
- Correct the eight-port reference to request all eight ports and preserve
  its strict energy/work assertions.
- Record the exact #730 failure and the redesign boundary. No tolerance
  relaxation, mode-count change, FP32 path or test suppression.

### Commit 2 — Canonical coupled mechanical state
- Consolidate production ownership around one shared piano-system state:
  active courses, their bridge coordinates, shared board state and a single
  sample/substep scheduler.
- Add deterministic pre-state snapshots/trial evaluation/commit semantics so
  nonlinear course forces can be evaluated against candidate board port
  states without mutating committed state multiple times.
- Remove the staggered sample-held production path only after the replacement
  uses one documented discrete-time interface and closes the full interface
  spring/storage/work ledger for one course and two distinct zones.
- Keep existing isolated models as test baselines until the canonical path
  passes independent regressions.

### Commit 3 — Geometry-dependent orthotropic soundboard
- Replace the diagonal product-frequency approximation with a documented
  FP64 generalized mass/stiffness eigenproblem retaining the separate
  (D_{11},D_{22},D_{12},D_{66}) terms and their off-diagonal integrals.
- Represent the declared geometry/topology (plate regions, ribs, main bridge,
  cutoff regions and rim/frame boundary coordinates) explicitly; do not
  substitute another piano's measured frequencies as direct tuning targets.
- Normalize eigenvectors by generalized modal mass; derive eight-zone bridge
  residues and radiation transfer from those same eigenvectors.
- Keep all 1,083 required states represented. Validate eigen residuals,
  positive mass/stiffness, reciprocity, convergence and mode ordering.

### Commit 4 — Full causal piano chain and calibrated observables
- Integrate hammer/felt contact, stiff-string courses, moving bridge, shared
  board and radiation in the canonical system; include unison courses,
  dampers and pedal state without one-way excitation shortcuts.
- Separate physical damping, radiation power and numerical dissipation in
  the energy ledger.
- Use documented scale/material sources and explicit calibration status.
  Add independent pitch/inharmonicity, force/compression, decay, bridge
  mobility and radiated-pressure comparisons. Do not claim a calibrated
  instrument where measured reference data are unavailable.

### Commit 5 — Real-time hardening and acceptance package
- Optimize only measured bottlenecks while preserving FP64, mode count,
  integration accuracy and user-selected polyphony semantics.
- Validate 1/6/12/32/64/128/256/384 active-voice cases where runner time allows,
  all selectable sample rates, float and double host buffers, MIDI/pedal
  behavior, long-decay stability and multi-zone energy balance.
- Update architecture, research traceability, status, development log and
  release history with exact source SHA, Actions run, logs, metrics and
  artifact digest.
- Publish a diagnostic artifact only if packaging succeeds; mark it
  NOT APPROVED FOR LISTENING until the user explicitly accepts its sound.

## Stop conditions

If a required physical or numerical gate remains open after the fifth commit,
the work must be reported as **not complete** rather than hiding the failure,
loosening tests, deleting baselines, or calling a compile a piano. The five
commits are a strict maximum, not permission to replace scientific validation
with rushed approximations.
