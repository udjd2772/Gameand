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


## Active MIDI processor architecture update — 2026-12-16

The production MIDI path has now moved from the independent fixed-fixed FDTD strings and per-string bridge oscillators to `CoupledPianoCourse`:
- one nonlinear hammer state is shared by the note's one, two, or three strings;
- each course has a single moving bridge coordinate coupled to all its string modes;
- the course exports a substep-averaged generalized bridge drive force;
- that force drives the shared reduced-order soundboard once per audio sample;
- key release engages a point-velocity damper, and MIDI CC64 defers the release until pedal-up;
- the top register above MIDI 92 is provisionally treated as undamped;
- a per-note modal budget targets approximately 8 kHz, with up to 64 modes per string and a 0.30-sample-rate solver cutoff.

The active course model uses a nonlinear power-law contact potential, not the previous Stulov hereditary felt approximation. It is a simpler provisional hammer model; measured force/compression and contact-time calibration remain outstanding.

The soundboard interface is still **one-way**: course bridge force is applied to the board, but board mobility does not yet feed back into the bridge coordinate. The bridge spring/mass and soundboard parameters are provisional. The active processor is therefore a test architecture, not a validated coupled piano.

The current Windows gates now include:
- all-88-note pitch-constrained tension reconstruction;
- A4 periodicity in the active course-to-board integration test;
- A4 periodicity measured from actual JUCE `processBlock()` output;
- note-release energy reduction and bridge-drive-force regressions;
- soundboard mode boundary, slope, mobility and adaptive-radiation checks.

Passing these tests is necessary but not sufficient for listening approval. Maximum-polyphony CPU, decay/timbre comparison, measured board mobility, and soundboard-to-bridge feedback remain acceptance gates.
