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

## 8. Literature review and numerical-method implications — 2026-12-17

The literature supports treating the current sample-held interface as a numerical co-simulation boundary whose energy error must be measured, rather than assuming that equal-and-opposite force values alone guarantee a power-consistent exchange.

1. Rodríguez et al., “Energy-based monitoring and correction to enhance the accuracy and stability of explicit co-simulation,” *Multibody System Dynamics* 55 (2022), 103–136, DOI: [10.1007/s11044-022-09812-5](https://doi.org/10.1007/s11044-022-09812-5). The paper explicitly identifies discrete communication points and held subsystem inputs as sources of interface energy artifacts in explicit co-simulation. It develops power/energy residual monitoring and input correction using exchanged coupling variables. Relevance: Gameand’s course substeps consume a held board state, then the board advances later; this is exactly the class of partitioned-interface issue that requires a residual. The paper's correction algorithm is not copied blindly: Gameand must first define its own exact discrete storage and force/velocity port variables.
2. Kotyczka and Lefèvre, “Discrete-time port-Hamiltonian systems: A definition based on symplectic integration,” *Systems & Control Letters* 133 (2019), Article 104530, DOI: [10.1016/j.sysconle.2019.104530](https://doi.org/10.1016/j.sysconle.2019.104530). The paper formulates a discrete port-Hamiltonian structure using collocation and symplectic integration, with an explicit discrete port energy balance and energy approximation error tied to integration order. Relevance: a candidate synchronized reference should expose the work exchanged through the interface as a discrete port quantity, not rely on a continuous-time F·v approximation sampled after the fact.
3. Cherifi, Gernandt, Hinsen and Mehrmann, “A geometric framework for discrete time port-Hamiltonian systems,” *Proceedings in Applied Mathematics and Mechanics* 23 (2023), e202300149, DOI: [10.1002/pamm.202300149](https://doi.org/10.1002/pamm.202300149). This work studies scattering-passive discrete-time port-Hamiltonian systems and their interconnection under causality conditions. Relevance: it reinforces that passivity of the connected discrete system depends on the discrete-time port formulation and causality, not merely on continuous-time equal-and-opposite signs.

### Design consequences

- Keep the current opt-in recurrence ledger as an isolated subsystem regression; it does not certify the course-board interface.
- Build a small, deterministic one-course/one-board reference with a common substep and a single discrete port impulse/work pair. The reference should use a power-consistent average port velocity and force impulse, and solve any algebraic port relation consistently.
- Compare an implicit midpoint/discrete-gradient or other structure-preserving reference against the present sample-held production scheme. Do not label midpoint automatically energy-exact for the nonlinear felt/contact terms; derive the discrete energy identity for the actual chosen state and Hamiltonian.
- For any explicit/partitioned candidate, measure interface residual at every communication interval. Do not hide the residual by adding uncalibrated virtual damping or by changing physical loss parameters.
- Keep the synchronized reference as a correctness oracle even if a later optimized production method uses a passive discrete-time scattering/interconnection representation.

These sources motivate the numerical design, but do not validate Gameand's physical parameters or acoustic output.


## 2026-12-19 correction — current production coupling and Stage 22 course loss ledger

The original execution-order description in Sections 1–2 is a source-baseline record for the stated 2026-12-17 commit, not a description of the current branch head. Later production changes introduced a sample-level, eight-zone force fixed-point solve using the shared soundboard's next-sample midpoint-displacement and force-conjugate discrete-velocity affine maps. Each course is trial-replayed from the same pre-sample dynamic state; only the converged course states and shared force vector are committed, after which the soundboard advances once for the output sample. This still is not a common internal-substep-grid monolithic course/board solve and must not be described as proof of global energy closure.

Stage 22 adds an opt-in per-output-sample course dissipation breakdown, trapezoidally integrating existing endpoint powers over the unchanged velocity-Verlet substeps. Its channels are string modal/damper viscous loss, bridge viscous loss, optional private board modal viscous loss, bridge-contact dashpot loss, and hereditary felt-memory relaxation loss. The felt term is derived from the existing stored felt-energy function and its current relaxation law. The board's exact recurrence ledger remains separate.

This Stage 22 course snapshot is a diagnostic quadrature, not an exact discrete-time energy residual and not yet a combined course/board ledger. Windows validation is pending; no global conservation, calibration, acoustic realism or listening approval is claimed.

## Stage 23 diagnostic split — impact versus free decay

The Stage 22 course loss snapshot passed the positivity/finiteness checks, but the test's total balance residual remained around `1.83e-4 J` and did not decrease under 1x/2x/4x refinement. Before modifying the mechanics, the regression now partitions the same damped trajectory at the first no-force hammer separation sample. It measures impact/contact energy change plus dissipated work separately from subsequent free-flight energy change plus dissipated work, and records the residual geometric half-width at separation.

If the impact residual dominates, inspect the consistency between the centre-point compression used by the stored felt potential and the finite contact-patch averaged modal force applied to the string, as well as any energy discarded when `hammerActive` is cleared. If the free-flight residual dominates, derive the exact discrete damping work for the velocity-Verlet kick sequence rather than using a continuous trapezoidal power approximation. These are hypotheses to distinguish with the split measurement, not findings yet. No production equation is changed by this diagnostic.
## Stage 23 result and Stage 24 contact-energy terms

Windows Push #978 / run `50347535731` and PR #979 / run `50347547473` passed Standalone/VST3 and CTest 19/19. Both produced the same split diagnostic:

- Impact/contact residual at 1x/2x/4x: `1.83372346e-4`, `1.83365278e-4`, `1.83356135e-4 J`.
- Free-flight residual: `-2.42715051e-7`, `-8.51713003e-8`, `-3.35389991e-8 J`.
- Contact ended after 172 output samples at each refinement; geometric half-width reported at the first no-force sample was about `2.4448 mm`.

The residual is therefore concentrated in the impact/contact interval. Free-flight energy balance improves substantially with refinement, so Stage 24 instruments the impact Hamiltonian mismatch before changing the physical model.

For each string, define `F_raw = F0 (u^p - epsilon*z)` and `F_applied = clamp(F_raw, 0, 5000)`. The centre-point potential uses the centre shape `phi_n`; the modal equations apply finite-patch shape `phi_bar_n = phi_n*sinc(k_n*a)`. The signed endpoint power mismatch due to finite-patch projection is `F_applied * (phi_bar_n - phi_n) * qdot_n`. The signed mismatch due to unilateral/upper-force clamping is `(F_raw - F_applied) * (hammervelocity - strikePosition*bridgevelocity - sum(phi_n*qdot_n))`. Both are integrated trapezoidally as diagnostic work terms. At the first no-force transition, the existing stored-energy branch removes the active compression term; Stage 24 records `U_before - U_after` separately.

Under this bookkeeping, the impact residual is expected to be explained by `W_patch + W_clamp - U_removed`, subject to the remaining numerical integration residual. These signed terms are never added to the dissipated-work total and must not be described as physical damping. Stage 24 imposes no conservation threshold; Windows validation is pending.
## Stage 24 Windows compile findings

Initial Stage 24 Windows Push #980 / run `50350760600` and PR #981 / run `50350771327` both failed in the Standalone/VST3 compilation step. MSVC reported C2365 because the diagnostic getter `lastSampleHammerContactEnergyAudit()` shared its identifier with the private snapshot field, and C3493/C2065 because the new audit's trapezoidal lambda accessed member `stepSeconds` without explicitly capturing `this`. CTest and artifact collection were skipped. The backing field has been renamed `lastSampleHammerContactEnergyAuditSnapshot`, and the lambda capture is corrected to `[this]`. No diagnostic equation or production physics equation changed; corrected Windows validation is pending.
## Stage 24 test correction — preserve the sign of the potential jump

Push #982 / run `50351649522` and PR #983 / run `50351663500` both compiled Standalone/VST3 but each CTest run passed 18/19. The only failing case was the Stage 24 course energy audit validity check. The test required the signed branch-change `U_before - U_after` to be strictly positive. That was an unjustified assumption: the value is an algebraic state-energy jump, not a dissipative work term, and its sign must remain unconstrained. The test now requires it to be finite and preserves its sign in the residual decomposition; detailed signed values are emitted when the audit validity check fails. No production source or physical model equation changed.
## Stage 24 Windows measurements — signed hammer-contact audit

Push #984 / run `50353305936` and PR #985 / run `50353314985` both passed Windows x64/MSVC Standalone/VST3 and CTest **19/19**, reproducing identical 1x/2x/4x values:

- Impact residual: `1.83372346e-4 / 1.83365278e-4 / 1.83356135e-4 J`.
- Finite-patch modal mismatch work: `9.96082741e-7 / 9.96195422e-7 / 9.96223630e-7 J`.
- Unilateral/clamped-force mismatch work: `3.63927055e-8 / 1.80177297e-8 / 8.98518482e-9 J`.
- Felt potential `U_before - U_after` removed at separation: `-1.82376233e-4 / -1.82355605e-4 / -1.82349787e-4 J`.
- Explained impact residual `W_patch + W_clamp - U_removed`: `1.83408709e-4 / 1.83369818e-4 / 1.83354996e-4 J`.
- Unexplained impact residual: `-3.63630553e-8 / -4.54023073e-9 / 1.13884658e-9 J`.
- Free-flight residual: `-2.42715051e-7 / -8.51713003e-8 / -3.35389991e-8 J`.

The signed potential term is negative in this fixture, meaning clearing the active compression branch increases the stored-energy expression. This sign is preserved and must not be relabelled as non-negative dissipation. The three audit terms account for almost all of the impact residual, with the unexplained impact remainder falling toward zero under refinement. This remains a local course-contact fixture; it is not a proof of global shared-board conservation or measured piano calibration.