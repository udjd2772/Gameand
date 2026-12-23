# Piano string-scale data and calibration sources

Status: research inputs, not yet a calibrated Gameand scale. No per-key values in this document are to be treated as measured instrument data.

## Active implementation: published instrument-specific scale

The active processor now reads all 88 notes from `source/physics/PianoScale.cpp`. It no longer invents speaking length and linear density by back-solving from MIDI pitch. The table is the Estonia-Minion grand piano mensura published by Kokla and Stulov, with per-note frequency, speaking length, hammer distance, per-string tension, course count, linear density and steel core diameter. It is a calculated design scale for that 163 cm instrument, not a generic modern concert-grand specification.

MIDI 21–108 map directly to table rows 1–88. The documented course transitions are retained: notes 1–10 are single-string, 11–29 are two-string, and 30–88 are three-string courses. The processor runs one independent physical string solver per member of the course. The source table contains no measured per-string tuning offsets; the processor applies a separate register-dependent synthetic profile through `PianoUnisonTuning`. That profile is a tuning prior, not a measurement of a named target instrument.

The solver's bending rigidity is currently estimated from the steel core diameter alone using a steel Young's modulus assumption. This is not a complete composite model for overspun bass strings; helical copper winding mass is represented by the published linear density, but its effective bending stiffness and winding contact mechanics are not. Hammer mass/felt parameters and damping remain provisional pending instrument-specific measurements.


## Pitch-constrained effective tension in the active renderer

The published table's nominal tension and its declared equal-tempered note frequency are not exactly self-consistent under the active stiff-string dispersion equation. For example, the A4 row (399.3 mm, 5.5 g/m, 687.7 N, 0.950 mm steel core) predicts approximately 442.78 Hz when its listed tension is used directly, although the row's declared frequency is 440 Hz.

The active renderer now derives an **effective model tension** from the declared frequency, speaking length, linear density and the same steel-core bending rigidity used by the solver:

`T_eff = μ ω₁² / k₁² − EI k₁²`, with `k₁ = π/L` and `ω₁ = 2πf₁`.

The original table tension remains unchanged as source provenance. The derived tension is a model calibration parameter, not a claim that the original instrument's measured static tension was different. Across all 88 entries, the current effective values remain within 3% of the published nominal tensions. Regression tests check positivity, the 3% bound, and exact continuum fundamental reconstruction; the Windows A4 integration test additionally measures the rendered bridge-force periodicity against 440 Hz.

This correction fixes the nominal pitch constraint only. FDTD grid dispersion, wound-string composite stiffness, instrument-specific unison tuning, and measured partial inharmonicity still require separate validation.

## Sources to use

1. A. Stulov, “Physical modelling of the piano string scale,” *Applied Acoustics* 69 (2008), 977–984. DOI: 10.1016/j.apacoust.2007.07.008. The paper describes a scale as a note-by-note collection of string lengths, diameters, bass winding dimensions, strike positions and tensions; it also treats one-, two- and three-string courses and discusses optimizing tension, linear density and strike position. The article's Estonia-Minion example is instrument-specific and must not be relabelled as a generic concert-grand scale.
   - Publisher page: https://www.sciencedirect.com/science/article/pii/S0003682X07001235
   - Author-hosted paper: https://www.ioc.ee/~stulov/Engart.pdf
   - Estonia-Minion mensura table (all 88 notes): https://www.ioc.ee/~stulov/klaver1.pdf (see the table headed “Mensure of the Estonia-Minion piano”, pages 14–17).

2. H. A. Conklin, “Piano design factors,” Acoustics of the Piano lecture material. Explains why tension is calculated from scale geometry and string gauge, and why wrapped-string construction needs a winding/core correction rather than treating the whole outside diameter as solid steel.
   - https://www.speech.kth.se/music/5_lectures/conklin/strings.html

3. “Hitting strings: the piano and its relatives,” Euphonics. Provides an instrument-specific measured/derived example of string speaking lengths, string construction groups, masses and resulting tensions. Useful as a cross-check, but its particular instrument's scale must remain labelled as that instrument's dataset.
   - https://euphonics.org/11-2-hitting-strings-the-piano-and-its-relatives/

4. “Acoustic Decaphonic Piano: Calculating Safe Retunings from 12-TET to 10-TET and Beyond,” *Archives of Acoustics* 50 (2025). Summarizes plain-wire and overspun-string mass/tension relations and material densities. Use for equation and unit cross-checks, not as a substitute for a target piano's measured scale.
   - https://journals.pan.pl/Content/136217/aoa.2025.154818.pdf

## Remaining calibration data required for a production piano model

Each individual speaking string needs at least:

- MIDI key and course/string index;
- speaking length (m);
- core wire diameter (m), and winding wire diameter / winding geometry for overspun strings;
- core and winding material density (kg/m³);
- measured or manufacturer-specified tension (N), with provenance and uncertainty;
- Young's modulus (Pa) and effective bending rigidity (N·m²), or enough construction data to derive them;
- hammer strike position as a fraction of speaking length;
- bridge assignment and course string count.

Derived fields should include linear density, stiff-string inharmonicity coefficient, predicted partial frequencies, and predicted tension stress. Keep measured, manufacturer-specified, and derived values distinguished in the file format. Do not silently fill missing values with a MIDI-frequency back-solve.

## Validation gates

- Recompute linear density independently from the wire construction, including the core and helical winding mass per unit length.
- Check tension against the manufacturer's allowable stress for the core wire.
- Calculate modal partials from measured length, tension, linear density and bending stiffness; compare inharmonicity against measured partials where available.
- Check scale continuity and bridge-transition discontinuities rather than smoothing them away.
- Preserve per-note course counts (bass unichord/bichord and treble trichord where applicable).
- Record provenance and uncertainty for every measured or sourced value.

The named Estonia-Minion scale is now imported, so the previous MIDI-derived pseudo-scale has been removed. The engine remains a research prototype, not a calibrated reproduction: core-only bending rigidity, synthetic rather than measured unison offsets, provisional hammer parameters, and generic soundboard/radiation material and geometry remain major acoustic limitations.
