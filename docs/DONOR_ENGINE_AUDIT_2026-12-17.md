# External physical-piano engine source audit — 2026-12-17

## Purpose

The user explicitly requested reuse/copying of an existing physical-piano engine rather than repeatedly extending the current reduced model with speculative constants. This audit compares candidate source trees against the project's non-negotiable constraints:

- Windows x64 / MSVC delivery.
- FP64 physical state and internal audio path; conversion to the host's float audio buffer is permitted only at the JUCE boundary.
- Physical hammer/string/bridge/soundboard coupling and defensible acoustic radiation, not a sampled instrument, stochastic tone generator, or post-EQ substitute.
- Source provenance and license compliance before copying.
- Actual build, numerical validation, and listening approval remain separate gates.

## Candidate review

### 1. Pianolib — strongest research-model candidate; source inspection blocked

**Source:** [Inria GitLab pianotouch/pianolib](https://gitlab.inria.fr/pianotouch/pianolib), branch reported as master.

**Provenance and license:** Castera & Chabassier's 2024 paper identifies Pianolib as a C++ toolbox for piano simulation and explicitly states that the code used for the paper is available under GPLv3. The authors' physical-modeling research page lists the same software. See:
- [Castera & Chabassier (2024), ESAIM M2AN, data availability statement](https://www.esaim-m2an.org/articles/m2an/pdf/2024/05/m2an230209.pdf)
- [Chabassier, physical modeling of the piano](https://juliettechabassier.perso.math.cnrs.fr/public/focus/2023/piano/)

**Important scope limitation:** the cited paper concerns a quadratized time-integration method for a rotating flexible piano hammer shank. The repository is described as a piano-simulation toolbox, but the actual repository tree, source files, dependencies, build system, precision types, and license file have not yet been inspected. It is therefore a promising source, not yet an approved donor or a confirmed full-engine replacement.

**Access result:** the Inria GitLab web front end returned an Anubis access-denied page in this environment; direct network retrieval from the container also failed because the host could not be resolved. No source file was copied. Do not claim otherwise.

**Decision:** inspect this repository first when source access is available. Specifically verify whether it contains the nonlinear string/hammer, bridge coupling, soundboard plate, and radiation modules; inspect every audio/state type for FP64; and establish the exact build dependencies before selecting any component.

### 2. Unsampled Piano — best visible geometry/FEM donor, not safe to copy wholesale

**Source:** [mgth/unsampled-piano](https://github.com/mgth/unsampled-piano), GPL-3.0-or-later.

The documented chain is hammer/felt → stiff strings and unison coupling → orthotropic modal soundboard → Rayleigh radiation, with frame/rim, dampers, pedals, sympathetic resonance, and room treatment. Its fem.rs contains a geometry-dependent Reissner–Mindlin-style board FEM with rib and bridge heterogeneity, making it materially more relevant to Gameand's missing board geometry than a rectangular separable Ritz bank.

The precision audit found a critical incompatibility:
- FEM assembly, material parameters, stiffness/mass assembly, and eigenvalue work are predominantly f64.
- The generated FEM mode shapes are compressed into i16 values with f32 per-mode scales; support reactions are stored as f32.
- The real-time board.rs, voice.rs, engine.rs, and output buffers use extensive f32 state and DSP.

Copying its runtime engine unchanged would violate Gameand's FP64 requirement. A possible narrow reuse is the offline geometry/FEM methodology, with full-precision modal data exported into Gameand's FP64 runtime. That would require explicit source modifications, validation of the modal normalization and bridge reactions, and GPL-3.0-or-later compliance. It is not yet integrated.

### 3. Coopiano — FP64 C++ reference, but its soundboard is not a physical FEM board

**Source:** [peterc/coopiano](https://github.com/peterc/coopiano), MIT.

This C++17 source is substantially double-based: its hammer/string state, bridge-force buffers, sympathetic-resonance state, convolution buffers, and internal audio buffers use double. The host output is converted to float at the final output boundary. It is an attractive language/precision match.

However, its bridge admittance is a stochastic modal approximation with empirical mobility normalization, and its soundboard impulse response is synthesized from a randomized modal continuum, decay curves, and an empirical radiation envelope. It is not a geometry-resolved plate/rib/bridge/rim model. The README also labels the project very early and says non-macOS builds have not been verified.

**Decision:** do not replace Gameand's physical soundboard with this generated IR. It may be useful later as a double-precision hammer/string or timbral comparison reference, but no code has been copied.

### 4. FigBug Piano — not suitable for the FP64 path

**Source:** [FigBug/Piano](https://github.com/FigBug/Piano).

The inspected digital-waveguide, hammer, and piano implementation uses float extensively in its string state, contact, and audio path. Its public metadata and README also report inconsistent GPL version information (GitHub metadata says GPL-2.0 while README text says GPL-3.0). It is therefore neither a precision-compatible drop-in nor a license-clean shortcut.

## Engineering decision

1. Do not wholesale replace the current Gameand engine with any candidate reviewed above.
2. Prioritize source inspection of Pianolib because it is C++ and directly connected to the authors' energy-based piano modeling research, but do not infer its complete scope from its title or paper citation.
3. If Pianolib cannot be inspected, investigate a narrow Unsampled Piano FEM reuse path: preserve its geometric board/rib/bridge assembly, remove its lossy shape/reaction storage for the integration path, and export modal frequency, mass normalization, bridge-port shapes, and radiation data as FP64 into Gameand.
4. Keep the existing production string/course path and FP64 soundboard recurrence until a replacement passes side-by-side force, mobility, mode-shape, work/energy, stability, and real-time measurements.
5. Any GPL-derived source published in this public repository must retain its notices and comply with the applicable GPL obligations. "Non-commercial" or "not intended for distribution" does not make a public repository private. Do not copy code before the exact source and license are verified.

## Current Gameand validation state

- Branch: physics/soundboard-modal-redesign.
- Source head at this audit: 1400c0a0e875f06f89e009a82a22ea8a4c1f1a08.
- [Windows Actions run #693](https://github.com/udjd2772/Gameand/actions/runs/50013101205): configure completed; Standalone/VST3 build still running at the last poll; CTest has not started. No success is claimed.
- The prior orthotropy change remains a material-derived first-order prior, not a calibrated piano soundboard. The production course/board energy defect, measured board geometry, full radiation validation, and listening acceptance remain open.

## Next source-integration gate

Obtain and inspect the full Pianolib source tree and build instructions. Produce a file-by-file reuse map with exact types, equations, dependencies, licenses, and tests. Only then choose a minimal donor component and add a Windows Actions build/test target. Do not add a source-vendoring commit that cannot be compiled or exercised.
## Expanded research intake directive — 2026-12-17

The user has explicitly directed that the research search must not exclude useful work merely because it is non-commercial, GPL, AGPL, or otherwise inconvenient. Apply this as a broad research-intake policy:

- Read and compare relevant papers, theses, datasets, experimental reports, source repositories, and implementation notes regardless of commercial-use classification.
- For code, distinguish private local study/use from copying into this public GitHub repository. A non-commercial intention does not itself grant copying rights or waive a source license. Publicly visible source must still be used under its actual license/permission; no-license and proprietary/no-cloning material is not a donor.
- Preserve the user's FP64 invariant. FP32 paths can still be studied as references, but are not adopted unchanged into the internal physical/audio signal path.
- Record negative findings and partial reuse opportunities rather than silently dropping candidates.

### Additional candidates inspected

#### Dussek — broad physical-modeling and calibration reference

**Source:** https://github.com/ccoors/dussek, AGPL-3.0-or-later, Rust engine with C++ plugin; README reports Windows builds and real-time hammer/string/soundboard/damper/pedal simulation.

Its architecture has a physical parameter compiler (engine/src/physics.rs) for stiff strings, inharmonicity, frequency-dependent losses, bridge coupling, coupled unison modes, hammer/felt force, and modal soundboard data; nonlinear felt contact and sub-stepping in engine/src/voice.rs; eight bridge excitation zones and per-zone radiation responses; and sympathetic resonance.

**Precision incompatibility:** engine/src/kernel.rs explicitly uses f32 complex one-pole banks and f32 drive buffers; engine/src/resonance.rs likewise stores resonance poles, coupling and share in f32. voice.rs states that exact mode state is kept in f64 and re-synchronized periodically, while the fast modal kernel remains f32. This is not acceptable as-is for Gameand's all-FP64 internal audio/physics requirement. It is nevertheless an important reference for hammer contact, bridge-force accounting, calibration workflow, eight-zone radiation, performance measurements, regression testing and instrument-data schema. Any port must retain the equations and convert the complete runtime state/kernel to FP64, then remeasure CPU cost and stability.

**Model limitation:** its documented soundboard is a synthetic modal board with fitted radiation responses, not a geometry-resolved rib/bridge/rim FEM. Use as a calibration and runtime architecture reference, not as proof of a fully geometry-resolved piano body.

#### OpenPiano — finite-difference string and hammer reference

**Source:** https://github.com/michele-perrone/OpenPiano, AGPL-3.0.

The inspected string_hammer.h has double hammer/string physical parameters and finite-difference string state, including bridge boundary impedance and nonlinear hammer contact. The piano.h block/audio buffers are float, so it cannot be copied unchanged into the FP64 path. The README describes the project as alpha quality and identifies finite differences as its string solution. Potential use: compare its FD equations, boundary treatment, and hammer/string interaction with Gameand's modal course model; port equations with double state only after stability and convergence tests.

#### bBpiano — research references are useful; implementation is not a permitted donor

**Source:** https://github.com/opus-arc/bBpiano.

The repository's current LICENSE is explicitly a proprietary "CLI Use and Extension License 1.2", not an open-source license. It says no source code, implementation details, or model parameters are licensed by the agreement, and it prohibits cloning the synthesis functionality / protected implementation. Its non-commercial extension permission is narrowly constrained to communicating through the public interface and does not authorize copying the engine. Therefore do not copy or port its code or implementation. Its cited literature and public research references may still be read independently: Bank et al. (2000), Bensa et al. (2003), Bank, Zambon & Fontana (2010), Chabassier, Chaigne & Joly (2013), Plath (2019), and Tominaga & Sato (2026). Treat those papers and datasets according to their own access and use terms.

#### Simple reference implementations

- https://github.com/lucainiaoge/piano-physics-model describes a hammer–string–bridge–soundboard simulation and includes a review PDF based on Balázs Bank's work. Inspect its actual LICENSE and code before reuse; repository visibility alone is not a license grant.
- https://github.com/joaocarvalhoopen/Physically_Modelled_Piano_in_Odin is MIT and documents commuted waveguide techniques, hammer hardness, calibrated loop filters, detuning, sympathetic resonance, and damper behavior. Its README calls the project a simple learning model, so use it for algorithmic comparisons, not as a production-quality donor.
- https://github.com/danielpodrazka/piano is a useful MIT reference for modal synthesis, hammer nonlinearity and measured decay fitting, but its soundboard is based on impulse responses derived from reference recordings; not a fully physical board.
- https://github.com/Lorenzoncina/Physical-Modeling-Piano-Synthesis documents hammer/string finite differences and waveguides, but approximates the soundboard with a recorded-piano convolution. Not a replacement for a physical soundboard.

### Revised priority

1. Continue seeking actual Pianolib source access and inspect its full C++ model.
2. Deep-audit Dussek's physics, fitting/calibration and test methodology; it is the broadest currently accessible real-time physical piano reference, but port only FP64-compatible equations/modules.
3. Cross-check hammer/string finite-difference and contact equations against OpenPiano, Unsampled Piano and primary literature.
4. Retain Unsampled Piano's geometry-dependent FEM as a leading soundboard geometry donor, subject to eliminating its quantized/FP32 export/runtime paths.
5. Do not copy bBpiano implementation. Extract and study only independently accessible papers and datasets.
6. Build a comparison harness with identical note/velocity/strike geometry and report modal frequencies, decay, bridge force, mobility, energy balance, spectral envelopes, CPU cost, and numerical precision. No source is accepted based on repository claims alone.


## Deep FEM formulation follow-up — Unsampled Piano (2026-12-17)

Repository inspected: https://github.com/mgth/unsampled-piano, current `main`, file `crates/piano-core/src/fem.rs` (GPL-3.0-or-later).

### What the implementation actually solves

- The soundboard is represented as a spatially varying Reissner–Mindlin plate, not a scalar-frequency product bank.
- Each node carries transverse displacement and two rotations; MITC4 rectangular elements use assumed shear to avoid shear locking.
- Element integration uses 4×4 quadrature. The material stack is reduced using classical laminate theory, including the coupling correction `D* = D − B·A⁻¹·B`; the model includes plate thickness variation, ribs, bridge geometry, grain direction, outline and rim support conditions.
- The generalized eigenproblem is `K x = λ M x`. Low modes are extracted by spectrum slicing: inertia counts from `K − λM`, shift-invert Lanczos with full reorthogonalisation, and banded factorization. This is a credible offline route for obtaining geometry-dependent modes without pretending the product basis diagonalizes the orthotropic plate.
- The source comments identify the FEM default as a Steinway D geometry/reference based on Chabassier's thesis and RT-425. It must not be treated as generic measured geometry for every piano.

### Precision and reuse boundary

- The FEM assembly/eigensolve uses substantial f64 arithmetic and stores modal frequencies in f64.
- The exported eigenvectors are quantized to i16 with one f32 scale per mode; support reactions are f32.
- The real-time modal kernel in `board.rs` uses f32 complex poles, states, inputs and outputs. Therefore the implementation cannot be copied unchanged into Gameand's all-FP64 mechanical/audio signal path.
- License is GPL-3.0-or-later. The source can be studied and its license terms honored where compatible, but a code port into the public Gameand repository would carry GPL obligations. No code is copied in this audit.
- The most valuable independent implementation target is its *method*: geometry/material-aware Reissner–Mindlin element assembly, full generalized mass/stiffness operators, verified shift-invert Lanczos, mass-normalized FP64 eigenvectors, FP64 bridge reactions and FP64 runtime modal state.

### Gameand-specific adaptation requirements

1. Start with an explicit documented grand-piano board mesh and material/geometry dataset; don't transplant Unsampled Piano's Steinway D defaults as universal constants.
2. Use a C++ FP64 implementation or a license-compatible dependency; keep eigenvectors, modal masses, bridge residues and radiation weights in double precision through serialization and runtime.
3. Validate element convergence under mesh refinement, eigenpair residuals, generalized mass orthonormality, positive definiteness, symmetry/reciprocity and sensitivity to rim/rib/bridge geometry.
4. Derive bridge-zone inputs and outputs from the same eigenvectors, then validate the multiport mobility matrix for reciprocity and passivity.
5. Compare any independently reconstructed or externally derived geometry against the active two-dimensional C1 orthotropic plate basis, then validate modal frequencies, mode shapes and complex bridge mobility against measurements before any production replacement.

The active Gameand source now solves a two-dimensional orthotropic Kirchhoff–Love plate generalized eigenproblem using C1 Hermite finite elements. The donor geometry is a possible independent reference dataset; it must be evaluated against the current implementation and measured data, not treated as a production replacement by assumption.


### Geometry data source and validation claims inspected

The donor's `docs/real_board.md` identifies its reference as the IRCAM Steinway D, based on Chabassier's 2012 thesis and Chabassier & Duruflé RT-425:

- Thesis: https://pastel.hal.science/pastel-00690351/file/These.pdf — §I.3 and §II.3, board geometry, ribs, modal comparison and a 3-D elastodynamic reference.
- RT-425: https://hal.inria.fr/hal-00688679v2/file/RT-425.pdf — §2 and Figure 2, thickness maps.
- The donor reads 16 ribs into its mesh while the thesis describes 17; the donor explains that one is not placed. Rib angle is approximately 35.5° to the RT-425 frame x-axis, with 12–15 cm spacing; rib thickness is reported as 15–34 mm at the middle and 13–25 mm at the ends. Plate thickness is about 9 mm away from the rim, falling to about 7 mm near it. Main and bass bridge thickness profiles are also digitized from the figure.
- Some dimensions are explicitly identified by the donor as less certain (notably bridge width), and values read from figures are not equivalent to a complete manufacturer CAD dataset. These should be recorded with uncertainty and not silently promoted to exact dimensions.
- The donor reports 3.1% RMS frequency error over the first 20 modes against the thesis's 3-D model for a specified 9 mm plate / 25 mm ribs / 20 mm bridge comparison. This is a reported cross-model check, not an independent validation performed by Gameand.

This gives Gameand a traceable **reference test geometry** for an independent FEM prototype. It does not establish that Gameand should be permanently tuned to a Steinway D, nor that this geometry represents all grand pianos.
