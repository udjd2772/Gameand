# Piano string-scale data and calibration sources

Status: research inputs, not yet a calibrated Gameand scale. No per-key values in this document are to be treated as measured instrument data.

## Why the current MIDI-derived parameter calculation is invalid

The active processor currently chooses a speaking length from a hand-written MIDI-note exponential, fixes tension at 700 N, and solves linear density backward so that the first stiff-string mode lands exactly on the MIDI equal-tempered frequency. This reverses the piano-design problem: in a real scale, speaking length, core/winding geometry, material density, and tension are design inputs; the modal frequencies and inharmonicity are outputs. The equal-tempered pitch is a tuning target, not a license to invent the physical parameters.

## Sources to use

1. A. Stulov, “Physical modelling of the piano string scale,” *Applied Acoustics* 69 (2008), 977–984. DOI: 10.1016/j.apacoust.2007.07.008. The paper describes a scale as a note-by-note collection of string lengths, diameters, bass winding dimensions, strike positions and tensions; it also treats one-, two- and three-string courses and discusses optimizing tension, linear density and strike position. The article's Estonia-Minion example is instrument-specific and must not be relabelled as a generic concert-grand scale.
   - Publisher page: https://www.sciencedirect.com/science/article/pii/S0003682X07001235
   - Author-hosted paper: https://www.ioc.ee/~stulov/Engart.pdf

2. H. A. Conklin, “Piano design factors,” Acoustics of the Piano lecture material. Explains why tension is calculated from scale geometry and string gauge, and why wrapped-string construction needs a winding/core correction rather than treating the whole outside diameter as solid steel.
   - https://www.speech.kth.se/music/5_lectures/conklin/strings.html

3. “Hitting strings: the piano and its relatives,” Euphonics. Provides an instrument-specific measured/derived example of string speaking lengths, string construction groups, masses and resulting tensions. Useful as a cross-check, but its particular instrument's scale must remain labelled as that instrument's dataset.
   - https://euphonics.org/11-2-hitting-strings-the-piano-and-its-relatives/

4. “Acoustic Decaphonic Piano: Calculating Safe Retunings from 12-TET to 10-TET and Beyond,” *Archives of Acoustics* 50 (2025). Summarizes plain-wire and overspun-string mass/tension relations and material densities. Use for equation and unit cross-checks, not as a substitute for a target piano's measured scale.
   - https://journals.pan.pl/Content/136217/aoa.2025.154818.pdf

## Data schema required before implementing a real 88-key scale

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

Until a named piano scale with traceable numeric data is imported, the active engine must be described as a research prototype and must not claim calibrated grand-piano timbre.
