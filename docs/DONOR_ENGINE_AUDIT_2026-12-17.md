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
