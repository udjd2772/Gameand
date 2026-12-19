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
- Full governing equations, exact pinned-string spectrum, endpoint conditions and source-to-code mapping: [STRING_PDE_AND_INHARMONIC_EIGENFREQUENCIES.md](STRING_PDE_AND_INHARMONIC_EIGENFREQUENCIES.md).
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


---

# Active engine architecture — detailed source-level design

**Snapshot:** 2026-12-16  
**Source baseline:** `bc66ed6e6726455dc8a7abf625a68c169c6cdd3e`  
**Current diagnostic build:** Windows Actions [#271](https://github.com/udjd2772/Gameand/actions/runs/49701838913)  
**Acceptance:** CI pass; acoustically NOT ACCEPTED.

This document describes the implementation that exists in the source snapshot, not the intended final piano. The implementation is a reduced real-time physical model. All parameter classes called *provisional* must be calibrated before claiming a named-instrument reproduction.

## 1. Signal and mechanics overview

```text
MIDI events
   |
   v
PluginProcessor::processBlock
   |
   +--> noteOn: select voice, derive key/scale parameters, prepare course, strike hammer
   |       |
   |       v
   |   CoupledPianoCourse (one per active note / voice)
   |       |
   |       +-- hammer point-mass / unilateral nonlinear felt contact
   |       |
   |       +-- 1, 2 or 3 stiff-string modal subsystems
   |       |       |
   |       |       +-- transverse modal coordinates / damping / stiffness
   |       |
   |       +-- one course-level moving bridge coordinate
   |               |
   |               +-- net bridge reaction / bridge-drive force
   |
   +--> renderVoiceMix: sum each active course's bridge drive into spatial zones
           |
           v
      Soundboard (one shared object)
           |
           +-- orthotropic clamped-Ritz modal bank (up to 1,083 modes)
           +-- eight spatial bridge-drive zones
           +-- modal recurrence and damping
           +-- complex baffled-front Rayleigh radiation transfer
           |
           v
      reference-microphone pressure estimate
           |
           v
      JUCE output buffer (scaled pressure -> floating point audio)
```

The course-to-board transfer is currently **one-way** in the production render route: course bridge forces excite the board, but board mobility is not fed back into the course bridge equation. The per-note course bridge coordinate is not one globally continuous bridge shared by every key. These are fundamental architecture limits, not documentation omissions.

## 2. Plugin host and real-time boundary

### Files and responsibilities

| File | Responsibility |
|---|---|
| `source/PluginProcessor.h` | Processor declaration, voice storage, shared soundboard and host-facing state |
| `source/PluginProcessor.cpp` | MIDI event handling, note allocation, course preparation/strike, sample rendering, output conversion |
| `source/PluginEditor.h/.cpp` | JUCE editor/UI; not part of the physical sound-generation equations |
| `source/physics/PianoScale.h/.cpp` | Key-specific scale/material/geometric parameter data and lookup |
| `source/physics/CoupledPianoCourse.h/.cpp` | Production per-note coupled hammer/string/course-bridge model |
| `source/physics/StiffString.h/.cpp` | Stiff-string modal mechanics and frequency/damping parameterization |
| `source/physics/ModalPiano.h/.cpp` | Shared modal soundboard, spatial drive and acoustic radiation |
| `source/physics/MovingBridgeString.h/.cpp` | Moving bridge/string mechanics prototype and regression surface |
| `source/physics/PassiveStringBridge.h/.cpp` | Passive bridge/string coupling prototype and energy/passivity tests |

The audio callback is responsible for rendering. Expensive model construction should be moved to preparation time wherever possible. The current `noteOn()` path still computes key-dependent physical parameters and calls course preparation when a MIDI event arrives. This is a real-time risk under dense simultaneous note-on events and remains a profiling/refactoring target. No heap allocation, lock, file I/O, or unbounded solver should be introduced into the callback.

## 3. Voice and note lifecycle

- The processor owns 12 voice slots.
- A note-on selects an available/reusable voice, maps MIDI note to a scale row, derives course parameters and initializes the physical course.
- The course is struck with velocity-dependent hammer initial conditions/contact.
- The active course advances for each output sample; its bridge-drive force is accumulated into the appropriate soundboard zone(s).
- Note-off currently uses a simplified damping/release proxy and a retirement countdown. It is **not** a physical damper contacting all strings.
- Voice stealing/retirement is a bounded voice-management policy, not a full piano action model.
- The processor's test harness exercises the actual JUCE `processBlock()` MIDI route. This is materially stronger than testing a detached oscillator, but does not prove perceptual quality.

## 4. CoupledPianoCourse: per-note mechanics

### State topology

A `CoupledPianoCourse` represents one played key/course. It contains:
1. A shared hammer point-mass/contact state.
2. A scale-dependent group of one, two or three strings.
3. A modal representation for each string, with up to 32 modes per string in the current reduced implementation.
4. One course-level bridge displacement/velocity coordinate.
5. Reduced bridge coupling and force accumulation state.

The shared hammer is intentional: a piano action hammer strikes a unison course, not three unrelated independent instruments. The model tracks the course as a mechanical system. The three strings' detailed interaction, tuning offsets and bridge connection are still reduced.

### Time stepping

The course uses a kick-drift-kick style integration loop with internal substeps. Its evaluation computes:
- hammer/string contact kinematics and unilateral contact force while contact remains active;
- modal string displacement/velocity and restoring/damping forces;
- net course bridge load;
- bridge acceleration and its coupling back to the course strings/hammer within the course subsystem.

The internal cycle ceiling was changed from 0.08 to 0.10 in commit `36ffa02` to reduce substep count. This change was retained only with temporal-convergence and energy regressions; it is not permission to further reduce integration quality without evidence. The course's internal energy checks do not validate the provisional bridge parameters against a real piano.

### Hammer and felt

The current contact is a reduced nonlinear compression-only felt approximation with a rate/history-sensitive relaxation state. Contact force is unilateral (no tensile hammer-string force). The current exponent/relaxation constants are provisional. This is not a full measured hysteretic felt kernel, flexible hammer shank, or action geometry model.

### Bridge interface

The course exports a net bridge-drive force. Production integration maps that force into one or more of eight spatial board drive zones. The board's velocity/mobility is not currently returned as a reciprocal force/velocity boundary condition to the course. Bridge mass, resonance and loss values are not a measured bridge-admittance fit.

## 5. StiffString subsystem

The string core uses a stiff-string representation rather than a pure harmonic oscillator. Modal frequencies account for bending stiffness/inharmonicity; modal damping/loss is represented in reduced form. The course selects key-specific scale parameters such as speaking length, string count, linear density/tension priors and core/bending assumptions.

The reduced modal bank is efficient and testable, but it is not a full finite-difference PDE or a complete digital-waveguide implementation. Wound-string composite stiffness, longitudinal vibration, geometric nonlinearity, measured frequency-dependent losses, and fitted per-string partial decay remain incomplete.

## 6. PianoScale subsystem

The scale table provides per-key physical priors used to construct string/course parameters. The project recorded a consistency comparison with a published frequency column: 0.554% RMS relative frequency error and 1.318% worst error for the stated analytic comparison. This validates arithmetic consistency of that table under its assumptions, not the complete string construction or a real piano's inharmonicity/decay. The scale must not be described as a fully measured factory scale.

## 7. ModalPiano / soundboard subsystem

### Modal structural model

The active soundboard approximation is a clamped orthotropic Ritz plate:
- orthotropic bending stiffness and areal mass priors;
- clamped basis functions with zero displacement and slope at the idealized edges;
- modal frequency, shape and normalization;
- up to 1,083 modes, subject to sample-rate/Nyquist activation;
- eight spatial bridge-drive zones;
- modal damping and a shared recurrence state.

This is an idealized plate representation. It does not explicitly solve a heterogeneous ribbed Reissner–Mindlin board, bridge/rim attachments, crown and residual stress, or a complete case/lid structure. The material and geometric parameters are generic starting values, not a fit to a named instrument.

### Radiation model

The output uses a complex baffled-front-face Rayleigh transfer from modal velocity/displacement to a declared reference receiver. Complex real and imaginary contributions are retained; the model is not reduced to arbitrary gain or a single resonator.

The latest performance commits `c2eaee8` and `bc66ed6` precompute the radiation velocity/displacement scales during board preparation. This folds sample-rate and angular-frequency constants into mode coefficients and removes repeated per-sample multiplications while preserving the same complex transfer algebra. It is an optimization, not a new acoustic calibration.

### Important missing physics

- reciprocal bridge/soundboard feedback in the production path;
- measured modal shapes, residues and damping for a named piano;
- explicit ribs and high-frequency waveguide/transition behavior;
- spatially varying bridge and boundary conditions;
- rim, case, lid and sound-hole/cavity diffraction;
- rear radiation and room response;
- calibrated microphone response and absolute SPL verification.

## 8. Legacy / research subsystems

`MovingBridgeString` and `PassiveStringBridge` are retained as research/prototype components with dedicated tests. They are useful for exploring passivity and coupling and must not be mistaken for proof that their full reciprocal formulation is the one currently used by the production MIDI path. The active production route is described in sections 3–7.

## 9. Test architecture and what each layer proves

| Test file | Main subject | Evidence provided | Does not prove |
|---|---|---|---|
| `StiffStringTests.cpp` | stiff-string modal behavior | frequency/stability regression | measured timbre |
| `PianoScaleTests.cpp` | scale lookup and key parameters | table consistency and bounds | named-piano calibration |
| `CoupledPianoCourseTests.cpp` | hammer/course/bridge mechanics | contact, force, energy and convergence checks | real hammer/bridge fit |
| `MovingBridgeStringTests.cpp` | moving bridge prototype | mechanical integration properties | production path equivalence |
| `PassiveStringBridgeTests.cpp` | passive bridge prototype | passivity/energy properties | measured bridge impedance |
| `ModalPianoTests.cpp` | modal board | boundary, modes, radiation/math checks | fitted ribbed board or calibrated SPL |
| `MidiSoundboardIntegrationTests.cpp` | course-to-board integration | bridge force reaches board and pressure is finite | acoustic acceptability |
| `ProcessorRenderTests.cpp` | actual JUCE processor MIDI rendering | MIDI event path produces measurable output and timing | recognizable acoustic piano |

A passing CTest suite means its assertions passed for the tested model and fixtures. It does not mean the equations are complete, parameters measured, or timbre accepted.

## 10. Current measured CI snapshot

Run [#271](https://github.com/udjd2772/Gameand/actions/runs/49701838913), source `bc66ed6e6726455dc8a7abf625a68c169c6cdd3e`:
- Windows 2022 / MSVC configure and Standalone/VST3 build passed.
- CTest 8/8 passed.
- Actual processor MIDI render: estimated A4 440.311 Hz; periodicity 0.998856; peak 0.204131; RMS 0.0481633.
- Timing factor: one note 0.224798, six notes 0.612159, twelve notes 0.876374. This passes the short-run test threshold on this runner, not a sustained worst-case guarantee.
- Integration diagnostic pressure at 1.5 m: peak 0.0322735 Pa, RMS 0.0025969 Pa. This is uncalibrated model pressure, not a calibrated SPL result.
- Artifact: [Gameand-Windows-x64, ID 16955173724](https://github.com/udjd2772/Gameand/actions/runs/49701838913/artifacts/16955173724).

## 11. Architecture decisions and change rationale

| Previous approach / problem | Change | Reason | Current outcome |
|---|---|---|---|
| Isolated oscillators / weak non-physical output | Stiff-string and course mechanics | Need physically interpretable excitation and bridge load | More explicit mechanics; not yet acoustically accepted |
| Independent per-string strike states | One shared hammer per course | Piano hammer strikes a unison course | Course-level model implemented |
| Detached string output | Course bridge-force interface | Acoustic body must be excited through bridge | One-way spatial drive implemented |
| 12-mode isotropic board | 1,083-mode orthotropic clamped-Ritz board | Better modal coverage and anisotropic plate behavior | Generic plate, still not a measured ribbed board |
| Arbitrary delayed negative rear source | Complex baffled-front Rayleigh transfer | Use a physically interpretable radiation integral | Front-face approximation only |
| Per-sample repeated radiation constants | Precomputed mode radiation scales | Reduce hot-loop arithmetic without changing transfer | #271 12-note short-run gate passes |
| Tests only on isolated components | Actual JUCE MIDI processBlock test | Verify production event/render route | Output and timing measured; listening remains rejected |

## 12. Immediate engineering priorities

1. Profile the entire 12-note and dense-chord callback over long durations, including allocation/lock checks and all keyboard registers.
2. Fit a passive bridge admittance to measured bridge mobility/impulse data; preserve phase and passivity.
3. Close reciprocal course/bridge/soundboard coupling with energy accounting and a stable port formulation.
4. Fit board frequencies, modal residues, damping and radiation to a named piano dataset with rib/case/lid boundary conditions.
5. Fit hammer/felt response, unison offsets, dampers and pedal behavior against measurements.
6. Compare bass/middle/treble attack, spectra, partial decay, dynamics and calibrated pressure against independent reference recordings.
7. Keep the status NOT ACCEPTED until the user explicitly approves a listening build.

## Related documents

- [Research source-to-code ledger](RESEARCH_TRACEABILITY.md)
- [Research bibliography](RESEARCH.md)
- [Soundboard measurement audit](SOUNDBOARD_MEASUREMENT_AUDIT.md)
- [Production course integration audit](PRODUCTION_COURSE_INTEGRATION_AUDIT.md)
- [Chronological engineering report](ENGINEERING_REPORT_2026-12-16.md)
- [Development log](DEVELOPMENT_LOG.md)


## Real-time MIDI preparation boundary (2026-12-16)

The processor now computes the 88 key-specific coupled-course string tensions in `prepareToPlay()` and stores them in `preparedKeyTensions`. The calculation is the existing Schur-complement eigenfrequency solve: a bounded 56-step bisection whose residual sums the retained string modal compliance. `noteOn()` indexes this cache by MIDI note (21–108), so it no longer performs that iterative solve while processing a MIDI event. The cache is sample-rate-specific and rebuilt on every host prepare call.

This is an execution-scheduling correction, not a new acoustic model. It reduces one known source of note-on deadline spikes but does not yet move `CoupledPianoCourse::prepare()` off the audio thread. Remaining real-time allocation/locking checks and measured worst-case event latency are still required; no performance or acoustic success is inferred from the code change alone.


## Per-key course prebuild and real-time event boundary

The processor's `prepareToPlay()` now precomputes the 88 key-specific coupled-course tension solutions and calls `CoupledPianoCourse::prepare()` for every valid key, storing complete prepared states in a heap-owned array. `noteOn()` validates the MIDI key/cache entry, copies the prepared state into the selected voice, and calls `strike()`; it no longer performs key mensura setup, modal-frequency generation, modal-mass/damping/coupling coefficient construction, substep selection, or the coupled tension bisection. The cache is rebuilt for each host sample-rate preparation. Heap ownership avoids adding roughly half a megabyte of cached course state to each processor object's stack footprint. The cache copy is a bounded fixed-size state copy, but its worst-case callback time still needs profiling. This source change is commit `6c82dce9967bf727f32e845d5e663589a0cecd8f`; build/test status pending.

**Most recent completed Windows candidate #273** compiled the prior tension-cache-only source commit `5f384dd6b3fbcd1e238ef76095c62bebf6caecde`; CTest passed 8/8. Actual processor render measured A4 440.311 Hz / periodicity 0.998856; six-note factor 0.611 and twelve-note factor 0.905. These are signal and timing diagnostics only, not acoustic quality evidence. The 12-note result is close to the real-time limit, and no speedup is claimed against #271 (0.876). The subsequent full-course prebuild change must be tested separately.


## Prepared course cache and high-register coverage

The production processor now stores 88 fully prepared `CoupledPianoCourse` states in heap-owned storage populated by `prepareToPlay()`. Each MIDI note-on copies the selected key's prepared state to the chosen voice and invokes the strike. This removes per-event modal setup and the key-specific bisection from the real-time path. It trades a bounded fixed-size course-state copy for the former coefficient construction and validation loops. The cache is sample-rate-specific and rebuilt on host prepare. Candidate #275 validates this refactor on Windows; twelve-note render factor measured 0.865826 in the explicit diagnostic, compared with 0.905382 in #273. Acoustic output is not thereby accepted.

A follow-up test commit adds production-processor non-silence/finite-output checks for MIDI notes 105–108. It is under Actions #276 validation; until that run completes, top-register coverage remains pending.

## Hammer velocity calibration and strike input

Production MIDI velocity is converted to a physical initial hammer speed by `physics::PianoDynamics::hammerVelocityFromMidiVelocity()`. The default calibration inverts the instrument-specific Disklavier fit reported by Goebl & Bresin (2001): `midi = 57.96 + 71.3 log10(v_h)`. The implementation bounds the input to 0.15–7.0 m/s; MIDI velocity zero is treated as no strike. This replaces the previous arbitrary linear rule and feeds the actual hammer mass/contact/felt equations. It does not add an audio gain curve. The profile remains provisional because MIDI-to-hammer mapping varies with piano action, key, hammer mass, and recording/reproduction system. The calibration anchors and monotonicity are covered by `PianoScaleTests.cpp`.

## Key-dependent measured string loss

The production course uses `PianoStringLoss::fromFundamentalHz(f0)` to obtain the two modal decay coefficients. The function implements the Bensa et al. (2003) empirical whole-keyboard fits `sigma0 = 4.4e-3*f0 - 4e-2` and `sigma1 = 1.0e-6*f0 + 1.0e-5`, with nonnegative sigma0. For each stiff-string partial, the existing modal law remains `sigma_n = sigma0 + sigma1*k_n^2` and the damping coefficient is `2*m_n*sigma_n`. C2, C4 and C7 anchors are checked against the paper's Table I. This is a measured-piano prior, not a universal parameterization; wrapped bass strings and local bridge impedance require further treatment.

## Hammer-felt hereditary memory (implemented; pending Windows validation)

Each physical string contact owns one scalar felt-memory state z_s. With compression u_s=max(0,x_h-y_s), the model uses g_s=u_s^p, tau0*dz_s/dt=g_s-z_s, and unilateral contact force F_s=max(0,F0*(g_s-epsilon*z_s)). The state is advanced once per internal substep using an exact exponential first-order-hold update, with endpoint values of g_s. This removes the previous tau*d(g)/dt dashpot proxy and gives a causal, history-dependent constitutive law.

The production processor obtains epsilon and tau from PianoHammerFeltCalibration at key preparation. The interpolated anchors are Stulov (1995) medium-hammer values at MIDI 21, 57 and 93. The force scale and exponent remain existing model parameters; neither is asserted to match Stulov's normalized force convention. storedEnergyJoules includes the candidate hereditary free-energy functional, including residual memory after separation. Since force is clipped unilaterally, this energy is treated as a diagnostic requiring explicit regression tests, not as a proof of passivity for all contact transitions.

The state-space model is in CoupledPianoCourse; the processor still drives the same shared bridge and soundboard chain. This change does not add measured hammer geometry, nonlinear contact-area evolution, or a fitted Estonia hammer profile.

## Stulov force normalization — next physical calibration step

The current production hereditary state-space law has key-dependent epsilon/tau0, but still uses the previous force scale and exponent against compression in metres. Stulov (1995) defines dimensionless compression y=U/d and gives medium-hammer F0/p anchors and string diameter d at A0/A3/A6. A correct parameter transfer must normalize compression by d and convert F0 from kN to N; it must not multiply a table F0 directly by raw metres. The next model revision should implement a key-dependent F0/p/d profile, compare contact force/time against Stulov's published reference cases, and document the remaining differences between that Estonia grand piano and the current project scale.

## Felt model dimensional calibration and runtime path

The current course model evaluates a key-specific felt force profile from Stulov (1995): dimensionless compression U/d, medium-hammer F0 converted from kN to N, exponent p, hysteresis ratio epsilon, and relaxation time tau0. Positive F0/d/tau parameters are log-interpolated between A0/A3/A6; p and epsilon are linearly interpolated and clamped outside the anchor span. The total hammer force scale is shared across the number of strings in the course. The exponential memory update remains exact first-order-hold, with its coefficients precomputed in prepare() and per-substep compression powers reused by both force evaluations.

The preceding epsilon/tau-only candidate is explicitly rejected: Windows run #302 compiled but failed 1/8 tests, with a twelve-note real-time factor of 1.17174 and reduced A4 periodicity/amplitude. The normalized dimensional force mapping is the corrective source revision, not a claim of accepted sound quality. Current Windows validation is run #314 / source SHA fe518732f090936443d81d24bd46e3745376e6bc.

## Candidate #315 verification

The Windows x64/MSVC candidate passed Standalone/VST3 build, all eight CTest suites, and actual JUCE MIDI processor diagnostics. The active hammer model now uses normalized compression U/d and Stulov medium-hammer F0/p/epsilon/tau anchors; the exact memory state is advanced with precomputed exponential coefficients. CI A4 periodicity is 0.996829, and the twelve-note real-time factor is 0.727274. Artifact ID 16961527303 was uploaded. No change was made to the downstream one-way bridge-to-soundboard architecture, per-key unison detuning remains 1.0, and the current result is not acoustic approval.

## Unison string tuning profile

Production course setup now assigns individual string frequency ratios from PianoUnisonTuning rather than setting every string to exactly 1.0. The symmetric profile preserves the geometric mean of the course pitch. One-string bass notes are unchanged; two-string courses are symmetric about the scale pitch; three-string courses use a centered middle string and symmetric outer strings. The spread envelope follows published tuning ranges: approximately 1-2 cents through F6 and up to 5 cents in the high treble. The current envelope is smoothed and provisional; it is not a measured per-note profile for this instrument.

The strings already share a per-course bridge coordinate, so this change enables beating within the course. It does not yet implement a common bridge state shared by different notes, nor full reciprocal bridge/soundboard mobility. Capleton's false-beat analysis demonstrates why bridge admittance anisotropy must eventually be included rather than assuming detuning alone explains every beat.

## Unison beating path validated

PianoUnisonTuning now provides per-string frequency ratios, replacing the production unity ratio. Symmetric offsets preserve the geometric mean of each course. Windows candidate #320 passed build, 8/8 tests and actual processor MIDI diagnostics; twelve-note realtime factor remained below 1.0. This creates intra-course beating, but bridge-induced false beats and cross-note bridge coupling are not yet modeled. The shared soundboard remains a one-way force receiver in the production processor.

## Reciprocal bridge/soundboard coupling

The production path now has a feedback port between each note's local bridge coordinate and the one shared Soundboard modal bank. The board exposes displacement and velocity at eight key-position zones, accumulated from its lowest 64 modes during the normal 1083-mode modal update. Each course applies a spring/damper reaction against the shared board state and returns the equal-and-opposite force to the board. All active notes read the same previous-sample board state, then their forces are summed before the board advances.

This closes the prior one-way coupling gap and permits cross-note transfer through a common board. It remains a reduced-order, staggered one-sample scheme; the feedback port is not an energy-conserving simultaneous mobility solve and has not yet been validated against measured bridge mobility. As of 2026-12-16, all retained board modes contribute to the queried port zones; see the complete modal coverage correction below. The 4.8e6 N/m contact stiffness and 0.25 Ns/m damping are provisional. A monolithic passive coupling and measured modal residues remain future work.


The first reciprocal external-board attempt (#321) built but failed two tests: one test stack overflow from an extra large Soundboard object, and six-note clipping/pitch shift from an excessively stiff one-sample delayed coupling spring. The test object is now heap-backed and the provisional port impedance has been reduced by 10x (4.8e5 N/m, 2.5 Ns/m damping). The staggered coupling remains provisional; run #322 is pending.

## Next polarization-model milestone

The current string state has one transverse polarization per physical string. Capleton (2004) shows that anisotropic reactive bridge admittance can split a single string partial into two close transverse modes, causing false beats that then interact with ordinary unison mistuning. A scalar bridge port cannot reproduce this. The next major model revision should add two orthogonal transverse modal banks per string and a 2x2 complex bridge-admittance coupling, fitted from measured bridge mobility rather than arbitrary detuning. Until then, the current unison profile captures only between-string beating.

## Shared bridge feedback candidate #322

The shared board now feeds displacement and velocity back into each active course and receives the equal/opposite bridge contact reaction. The 64-mode feedback port passes the Windows build and all eight tests at the reduced coupling impedance. The first stiffer trial clipped the six-note chord; the current 4.8e5 N/m port avoids clipping and keeps twelve-note rendering below real time, but the A4 pitch shift and reduced RMS show that the impedance is still provisional. The port is not yet instrument-calibrated.

## Hammer/felt force normalization across unison strings

The production felt law is local to each string contact. For a course with N strings, each string contributes its own Stulov force F_i=F0*(y_i^p-epsilon*z_i); the common hammer equation uses sum(F_i). The earlier implementation incorrectly divided F0 by N, which made the total contact force nearly independent of string count. CoupledPianoCourse::evaluate now uses the full per-string F0, and storedEnergyJoules sums the hereditary free energy over each string without the erroneous 1/N factor. The force coefficient is not multiplied as an audio gain; it restores the local constitutive law documented by Stulov's A3 example, which explicitly considers one string of a three-string set. The new regression checks the one-/three-string initial hammer-force ratio. See Stulov (1995), DOI 10.1121/1.411912, Sec. V, Fig. 4, pp. 2582–2583.

## Finite-width hammer excitation

Each physical string now receives a spatially distributed hammer force instead of a point-force modal projection. The contact half-width is derived from the key-specific circular crown radius and current felt indentation: a=sqrt(2Ru-u²), with indentation clamped to the radius. For a uniform normalized contact window, each sinusoidal mode's force shape is the point-strike shape multiplied by sinc(k*a). This follows the finite spatial force-density approach of Chaigne & Askenfelt (1994), DOI 10.1121/1.408459, Eqs. 4–5. The radius anchors (A0/A3/A6 = 17/11/5 mm) come from Stulov (1995), “A Simple Grand Piano Hammer Felt Model,” DOI 10.3176/eng.1995.2.05, Table 1. The implementation keeps total contact force and centre-point felt compression unchanged; only the spatial projection onto string modes is averaged over the finite contact patch. Uniform pressure and circular crown are provisional approximations requiring measurement-based refinement.


## Damper release architecture

Each physical string now has a precomputed finite-pad modal damping profile. The damper pad is represented by a spatially averaged dashpot; its partial-dependent damping coefficient is calculated during course preparation, never in the audio callback. MIDI note-on initializes the damper as lifted (key-action lead is abstracted), and MIDI note-off exponentially raises damper contact with a 15 ms time constant. The course integrator applies the resulting time-varying modal damping.

The current provisional grand-piano profile uses damper position 0.14L, 20 mm felt width, impedance ratio 0.1, and damperless upper register above MIDI 86. These values are imported from an open-source physical model, not measured for the target instrument. The current scalar string model does not yet separate vertical and horizontal polarization, damper felt bounce, half-pedal, or sustain pedal. The test suite verifies the analytic finite-pad average, partial-dependent loss, exact release time constant, and disabled damper.


## MIDI sustain path

MIDI CC64 is handled in the processor event stream. Each active voice tracks whether its key is still physically held. On note-off, the damper target becomes 1 minus the current normalized pedal value; when CC64 changes, only released active voices receive a new target. The course transitions toward the target with 5 ms lift and 15 ms fall exponential constants. The continuous pedal position therefore yields half-pedal damping rather than a binary sustain latch.

The simplified model does not yet represent pedal linkage dynamics, sostenuto, una corda, damper felt bounce, or the detailed action lead time. The note-on path assumes the damper has already lifted before hammer impact.


## Remaining major string-physics gap: longitudinal coupling

The production engine currently models only transverse string displacement. Published grand-piano models include geometric coupling between transverse and longitudinal waves; this mechanism produces longitudinal bridge force, phantom partials and precursors. The correct extension requires longitudinal modal states, an energy-consistent strain coupling, a longitudinal bridge-force path and a suitable radiation response. A simple amplitude-dependent transverse stiffness is not an equivalent substitute. This remains planned and unimplemented.


## Complete modal coverage at active reciprocal bridge ports — 2026-12-16

The production Soundboard bridge port previously summed only the first 64 board modes while the radiated-pressure renderer advanced all 1,083 modes. That made the board state returned to the strings a low-frequency truncation of a richer board model. The arbitrary 64-mode limit has been removed.

Each active course reads displacement and velocity at its key-position bridge zone. Those reads set a bit in `requestedBridgePortMask`. On the following `Soundboard::render()`, every retained mode is advanced once for radiation and contributes its displacement and velocity to each requested zone. Unrequested zones are skipped, so the full modal feedback is calculated only where active courses are connected. The request mask is cleared after consumption and during prepare/reset.

The independent impulse regression in `tests/physics/ModalPianoTests.cpp` computes the expected first-sample port displacement from the complete modal sum, using the public modal masses and mode shapes. It is specifically designed to fail if a low-mode truncation returns. This is a modal-coverage correction only: the port remains sample-held, course and board updates are staggered by one sample, and a full coupled work/energy residual plus substep-convergence study is still required. The generic board constants and radiation transfer remain uncalibrated to a named instrument.

## Bridge-interface dissipation telemetry — 2026-12-16

The coupled course now preserves the relative velocity evaluated alongside the last bridge-contact force. Its diagnostic `bridgeContactDissipationWatts()` reports the local interface dashpot loss `c * v_relative^2`; `bridgeContactRelativeVelocityMetresPerSecond()` exposes the matching evaluation-state velocity. The implementation deliberately uses the same state as the force calculation, rather than recomputing from the post-kick state.

This is a constitutive diagnostic, not a global energy ledger. The external shared-board port is still updated in a sample-held sequence, so a complete energy audit must include board modal energy, interface spring storage, course energy, external work, and the discrete coupling residual.

## High-rate / high-polyphony host contract — 2026-12-16

The product ceiling is Windows x64, 32-bit floating-point host buffers, 384 kHz sample rate, and 256 simultaneous piano voices. The physical state calculations remain double precision internally; conversion to float32 occurs only at the host output boundary. The processor allocates capacity for 256 independent note voices and maintains a compact active-voice index so per-sample iteration scales with currently sounding voices rather than the configured maximum. Voice allocation and stealing remain bounded event-path operations and require stress testing.

The current implementation has only a one-note 384 kHz float32 smoke regression. It does not establish 256-voice real-time capability. The previous 12-note benchmark already failed the real-time budget, so 256 voices at 384 kHz must be treated as an unmet target until Windows measurements prove otherwise. Acceptance must include 48/96/192/384 kHz physical-time equivalence, full 256-note stress, MIDI burst and sustain behavior, voice stealing, memory bounds, numerical/energy/convergence tests, and explicit listening review. Do not lower the 0.10 cycles/sample integration ceiling or truncate modal physics to pass throughput tests.


## Host and standalone output-format boundary — 2026-12-16

The required standalone output selections are 44,100, 48,000, 96,000 and 192,000 samples/s, plus 16-, 24- and 32-bit PCM output. These choices belong to the Windows standalone device/output layer, not the physical model's state precision.

The physical model retains double-precision state and integration. The current JUCE processor accepts `AudioBuffer<float>`; this is a 32-bit floating-point host interchange path. For VST3, the DAW owns device selection and sample-rate negotiation. The plugin can observe/report the host's active sample rate but cannot truthfully promise to switch the system device rate or endpoint PCM bit depth. For standalone, the app must query the selected device's supported rates/formats, present the intersection with the requested choices, negotiate the chosen device format, and perform any required float-to-integer conversion only at the final device boundary. If the device does not support a requested combination, it must be disabled or report the actual negotiated format rather than silently substituting.

The 16/24/32-bit choice must not quantize physical state or the plugin's float32 internal processing. Conversion policy (rounding, clipping, optional TPDF dither, and bit alignment for 24-bit PCM) needs dedicated unit tests and loopback/device verification. The current repository does not yet implement this standalone device-format negotiation or integer PCM output conversion. The prior 384 kHz processor smoke test was silent and is not evidence of supported output; selectable product rates are 44.1/48/96/192/384 kHz.


## Floating-point output precision extension — 2026-12-16

The output-format matrix is extended beyond integer PCM depth. Required standalone sample-rate choices remain 44.1/48/96/192/384 kHz. Output encoding choices are now: signed integer PCM 16/24/32-bit; IEEE-754 float32; and IEEE-754 float64. These are distinct encodings: “32-bit” alone must not ambiguously label integer PCM versus float32. The UI should group them as PCM integer (16/24/32) and floating point (32/64).

The physical model and its accumulators remain float64. A float64 output route is a true no-narrowing path only when the downstream host/device API and selected endpoint accept float64. For VST3, advertise and implement JUCE double-precision processing only when the host negotiates it; retain float32 as the compatibility route. The plugin cannot force a host to use double precision or control the DAW's hardware output encoding. For standalone, query actual Windows endpoint format support; if the endpoint cannot consume float64, convert at the final device boundary and clearly report the negotiated output format. Never claim “conversion-free” solely because the UI selection says float64.

Integer PCM conversion (16/24/32) remains a final-boundary operation with defined clipping, rounding, optional TPDF dither and 24-bit packing tests. Float32 conversion is also explicit narrowing at the final boundary. Add tests for float64 bit-preserving transfer where supported, float32 narrowing, integer full-scale boundaries, dither behavior, and unsupported endpoint fallback. No such complete output path is implemented or certified yet.


## JUCE double-precision host callback — 2026-12-16

GameandAudioProcessor now exposes both processBlock(AudioBuffer<float>&) and processBlock(AudioBuffer<double>&) and reports supportsDoublePrecisionProcessing() == true. Both callbacks delegate to one templated event/render implementation. Since renderVoiceMix() and the pressure gain are double, the double callback stores directly to AudioBuffer<double>; no float32 intermediate is introduced. This is a host-side capability, not a device-format guarantee: the VST3 host must negotiate the double path. Standalone endpoint negotiation, integer PCM packing, and physical loopback validation remain separate tasks.


### Selectable sample-rate set — 2026-12-16

The output sample-rate choice set includes **44.1 / 48 / 96 / 192 / 384 kHz**. The 384 kHz ceiling is an explicit selectable target, not merely an internal theoretical limit. Both float32 and float64 processor tests cover the five rates. Actual Windows endpoint capability and real-time operation at the upper rates require separate hardware validation.


## Audio callback reliability contract — 2026-12-16

The primary runtime acceptance criterion is uninterrupted, correctly paced audio on a supported configuration, not maximum sample rate, float64 output, or maximum polyphony on every CPU. The user explicitly permits the engine to select a lower workload on slower systems. A large audio-device buffer and low average CPU utilization must not conceal an internal callback stall, lock convoy, allocation, scheduler wait, unbounded event loop, or missed deadline.

### Hard real-time boundary

The device/host audio callback must be a bounded, non-blocking renderer. It must not allocate/free memory, acquire a contended mutex/critical section, perform file/network/UI/log I/O, wait on a condition variable/event/future, sleep/yield, initialize large tables lazily, or invoke code with unbounded work. All memory, voice state, lookup tables, filters, and scratch buffers are prepared before playback or resized only while the device is stopped. Cross-thread control uses bounded lock-free queues or atomics with explicit overflow behavior. GUI/state persistence and expensive analysis stay off the audio thread.

Every callback must complete within its actual deadline: blockSize / negotiatedSampleRate. Validation records callback duration distributions and deadline misses (including maximum and high percentiles), not just total render time or average CPU. Test at multiple block sizes and rates, with dense MIDI event bursts, voice starts/stops, sustain, voice stealing, long release tails, and repeated start/stop/device reconfiguration. A passing offline render-time average is necessary but not sufficient; Windows device loopback/dropout tests are required.

### Graceful capacity policy

The engine must not automatically lower sample rate, precision, polyphony, or model quality. The user selects output options to match the CPU and device. Preserve the selected configuration exactly; do not silently change quality or voice count during playback. If the selected workload exceeds the machine's capacity, expose the measured limitation clearly and let the user choose lower settings. Internal callback work must still be bounded and non-blocking; do not solve overload by secretly degrading output.

The engine must not claim an absolute guarantee against external OS scheduling, faulty drivers, device disconnection, or hardware failure. The product guarantee is narrower and testable: within the declared supported configuration and workload envelope, internal code must not miss audio deadlines because of its own blocking, allocation, synchronization, or unbounded work. If the measured safe envelope cannot be maintained, playback must report/degrade safely rather than emit stale blocks or silently accumulate latency.

### Current code audit findings; not yet fixed

- processBlockImpl() directly advances all active courses and the 1,083-mode soundboard synchronously on the host callback. There is no decoupling buffer or deadline telemetry.
- noteOn() copies an entire prepared CoupledPianoCourse into a live voice on the audio thread. The copy is bounded and allocation-free for the current fixed-size type, but its worst-case cost must be measured and preferably replaced by a preallocated/resettable state path.
- When all 256 voices are active, note-on scans the full voice array to select a steal candidate. This is bounded but adds event-time work.
- MIDI events are iterated directly from the host buffer; a documented per-block workload/overflow policy and dense-event regression are not yet present.
- Existing realtime tests time aggregate offline renders. They do not measure per-callback deadline misses, scheduler jitter, callback-tail latency, or real Windows device loopback.

These findings define the next implementation and test work. No dropout-free claim is made until those gates are implemented and measured.


### User-controlled output capability policy — 2026-12-16

Automatic output degradation is explicitly not required and must not be implemented. The user chooses sample rate, precision, and polyphony to match the CPU and audio device. The engine must preserve those choices and must not silently reduce quality, sample rate, precision, or voice count during playback. Capability diagnostics may report measured limits and recommend that the user select lower settings, but the user makes that decision. This does not relax the hard real-time requirements: eliminate internal callback blocking, allocation, unbounded work, and synchronization stalls; do not mask those defects with automatic quality reduction.


### User-selected polyphony ceiling (2026-12-16)

The voice bank has 384 preallocated slots and exposes exactly five selectable ceilings: 32, 64, 128, 256, and 384. The default is 128. The GUI selection is published through an atomic scalar; the audio thread reads it at note-on and restricts new voice allocation and voice stealing to the selected prefix. No automatic reduction is permitted. When the user lowers the ceiling, already-running voices outside the new prefix are not abruptly cut; their existing tails may temporarily overlap the new ceiling, but no new note is assigned outside it. This avoids clicks and preserves the selected setting without silently killing tails. The 384-slot memory capacity and UI/API selection are not a real-time performance certification; 384-note dense MIDI stress, callback deadline distributions, and Windows loopback tests are still required.


### Default polyphony selection

The startup default is 128 voices. Users can still explicitly select 32, 64, 128, 256, or 384; the engine does not automatically alter the selected value.

### 384 kHz preparation ceiling defect found — 2026-12-16

A source audit found a contradiction between the advertised/tested five-rate matrix and the engine's actual preparation guards. `CoupledPianoCourse::prepare()`, `ModalString::prepare()`, and `Soundboard::prepare()` still rejected sample rates above 192,000 Hz. The processor's smoke tests already requested 384,000 Hz, but the active physical course and soundboard could therefore remain unprepared and produce silence. This is an implementation defect, not a CPU-capability limit.

The guards are now raised to 384,000 Hz to match the explicit user-selected range. This does not guarantee that a particular host/device supports 384 kHz or that the full model meets real-time deadlines at that rate. The Windows processor regression must prove non-silent finite output at 384 kHz in both float32 and float64 paths; device negotiation and real-time deadline tests remain separate. No automatic rate or quality fallback is introduced.


## Production string–bridge–soundboard time-stagger audit — 2026-12-17

The production callback currently performs the following sequence per output sample:

1. Each active piano course receives the shared soundboard displacement and velocity cached from the preceding board render.
2. The course integrates its internal states over its configured substeps while that external board port state is held constant.
3. The course's bridge contact force is accumulated into the corresponding shared board drive zone.
4. The shared soundboard advances its 1,083 modal states once at the output sample rate, then projects the requested bridge-port states for use on the next sample.

The bridge spring/damper force is applied with opposite signs to course bridge and board modal equations, which is the correct continuous-time action/reaction convention. However, the held external port and staggered updates mean the discrete work done on each subsystem need not cancel exactly over a sample. The present local non-negative dashpot and reciprocity-sign checks do not establish global discrete passivity or energy conservation.

Required validation before claiming a physically energy-consistent coupling:

- Track course energy change, board modal energy change, interface spring energy change, dissipative loss, and external work separately.
- Calculate the interface work residual using the same time-centred force and velocity conventions used by the discrete integrators.
- Test lossless interface conditions first, then add each physical damping term separately.
- Sweep 44.1/48/96/192/384 kHz, course substeps, port zones, contact stiffness and excitation amplitude; check residual convergence and absence of systematic energy growth.
- Compare a power-consistent midpoint/implicit port solve (or another proven discrete-gradient/passivity-preserving scheme) against the current held-port baseline. Preserve all FP64 states and all board modes.

Research basis: Chabassier & Joly (2010), DOI 10.1016/j.cma.2010.04.013, on fully implicit energy-preserving schemes; Chabassier, Chaigne & Joly (2013), DOI 10.1121/1.4809649, on global piano modeling and energy-preserving coupling. See RESEARCH.md. The present implementation remains a staggered engineering approximation, not a reproduction of those schemes.


## Sparse generalized plate eigenanalysis — implementation boundary

`SparseGeneralizedSymmetricEigen` provides an offline FP64 Lanczos path over the CSR (K) and (M) operators assembled by the orthotropic plate mesh. It solves the generalized symmetric problem without materializing a dense matrix of the full plate dimension. The mass inverse action is computed iteratively with diagonally preconditioned conjugate gradients; Lanczos vectors are reorthogonalized in the (M)-inner product, and the small projected tridiagonal system yields the lowest requested modes.

This is a numerical solver foundation, not a complete soundboard. It is not yet called by `PluginProcessor`, and no physical plate geometry, piano-specific rim/frame support, ribs, bridge attachment, crown/downbearing prestress, damping, radiation transfer, or string/board reciprocal production coupling has been integrated through this path. The solver's unit regression and Windows Actions result must pass before it is used by the FEM pipeline. Acoustic/listening approval remains NOT APPROVED.


The sparse eigen solver's regression now covers both a diagonal analytical case and a non-diagonal coupled mass case. The latter compares eigenvalues to the existing small dense reference and verifies the generalized residual directly. The dense solver is test-only for this comparison; the plate-scale path remains CSR/Lanczos. This still does not establish production integration or physical calibration.


## Production discrete power-port coupling — candidate implementation (2026-12-18)

The active JUCE processor now solves the eight spatial bridge-zone reactions simultaneously before advancing either the live course states or the shared coupled orthotropic plate. At each output sample, the board exposes two affine maps from the candidate zone-force vector to a next-sample midpoint displacement and a force-conjugate discrete velocity. Every active course is copied to a fixed workspace, assigned the interpolated values at its key's bridge position, and replayed from the same pre-sample state. Its sample-averaged contact reaction is distributed to the same zone vector. The fixed-point iteration is bounded to 32 iterations; only the last replayed states are committed, after which the force vector advances the plate once.

This is a production-path synchronization improvement over the former sample-held instantaneous position/velocity interface. It uses FP64 and fixed-size memory and adds no audio-thread allocation or lock. The repeated course solves create a polyphony-dependent CPU cost; the existing 16-note real-time gate remains mandatory. The convergence flag/residual are diagnostics, not proof of global energy conservation. A complete ledger for the contact spring, board storage, course storage, and all modeled damping losses remains a separate acceptance requirement. All plate, bridge, felt and radiation parameters remain provisional and uncalibrated; this source is not approved for listening.


## Production port-work residual and source-pitch observability — Stage 14 candidate (2026-12-18)

The production processor now accumulates course-side power flow at the shared board port and compares it sample by sample with board force-conjugate discrete work, computed from the same eight-zone affine velocity map used by the synchronized force solve. Block diagnostics retain maximum absolute/relative work residual, nonconvergent sample solves and maximum fixed-point iterations. This is a port consistency ledger, not a complete global energy balance: it does not account for all course storage changes, felt/hammer losses, string/bridge damping, soundboard modal dissipation, or acoustic radiation work.

A4 pitch verification distinguishes the live course bridge generalized velocity from radiated soundboard pressure. An opt-in fixed-capacity FP64 capture records source-side bridge velocity for offline tests; normal plugin operation leaves capture disabled. Radiated pressure autocorrelation remains a separate dominant-periodicity diagnostic because the soundboard transfer can shift its dominant lag without changing the source fundamental. This change is not acoustic calibration and is pending Windows validation.


## Sample-rate-specific active orthotropic soundboard basis — Stage 15

The plate eigensolve still requests the configured maximum of 48 lowest modes. Before building the real-time modal recurrence, the basis is truncated to the sorted eigenfrequencies strictly below (0.45 f_s), where (f_s) is the negotiated output sample rate. The generalized eigenvectors are stored DOF-major with modes contiguous within each row, so truncation compacts the retained columns in every DOF row; it does not resize the matrix as though it were a flat list of modes. Eigenvalues, frequencies and residual bounds are shortened consistently, and the plate evaluator's mode count is updated to the active basis size. This preserves the full coupled two-dimensional orthotropic eigenvectors for every retained mode.

The production Soundboard wrapper accepts the sample-rate-dependent active count while retaining the 48-mode configured budget. It rejects an empty basis or any active mode at/above the 0.45 (f_s) limit. At 48 kHz, all 48 configured modes remain available when they are below 21.6 kHz; at 22.05 kHz, modes at/above 9.9225 kHz are excluded. This is a sample-rate anti-alias safety cutoff, not a global quality optimization or permission to discard modes at higher sample rates.

Stage 14's course/board discrete port-work comparison remains a separate open gate. Stage 15 adds the absolute and relative residual values to the single-note and 16-note Windows test diagnostics without loosening the (10^{-8}) relative threshold. A successful build or test will not by itself prove global energy conservation or acoustic realism; all physical plate/bridge/radiation parameters remain uncalibrated and listening approval remains NOT APPROVED.


## Exact board-port velocity in the course work ledger — Stage 16

The course substep work ledger now reads the board-port velocity from the same stored state used by the force evaluation. For the external shared-board port this is the imposed `externalBoardVelocity` directly. For an internal modal board it is the same ordered projection (sum_i psi_i v_i) used by `evaluate()). The previous reconstruction (v_b=v_c-(v_c-v_b)) could lose significant digits when the board velocity was small relative to the moving course bridge velocity; the corrected ledger avoids this subtractive cancellation without changing the mechanics update, force law, or integration scheme. The beginning-of-substep value is captured before the first half-step and the endpoint value after the first half-step, matching the trapezoidal force quadrature.

A focused regression imposes an external board velocity of (10^{-8},mathrm{m/s}) while the course bridge is moving at a much larger scale, then compares the recorded board-port work against sample-average contact force times the exact imposed velocity and sample period. This is a numerical work-ledger correction, not a claim that the partitioned production coupling is globally conservative or passive.

## Modal cutoff verification — Stage 16

The production soundboard requests 48 lowest coupled eigenmodes. At 22.05 kHz, all 48 modes returned by the current production geometry are already below the (0.45f_s=9,922.5) Hz cutoff; retaining all 48 is correct and the test must not require a lower count merely because the sample rate is lower. The production invariant is that every retained mode lies strictly below (0.45f_s). A separate short-geometry plate test creates a candidate spectrum that straddles this cutoff, so the generic modal filter and DOF-major eigenvector column compaction are tested for actual removal of above-cutoff modes. This isolates the filtering behavior without changing the production board's 48-mode budget.


## Production eight-port fixed-point solver — Stage 17

The real-time processor solves an eight-zone fixed-point system: trial course reactions define the shared-board force vector, while the board's discrete-gradient affine maps provide the midpoint displacement and power-conjugate velocity consumed by each course. Every trial restores the pre-sample course state, so iterations are algebraic and only the final course state is committed. The convergence target is (10^{-13}) times the maximum of 1 N and the largest measured zone force; the production discrete port-work acceptance limit remains (10^{-8}) relative.

To reduce repeated complete course integrations without changing that fixed-point equation, the solver uses depth-one Anderson/secant acceleration over the eight zone residuals. Its scalar least-squares extrapolation is accepted only when finite, bounded, and within a local correction trust region; otherwise the solver uses the ordinary Picard update. The final measured reaction vector still drives the board, and the existing force residual, work residual, and convergence failure diagnostics remain authoritative. This is an acceleration of the nonlinear solve, not a looser tolerance or a change in the physical model. Windows test evidence is pending.


## State-only course workspace for simultaneous port-solve replay — Stage 18

A voice's course configuration and derived modal arrays (frequencies, masses, stiffness, damping, spatial force shapes, bridge coupling and integration coefficients) do not change during a fixed-point sample replay. Only the string/hammer/bridge state, felt memory, damper state, board-port state and last-sample diagnostic values change. The processor now copies the fully prepared course into its per-voice trial workspace once on note-on, then calls `copyDynamicStateFrom()` before each algebraic replay and again when committing the converged state. The state-copy routine refuses an unprepared or incompatible string/board/substep topology; a full-object fallback remains at both call sites.

The regression continues two identical prepared courses from the restored state and checks next-sample output, stored energy and contact forces. This removes repeated coefficient-array copying but does not alter the physical equations, solver residual or power-conjugate port maps. Session-wide iteration and work metrics are accumulated from prepare through all host blocks, enabling genuine multi-block performance/work diagnostics. Windows evidence is pending.


## Shared affine soundboard port response across active courses — Stage 20

The eight midpoint-displacement and force-conjugate discrete-velocity outputs for one force-guess vector are shared by all active courses. Previously, each note recomputed its two interpolated 8-term compliance rows during every fixed-point iteration. Stage 20 evaluates all eight rows once per iteration, preserving the FP64 coefficients and source-zone summation order. Each note then interpolates its adjacent precomputed values.

The fixed-point equation, port-work ledger, course integrator and board update remain unchanged. A deterministic regression compares batched and scalar outputs for seven signed force vectors and thirteen note positions. Windows validation is pending; no timing improvement is claimed before measurement.


## Course-subsystem dissipative-work snapshots — Stage 22

The course model now exposes an opt-in, allocation-free per-output-sample breakdown of five modeled loss channels: string modal and distributed-damper viscous loss, bridge viscous loss, optional internal modal-board viscous loss, bridge/board contact-dashpot loss, and hereditary felt-memory relaxation loss. The terms are calculated from endpoint powers and trapezoidally integrated over the existing velocity-Verlet substeps. The felt-memory term follows the derivative of the existing hereditary felt storage function; no new felt force or state equation is introduced.

The ledger is disabled by default and only reports the most recent output sample when explicitly enabled. It does not change the production audio path, integration scheme, force law, parameters, mode counts or FP64 state. Dynamic-state workspace restores preserve the last diagnostic snapshot.

These per-course trapezoidal integrals are diagnostic dissipation estimates, not an exact discrete energy identity. The coupled orthotropic soundboard retains its separate exact-recurrence storage/input-work/dissipation ledger. Neither subsystem ledger alone establishes complete global course/board energy conservation; the sample-level eight-zone force fixed point is not a common internal-substep-grid monolithic solve. Windows validation is pending.

## Signed hammer-contact energy-mismatch audit — Stage 24

The opt-in course ledger now separates three signed contact bookkeeping terms from dissipated work: finite-patch modal force versus centre-point felt-potential gradient, unilateral/clamped applied force versus the raw potential-gradient force, and the felt compression potential removed when `hammerActive` is cleared at the first no-force separation transition. The first two are integrated as endpoint power mismatches over the existing Verlet substeps; the third records the exact branch-change in the existing stored-energy expression at that transition.

The algebraic impact-residual expectation is the sum of the two signed mismatch works minus the signed felt potential removed at separation. The audit is enabled only with the existing diagnostic flag, is copied with dynamic state, and does not alter any force, state or integrator equation. It is a hypothesis-checking ledger, not a proof of energy conservation. Windows validation is pending.
## Stage 24 compile correction

The initial Windows build exposed a getter/backing-field name collision for the contact audit snapshot and a missing `[this]` capture in the diagnostic trapezoidal integration lambda. The backing field is now `lastSampleHammerContactEnergyAuditSnapshot`; the getter remains `lastSampleHammerContactEnergyAudit()`. The lambda explicitly captures `this` to read the existing `stepSeconds`. These are compile corrections only; the audit math and production physics remain unchanged. Corrected Windows validation is pending.
## Stage 24 signed-potential regression correction

The potential branch-change term is `U_before - U_after` and is intentionally signed. Its sign indicates whether clearing the active compression branch removes stored energy or increases the stored-energy expression; it is not a non-negative dissipation channel. The regression therefore validates finiteness, not positivity, and prints all three signed mismatch terms if the audit fails. No model equation is changed.
## Stage 24 Windows result — hammer-contact residual explanation

Windows validation of the signed hammer-contact audit passed in Push #984 and PR #985. The impact residual at 1x/2x/4x was `1.83372346e-4 / 1.83365278e-4 / 1.83356135e-4 J`. Finite-patch work was `9.96082741e-7 / 9.96195422e-7 / 9.96223630e-7 J`; unilateral/clamp mismatch work was `3.63927055e-8 / 1.80177297e-8 / 8.98518482e-9 J`; signed potential removed was `-1.82376233e-4 / -1.82355605e-4 / -1.82349787e-4 J`. The explained residual was `1.83408709e-4 / 1.83369818e-4 / 1.83354996e-4 J`, leaving `-3.63630553e-8 / -4.54023073e-9 / 1.13884658e-9 J` unexplained. This confirms the Stage 24 ledger accounts for nearly all of the impact/contact residual in this fixture; it does not certify global course/board energy conservation or acoustic validity.

## Current string PDE and modal-basis definition — 2026-12-19

The full equation, units, boundary conditions and closed-form pinned-string frequency derivation are maintained in [STRING_PDE_AND_INHARMONIC_EIGENFREQUENCIES.md](STRING_PDE_AND_INHARMONIC_EIGENFREQUENCIES.md). The active production course basis is the damped Euler-Bernoulli stiff string:

\[
\mu y_{tt}=Ty_{xx}-EI_Ay_{xxxx}-2\mu\sigma_0y_t+2\mu\sigma_1y_{xxt}+p_{\rm ext}(x,t),
\]

with ideal pinned sine modes \(k_n=n\pi/L\), plus a moving bridge generalized coordinate. Its uncoupled basis frequencies are computed directly as

\[
\omega_n^2=\frac{T}{\mu}k_n^2+\frac{EI_A}{\mu}k_n^4.
\]

The production basis uses spatial-loss rate \(\sigma_0+\sigma_1k_n^2\) and the finite-pad modal damper coefficient. A separate ModalString class uses B-normalized frequencies and has an additional amplitude-dependent geometric tension term \(\Delta T=EA\sum_n k_n^2q_n^2/4\); this is not the equation currently rendered by the processor's CoupledPianoCourse path.

The pinned closed-form formula is not the clamped-end solution and is not the eigenfrequency spectrum of the fully assembled moving-bridge / soundboard system. Real termination compliance, winding construction and measured per-string properties remain calibration gates.
