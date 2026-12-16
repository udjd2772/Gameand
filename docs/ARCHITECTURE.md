# Architecture — physical piano engine rebuild

## Product targets
- Windows x64 standalone application and VST3 instrument.
- JUCE 8.0.10, C++20, MIDI 1.0, 88-key range.
- All build, test, and packaging work runs on GitHub-hosted Windows Actions. Local builds are not acceptance evidence.

## Rebuild principle

Model the causal acoustic chain. Do not assemble unrelated oscillators or arbitrary resonators and rely on gain/EQ to create a piano-like impression. Each subsystem must exchange physically meaningful forces and velocities with adjacent subsystems.

## Target signal and coupling graph

MIDI/key velocity
-> action and hammer kinematics
-> nonlinear viscoelastic felt contact
<-> transverse stiff-string motion
<-> dynamic bridge mobility
<-> spatial orthotropic soundboard
<-> acoustic radiation field
-> microphone-position pressure / stereo output

The double arrows are essential: energy must flow in both directions across the string/bridge/soundboard interfaces. A one-way bridge-force feed is not the target architecture.

## Subsystem requirements

### 1. String
- Governing model: damped stiff-string transverse equation with tension, bending stiffness, and frequency-dependent losses.
- Derive modal frequencies from physical parameters; do not set a MIDI-frequency oscillator and call it a physical string.
- Check dispersion/inharmonicity, decay envelope, boundary conditions, spatial pickup, and numerical energy.
- Begin with one speaking string before adding unison courses.

### 2. Hammer and felt
- Hammer mass and velocity are dynamic states.
- Contact is unilateral; separation must be handled without negative contact force.
- Felt is nonlinear and history-dependent. Use a literature-grounded hysteretic/viscoelastic model or clearly identify a simpler model as a temporary approximation.
- Check momentum transfer and energy dissipation across contact. Calibrate force/compression and contact-time behavior against measured or published data.

### 3. Bridge
- Represent the bridge through frequency-dependent mechanical mobility/impedance or a reduced dynamic state model.
- Couple bridge velocity back to string boundary conditions while transferring force to the soundboard.
- Test coupled decay and energy flow. A static endpoint force pickup is not sufficient.

### 4. Soundboard
- Piano soundboards are orthotropic, ribbed, curved, heterogeneous structures; a uniform isotropic simply-supported rectangle is only a toy benchmark.
- Use a spatial finite-element/modal reduction derived from credible geometry/material data, or a reduced mobility model validated against measurements.
- Include bridge location and mode-shape coupling. Do not invent modal constants and present them as measured piano properties.

### 5. Acoustic radiation
- Generate radiated pressure from soundboard surface velocity and radiation behavior, not from an arbitrary gain-weighted sum of low-order resonators.
- Include frequency-dependent radiation and spatial/directivity effects as the model permits.
- Keep room effects separate; they must not hide source-model defects.

### 6. Full piano
- Add register-dependent 1/2/3-string courses, slight unison detuning, longitudinal effects, duplex segments, dampers, sustain and una-corda pedals only after the single-string/bridge path is validated.
- Support polyphony and real-time constraints after correctness gates are met.

## Verification gates

1. Single-string analytic frequency and inharmonicity agree with the governing equation.
2. Measured numerical spectrum shows a stable fundamental and physically plausible partial envelope, without broadband bursts or unexplained inharmonic peaks.
3. Decay rates are finite, monotonic where expected, and consistent with configured losses.
4. Energy accounting shows no unexplained energy growth; hammer contact dissipates only the modeled amount.
5. Coupled string/bridge response changes string decay and bridge motion in physically consistent ways.
6. Soundboard response and radiated pressure are checked against reference modal/radiation data.
7. Per-register offline renders and listening review confirm a recognizable piano tone before a test artifact is advertised as listenable.

## Current repository state

The previous 48-mode analytic string plus 12-mode provisional plate prototype is rejected for listening use. It remains in repository history for diagnosis only. Do not extend that prototype with arbitrary EQ, gain, or extra resonators. The rebuild starts with a separately validated single-string model and proceeds through the gates above.


## Active coupling implementation — diagnostic status (2026-12-16)

The active processor now has an overload that advances the bridge state at every internal string substep using the same substep duration. The force transferred to the soundboard is the average bridge load across those substeps. This replaces the former one-bridge-update-per-audio-sample / multiple-string-updates-per-sample mismatch.

This is only an intermediate coupling attempt. It remains an explicit staggered update and has not passed a coupled energy-balance or convergence study. More importantly, the string still has fixed displacement at both ends and applies bridge coupling as a distributed force near 0.92 of the speaking length. It does not yet implement a moving bridge termination or a measured bridge-admittance boundary. The current geometry is therefore not a final physical piano boundary model.


## Runtime grid and boundary audit — 2026-12-16

`StiffString::prepare()` chooses both spatial node count and temporal substeps dynamically by searching for the finest grid satisfying `lambdaSquared + 4*muSquared < 0.90`. The 129-node capacity is not necessarily the active runtime grid. The A4 integration diagnostic now prints `activeSpatialNodes()` alongside `internalSubsteps()`; this is observability only.

The active bridge coupling is still not an endpoint boundary:
- `next[0]` and `next[activeNodeCount - 1]` are fixed to zero;
- a normalized Gaussian force footprint is centered at 0.92L;
- a provisional bridge oscillator is advanced explicitly from interpolated string displacement/velocity;
- no energy-conserving discrete boundary update has been derived or verified.

The target design is a moving bridge-side boundary coupled to a passive measured/derived input admittance, with string-end velocity and bridge reaction force sharing a discrete work balance. Ege & Chaigne (2012), Chabassier et al. (2014), and Chabassier, Duruflé & Joly (2016) provide the research basis. The current interior-force implementation remains a failed baseline, not a physically correct piano termination.


## Replacement engine prototype — moving-endpoint modal string — 2026-12-16

A new isolated mechanics core has been added in:
- `source/physics/MovingBridgeString.h`
- `source/physics/MovingBridgeString.cpp`
- `tests/physics/MovingBridgeStringTests.cpp`

It is intentionally not wired into the production MIDI processor yet. The class represents string displacement as

`y(x,t) = Σ q_n(t) sin(nπx/L) + b(t)x/L`

where the fixed agraffe endpoint is at zero and the bridge endpoint displacement is the dynamic generalized coordinate `b(t)`. This is fundamentally different from the withdrawn fixed-fixed FDTD string with a force spring near 0.92L.

The reduced Lagrangian produces:
- Modal string masses `m_n = μL/2`.
- Modal stiffnesses `k_n = (T k_n² + EI k_n⁴)L/2`.
- Inertial string/bridge cross terms `c_n = μL(-1)^(n+1)/(nπ)`.
- Endpoint string mass contribution `μL/3`.
- A positive Schur complement for the coupled bridge coordinate, allowing the mass solve to be performed in O(number of modes) rather than a dense matrix solve.
- One hammer coordinate and a unilateral power-law contact potential, with equal-and-opposite contact force projected into the string modes and moving endpoint.
- Velocity-Verlet substepping, with an explicit modal bandwidth limit.

This prototype deliberately uses conservative hammer contact in the lossless test, then adds positive string/bridge losses for a dissipation test. The contact stiffness and one-mode bridge impedance are provisional test values, not measured piano parameters. The current class is a transverse linear reduced string plus one moving bridge coordinate; it does not yet include longitudinal/geometric nonlinearity, shared hammer state across multiple strings, a measured multi-mode bridge admittance, a calibrated soundboard, or acoustic radiation.

The prototype must pass its energy regression and Windows Actions build before any decision to connect it to the MIDI path. It is a failed intermediate engineering attempt until those tests and later physical validation are complete. The prior StiffString/PassiveStringBridge/Soundboard path remains the active but rejected baseline during this isolated validation; no listening binary is approved.


## Course-first replacement architecture (2026-12-15)

The old active processor path is retired as an instrument implementation. The isolated MovingBridgeString test is not the replacement engine: it duplicates a hammer per string and has no course-level shared hammer, soundboard mobility, or acoustic radiation.

The new implementation foundation is `CoupledPianoCourse`. It represents a played key as a single hammer interacting with a one-, two-, or three-string unison course. The string modal coordinates have physical masses and stiff-string frequencies, the moving bridge coordinate is shared, and the mass matrix includes each string's modal/endpoint inertial coupling. The course is advanced with fixed-size state and a substepped velocity-Verlet scheme. This is a reduced mechanics prototype, not a completed piano.

Critical acceptance gates before it may replace the processor:
1. Demonstrate energy convergence at successively halved time steps, including a lossless case and positive damping work.
2. Validate modal frequencies and inharmonicity against each string's physical parameters independently of MIDI pitch.
3. Validate the shared-hammer force/compression and rebound envelope against published/measured hammer-string data; replace the conservative provisional felt law with a fitted hysteretic state model.
4. Replace the single provisional bridge coordinate with a passive multi-mode admittance fitted from measured impulse-response data. The 2026 Girard & Chatziioannou method uses filter diagonalization to extract modal parameters and energy-balance checks to keep the moving boundary stable.
5. Couple that admittance to a spatially valid orthotropic/ribbed soundboard basis and a separate radiation transfer; do not call bridge velocity or an arbitrary waveshaper acoustic pressure.
6. Only then connect the new engine to PluginProcessor and make processor-level MIDI renders exercise it. Legacy engine paths remain excluded from the active processor.

The 2024 Miranda Valiente, Squicciarini & Thompson comparison is important: a reduced five-mode soundboard can reproduce useful bridge mobility behavior when its modes are fitted to a finite-element model, but soundboard dynamics still alter string decay, bridge force and radiating-surface motion. Mode count alone does not validate a model.


## Audio-thread modal-drive optimization gate — 2026-12-16

The 1083-mode board has eight precomputed bridge drive zones. The processor usually excites only a small subset per sample, but the previous renderer still evaluated all eight zone products for every mode. The active-zone bitmask optimization now evaluates only zones that received force in the current sample, preserving the same mathematical sum and avoiding allocations or locks in the audio callback. It must be verified against the unoptimized output within floating-point tolerance and rebenchmarked on Windows; it does not improve physical fidelity or address the missing two-way board/bridge coupling.


## Reciprocal bridge–soundboard modal port prototype — 2026-12-16

The published time-domain formulation uses F_b = k_c(y_string - y_board) and applies equal-and-opposite forces to string and board modal coordinates. The optional CoupledPianoCourse modal-port path now models this exchange: contact displacement is bridge generalized coordinate minus board modal displacement at the bridge point; contact force includes a dashpot term from relative velocity; the bridge receives -F_b and each board mode receives its point-shape-weighted +F_b; contact spring potential is included in stored energy; and board states advance on the same internal substeps as the course.

This prototype remains isolated. Its six test resonance frequencies/damping ratios are literature-informed from Miranda Valiente et al. (2024), but its modal masses and point-shape residues are synthetic test values. It does not yet use a measured modal fit, a shared board across simultaneous notes, spatial radiation transfer, or production MIDI routing. It passed the physics unit-test suite in #233 and #234, but this is not evidence of calibrated piano tone.

## Modal renderer hot-path optimization — 2026-12-16

The soundboard renderer decodes the active bridge-zone mask once per sample and reuses the resulting zone list for every mode. It also precomputes each mode's force-to-displacement coefficient (dt squared divided by modal mass) during preparation, replacing a per-mode division in the audio callback with a multiplication. These are performance-only changes; Windows render benchmarks are required and neither change resolves missing two-way coupling in the production processor.


## Real-time string solver optimization and soundboard-coupling decision — 2026-12-16

Bank, Zambon & Fontana (IEEE TASLP 2010) justify a simplified one-way string-to-radiator runtime path because the soundboard impedance is roughly three orders of magnitude greater than the string impedance; its effect on string modal frequencies and decay times is incorporated into string parameters. This means reciprocal board feedback is not a mandatory production feature if the string modal parameters are calibrated against measured bridge loading. The current one-way implementation is not yet calibrated, so it cannot claim equivalence to that literature model.

The production StiffString implicit sigma1 scheme has a constant tridiagonal matrix for each of two damping states (sustain and release). Precompute both Thomas factorizations, inverse nodal mass and dt squared in prepare(); use multiplications in the audio callback. Replace element-wise std::array swaps with three fixed buffers rotated by pointer, and precompute pickup/hammer interpolation indices. These are algebraically equivalent numerical optimizations; the next Windows build must pass string pitch, decay, stability and full processBlock polyphony tests before the optimization is retained.


## StiffString boundary-stencil and Thomas-pass optimization — 2026-12-16

The implicit solver now precomputes both sustain and release tridiagonal factorizations, reciprocal nodal mass, dt squared, and hammer/pickup interpolation taps. The three state arrays are rotated by pointer instead of element-wise std::array swaps. The next pass specializes the first/last interior-node ghost-point formulas and computes each RHS entry directly into its forward-substituted value, eliminating the per-node sample lambda and a second traversal. Boundary equations remain the same; a dedicated three-node branch handles the minimum grid.


## Candidate #241 performance status and polyphony target — 2026-12-16

The production finite-difference string solver now precomputes its sustain/release Thomas factors, rotates fixed state buffers by pointer, precomputes interpolation taps, specializes clamped-boundary stencils, and fuses RHS formation with forward substitution. Candidate #241 passed all Windows tests and rendered the six-note chord in 675.443 ms per nominal second on the recorded runner. A 12-note low-to-high register chord is now added as the next hard real-time gate. No acoustic calibration or listening approval is implied by the timing result.


## Soundboard damping and high-frequency regime research — 2026-12-16

The active Soundboard still uses a global clamped Ritz plate basis and a provisional baffled-front-face radiation transfer. Its modal damping now uses Suzuki's measured first-mode loss factor (0.064) and a 0.025 higher-mode prior. The API exposes the loss factor and derived T60 for tests.

Boutillon & Ege (2013) identify a high-frequency inter-rib waveguide regime above approximately 1.1 kHz, with localization across a central guide and two adjacent guides. The current production model does not implement this regime, the 1.0–1.5 kHz transition, measured bridge residues, or calibrated radiation. The global plate basis remains an acknowledged approximation.


## Production MIDI route changed to coupled string courses — source only, not yet built — 2026-12-16

The active processor no longer creates a separate finite-difference string and passive bridge oscillator for each string. Each MIDI voice now owns one `CoupledPianoCourse`: one nonlinear hammer coordinate contacts the key's one, two, or three modal strings, and those strings interact through one course-level bridge coordinate. The bridge-drive force from the course is passed to the shared spatial soundboard modal bank. The production voice pool has been raised from six to twelve.

The hammer/felt contact includes a rate-dependent term with a provisional 0.25 ms relaxation time. This is not a complete hereditary felt model. MIDI note-off applies an 18/s modal damping proxy and retires the voice after five seconds; it is not a physical damper model. Per-string detuning remains 1.0 because no measured per-string tuning offsets are available.

This is an intermediate production integration, not a completed piano model. Each note still owns a reduced bridge coordinate rather than a global continuous bridge; the soundboard receives force one-way and does not feed mobility back into the course. Bridge parameters and board modal residues remain provisional. The full commit trail, test definitions, equations, and uncalibrated assumptions are recorded in [PRODUCTION_COURSE_INTEGRATION_AUDIT.md](PRODUCTION_COURSE_INTEGRATION_AUDIT.md).

**Build status:** source SHA `9472d9dc0233f07b8715110e5e199fc4bc26ece5` has no associated Windows Actions run. The new production path is not compiled or tested yet. It has no candidate build number and must not be presented as a successful build.


## Current production source snapshot — 2026-12-16

The current source differs materially from the older six-voice / 12-mode descriptions above. The active processor now allocates 12 voices, each holding one shared-hammer `CoupledPianoCourse` with 1/2/3 stiff-string modal banks and a course-level bridge coordinate. The course bridge load is sent to a shared 1,083-mode orthotropic clamped-Ritz soundboard model using eight spatial drive zones. The board uses complex baffled-front-face Rayleigh radiation weights to a reference receiver.

The production bridge-to-board path remains one-way; the board's measured mobility is not fed back into the course bridge. The bridge parameters, felt relaxation, board material/geometry priors and radiation calibration remain provisional. The modal basis is not a fitted named-piano board and does not yet include explicit rib-waveguide transition, full rim/case/lid, rear radiation or room. The 12-voice short-run Windows real-time gate passed in run #271, but sustained worst-case performance and audio-thread safety are still open.

Exact source/run provenance and the implementation chronology are in [ENGINEERING_REPORT_2026-12-16.md](ENGINEERING_REPORT_2026-12-16.md) and [PRODUCTION_COURSE_INTEGRATION_AUDIT.md](PRODUCTION_COURSE_INTEGRATION_AUDIT.md). This source state remains NOT ACCEPTED FOR LISTENING.
