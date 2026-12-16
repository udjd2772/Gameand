# Shared Soundboard Port: Discrete-Time Energy Ledger and Coupling Redesign

Date: 2026-12-17  
Branch: `physics/soundboard-modal-redesign`  
Inspected source baseline: `0d937360e08467c4f9c4abdc55810be4d5a012c1`  
Status: design/verification specification; **no engine behavior changed by this document**.

## 1. Verified current execution order

The current production path is a partitioned, sample-held coupling:

1. Each `CoupledPianoCourse::renderOneSample()` advances its local hammer, string modes, bridge and optional private board modes through `substeps` internal steps.
2. If using the external shared-board port, `evaluate()` reads `externalBoardDisplacement` and `externalBoardVelocity`. Those values are held constant for every internal substep of that course sample.
3. The course integrates the bridge-contact force over its internal substeps and exposes `bridgeContactForceSampleAverageNewtons()`.
4. The processor accumulates the course reaction into the shared `Soundboard` input. The board then advances once through `Soundboard::render()`.
5. The board's newly projected port displacement/velocity are available to courses on a later audio-sample pass.

This is a staggered explicit partitioned scheme, not a simultaneous shared-state solve. Increasing the course's internal oversampling does not advance the shared board at those same substeps.

## 2. Why the existing diagnostics cannot certify global conservation

- `CoupledPianoCourse::storedEnergyJoules()` contains the course-local kinetic/potential terms, modal cross kinetic term, bridge-contact spring energy and felt potential. With an external board port, the board displacement is treated as an imposed held state; the course value is not a global course-plus-board energy.
- `Soundboard::modalEnergyDiagnosticJoules()` estimates velocity with `(current - previous) * sampleRate` and combines that with continuous-time modal potential. The source explicitly describes it as a proxy and does not claim the exact recurrence's discrete energy/work invariant.
- The board recurrence is advanced once per output sample, whereas the course/bridge port force is sampled and integrated across internal substeps. Consequently, a same-step action/reaction work identity cannot be inferred by adding the two existing energy getters.
- The interface dashpot diagnostic `c (v_course-v_board)^2` is non-negative and useful locally, but it does not close the spring-port work balance for the held external state.

These are diagnostic limitations, not proof that the current simulation is unstable. Existing passing regressions remain valid for the narrower properties they test; they must not be relabelled as global energy-conservation tests.

## 3. Sign convention and ledger quantities

Use a single explicit convention at every shared port:

- (F_p): force exerted by the course bridge on the board, positive in the board's generalized displacement direction.
- (v_p): board port velocity, positive in the same direction.
- (P_{c\to b}=F_p v_p): instantaneous power delivered from course to board.
- The board receives (+F_p); the course receives the reciprocal (-F_p). Therefore the same interface power must appear with opposite signs in the two subsystem ledgers.
- For a compliant contact, retain its recoverable spring energy exactly once in the global ledger, not once per subsystem. For a dashpot with relative velocity (v_r=v_c-v_b), dissipated power is (c v_r^2\ge0).

For each accepted synchronized step, record FP64 values for:
1. course kinetic and elastic energy (strings, bridge and hammer);
2. soundboard discrete stored energy;
3. contact spring energy, if present;
4. hammer/felt and other modeled internal recoverable energy;
5. external work entering from hammer/key excitation or other explicit sources;
6. string, bridge, board, damper and contact-dashpot dissipated work;
7. course-to-board interface work on each side, using the same force impulse and a consistent discrete port velocity quadrature;
8. residual (R=E_{n+1}-E_n-W_{external}+D), with signs fixed by the definitions above.

Do not silently absorb residual into damping, radiation, normalization, or a gain term. Report absolute residual and a scale-aware relative residual with a documented denominator and zero-energy handling.

## 4. Required numerical method decision

Before production implementation, compare two candidates against the same reference fixtures:

### A. Synchronized monolithic port step

Advance all active courses and the shared board on a common substep grid. Solve the coupled bridge/board contact state together, so the equal-and-opposite interface impulse is applied within the same step. This is the clearest reference implementation for correctness, but may be expensive for many active courses.

### B. Passive discrete-time port interconnection

Derive a discrete-time mobility/admittance representation for each course and the board using the actual integration/recurrence scheme. Interconnect the ports through a power-consistent discrete effort/flow pair. Do not assume that continuous-time trapezoidal work identities automatically hold for the current mixed recurrence/velocity-Verlet implementation.

The choice must be based on measured residual, convergence and Windows runtime measurements—not convenience or a relaxed physical tolerance. Keep FP64 state and coefficients and retain all active physical modes.

## 5. Regression matrix (must precede an acceptance claim)

1. **Single course + board, lossless:** zero string/bridge/board damping and zero contact dashpot; excite only through a defined initial condition or hammer source whose input work is measured.
2. **Two courses, distinct bridge zones:** simultaneous notes at spatially separated zones; verify equal/opposite port work and no unexplained growth.
3. **Multi-note load:** increase active courses while preserving identical per-course physical settings; verify residual does not scale pathologically with course count.
4. **Substep convergence:** repeat with increasing integration oversampling and compare state trajectories and ledger residual. Convergence must improve or remain bounded; oversampling must not be presented as a substitute for shared-board synchronization.
5. **Output-rate convergence:** repeat at supported sample rates with physically equivalent time horizons and compare modal/port trajectories.
6. **Damped cases:** separately account for each modeled dissipative mechanism; total stored energy may decrease, but the residual must still close after measured dissipated work is included.
7. **Passivity/stability:** no unexplained energy generation in lossless free response; no non-finite state; no hidden mode-count, precision, or integration-step reductions.

Each report must include compiler/toolchain, commit SHA, test command, sample rate, substeps, active mode/course counts, initial/final energy, cumulative input work, cumulative dissipation, absolute/relative residual and runtime. A CI pass alone is not acoustic validation.

## 6. Implementation sequence

1. Add read-only, allocation-free per-step ledger snapshots to the course and board without changing their integration.
2. Add independent unit tests for the discrete energy of each isolated subsystem using its exact recurrence/integrator—not a continuous-time proxy.
3. Build a synchronized single-course/board reference step and establish the sign/work identity.
4. Extend to two distinct zones and multiple courses.
5. Only after numerical closure, select and optimize the production coupling. Retain the reference path as an oracle.
6. Calibrate modal masses, residues, damping and radiation against measured piano data; generic provisional parameters are not a fitted instrument model.

## 7. Acceptance boundary

This document is a verified source inspection and engineering plan only. It does not implement the ledger, synchronize the shared board, calibrate the piano, or establish realistic listening quality. No acoustic-success claim is made. The current Windows Actions results certify only the exact build and tests named by those runs.
