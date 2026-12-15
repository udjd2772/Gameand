# Real-time modal piano architecture research — 2026-12-16

## Scope and licensing

A recent open-source physically modelled piano, `mgth/unsampled-piano`, was examined as an independent engineering reference. Its repository declares GPLv3. No source code has been copied into Gameand, and it must not be added as a dependency without an explicit license decision. The notes below summarize its published equations, documented calibration method, and measurable design lessons; Gameand must implement its own code and tests.

Repository: https://github.com/mgth/unsampled-piano

This reference is useful because it documents an end-to-end modal piano architecture, including hammer contact, unison coupling, bridge mobility, soundboard modal synthesis, radiation, microphones, CPU measurements, and reference comparisons. It is not proof that the same parameters fit every piano, and its own documentation records unresolved spectral and decay errors.

## Architecture lessons

### 1. String and hammer

- Represent each string by a modal bank with stiff-string dispersion, per-mode losses, strike-position weighting, and finite hammer-width spatial averaging.
- Use a single hammer for the course, with a separate contact law against each string it actually strikes.
- Stulov's felt law is history-dependent: a purely conservative power law is not a sufficient final hammer model.
- Energy-quadratised explicit contact schemes (Ducceschi et al. 2021; van Walstijn et al. 2023) provide a route to a fixed-cost, non-iterative solver with a discrete energy argument.
- Contact oversampling should be local to the short hammer-contact interval. The reference uses note-dependent contact oversampling and reports a convergence test against a 16x finer integration.

Primary methods:
- Ducceschi et al. (2021), linearly implicit schemes for piano hammer-string interaction.
- van Walstijn, Bhanuprakash and Chatziioannou (2023), explicit energy-quadratised modal hammer-string contact.

### 2. Unison strings and bridge

The reference uses Weinreich's coupled-oscillator interpretation. For each partial, the 2 or 3 strings and their vertical/horizontal polarizations form a small complex system. The shared bridge mobility enters the coupling coefficient:

`ε_V(f) = (T/L) Y_bridge(f)`

The real part controls energy transfer/loss through the bridge; the imaginary part changes the coupled partial frequencies. In-phase motion produces the prompt decay; weakly bridge-coupled out-of-phase modes produce the aftersound and beating.

A useful calibration method separates intrinsic string loss from bridge loss using high-resolution decomposition of measured partial decays:

`Δσ(f) = σ_prompt(f) − σ_aftersound(f)`

For a known string count and scale, the conductance follows from the bridge-coupling relation. This turns the prompt/aftersound difference into a measured constraint on bridge conductance rather than an arbitrary damping knob. It requires high-resolution component fitting (e.g. ESPRIT); a normal FFT peak tracker is not sufficient when the unison components are only fractions of a hertz or a few cents apart.

### 3. Soundboard as a high-order modal mobility model

The reference's real-time board is not a 12-mode homogeneous plate. It is an orthotropic clamped plate approximation with:
- approximate dimensions 1.7 × 1.3 m;
- surface mass around 7 kg/m²;
- orthotropic bending stiffnesses around 3825 and 1700 N·m;
- loss factor around 2%;
- a clamped-edge frequency approximation and mass-normalised spatial mode shapes;
- 1083 retained modes below 20 kHz;
- first mode near 61 Hz and mean mobility near 9.4×10⁻⁴ s/kg.

Its mean mobility is of the same order as the approximately 1.3×10⁻³ s/kg measured by Ege and colleagues. The modal density and mobility magnitude are separate constraints: one controls the spacing of modes; the other controls their average response. A single global gain cannot replace either.

For a bridge point `(x,y)`, the plate's driving-point mobility is formed by summing modal contributions:

`Y(x,y,ω) = Σ_n [iω Φ_n(x,y)^2 / (ω_n^2 − ω^2 + iη_n ω_n ω)]`

This mobility is used by the string coupling model. It must be evaluated at the real bridge point for the note, not at one arbitrary shared point.

### 4. Radiation and microphones

The reference computes a Rayleigh-integral transfer from each board mode to each microphone. It includes the antiphase rear face and a spatially separated image, so low-frequency front/back cancellation is represented. The transfer is precomputed; the audio thread only runs modal recurrences and applies their output weights.

This is the critical distinction between bridge-force output and piano sound: string partials do not radiate like an isolated string in free air. The board filters them through a spatially dependent, frequency-dependent mobility and radiation transfer. A far-field monopole using only total board area is not sufficient.

The reference groups notes into bridge zones for efficient multi-input board rendering, while preserving more exact drive locations for selected low modes. It uses a shared board state, stereo microphone outputs, and SIMD modal banks. Its documentation reports about 1083 board modes and 16 bridge zones; this is a useful performance target, not a requirement to copy its implementation.

## Independent measured references found

### Plath 2019 concert-piano playing dataset

Niko Plath, “Influence of Playing on the Tonal Characteristics of a Concert Piano — Dataset,” Zenodo DOI 10.5281/zenodo.3271370.

Dataset page: https://zenodo.org/records/3271370

- License: CC BY 4.0.
- One concert piano measured before and after one year of use.
- 88 keys, multiple takes per key.
- 50 kHz time series include key/keybed impact force (N), bridge/hitch-pin acceleration (m/s²), and stereo dummy-head microphone pressure (Pa) at the player's position.
- Archive size: about 4.6 GB.

This is an unusually valuable independent validation target because force, bridge motion, and acoustic pressure are measured together. It must be used as a reference/measurement dataset only; it is not a sound source for Gameand. The archive is large, so development should select a small reproducible subset (for example, A0, C4, A4, C8 at representative dynamics) rather than blindly downloading all files. Preserve the note, take, recording stage, calibration units, and license attribution for every selected record.

### Bader and Plath 2022 soundboard study

R. Bader and N. Plath, “Impact of Damping on Oscillation Patterns on the Plain Piano Soundboard,” *Acoustics* 4(4), 1013–1027 (2022), DOI 10.3390/acoustics4040062.

Article: https://www.mdpi.com/2624-599X/4/4/62

The study combines a two-dimensional FDTD plate model with measurements from a grand piano soundboard at different production stages. The raw-board model uses a non-square, irregular outline, anisotropic spruce stiffness (reported values approximately 13.85 GPa and 2.31 GPa), density about 425 kg/m³, and a fine spatial grid. Measurements use 14 bridge excitation points and a 1289-position microphone array with 40 mm spacing. The finished board is glued to the rim, changing its boundary condition from approximately simply supported to clamped. The reported mean T60 changes from about 0.3 s for the raw board to about 0.6 s for the finished board.

The paper also explains that the board is driven by the string at the string's partial frequencies; its own eigenfrequencies shape the response but are not the frequencies heard as the played note. Therefore, the board model must preserve the string's forced partials while filtering their amplitude and decay. Rendering only the board's own modal frequencies would sound like a struck plate, not a piano.

### Steinway D physical scale data

Chabassier and Duruflé, *Physical parameters for piano modeling*, INRIA RT-425 (2012), provides a key-by-key physical scale for the IRCAM Steinway D: speaking lengths, fitted string diameters/densities/tensions, hammer parameters, strike positions, bridge points, and soundboard material/thickness information.

Reference PDF: https://hal.inria.fr/hal-00688679v2/file/RT-425.pdf

These values are a substantially better physical baseline than one generic string length/tension for the whole keyboard. The source explicitly distinguishes measured speaking lengths from parameters fitted to reproduce smooth inharmonicity, and proposed hammer laws from direct measurements. Those distinctions must be retained in Gameand's provenance and parameter metadata.

## Validation strategy derived from the research

1. Keep the active engine disabled from any new mechanics prototype until the latter has independent pitch, energy, and convergence checks.
2. Calibrate the string scale note-by-note against a named piano dataset, with separate labels for measured and fitted parameters.
3. Fit hammer contact to force/compression or force/time data and validate contact duration, peak force, energy balance, and velocity-dependent attack brightness.
4. Fit bridge conductance from prompt/aftersound component decay and validate coupled unison splitting and decay at multiple notes.
5. Fit soundboard modal density, mean mobility, and spatial drive-point response separately.
6. Derive microphone pressure from the spatial radiation transfer, including both faces, rather than a global output gain.
7. Compare rendered pressure and bridge acceleration against the Plath dataset using identical note windows, sample-rate conversion, and calibrated units.
8. Report objective spectral/decay/level errors and CPU cost. Listening approval remains a separate final gate.

The unsampled-piano reference itself documents unresolved errors: partial-profile deviations, a treble excess above 3 kHz, and imperfect prompt/aftersound decay fit. Gameand must not treat its parameter values as a magic preset or claim that following this architecture alone guarantees a successful piano.
