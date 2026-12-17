# Soundboard regime redesign — 2026-12-17

**Status:** literature audit and implementation specification only. No physical source behavior changed in this record.

## 1. Current verified baseline

- PR #4 source head at the initial audit: `1db17c68752e62cc9df3d8b3473099b6162fd380`; subsequent source-test benchmark-label correction: `f40410189ea295aeadc6b2a725cec1aa292eadc2`. The latter changes diagnostic output only; it does not change production sound physics.
- Production still uses one generic orthotropic clamped-Ritz plate modal bank (up to 1,083 modes), eight bridge-force zones, and Rayleigh-style front-face radiation.
- Production course/board coupling remains staggered and sample-held. The synchronized 8-course/full-board fixed-point reference is test-only; it is not in the audio callback.
- All mechanical and signal state remains FP64. Do not reduce the active 1,083-mode count or configured course substeps to improve timing.

## 2. Cross-study modal evidence and limits of direct comparison

The Windows #662/#665 diagnostic reports the current generic clamped-Ritz low modes as:

| Mode index | Current generic model frequency (Hz) |
|---:|---:|
| 1 | 61.6369 |
| 2 | 112.228 |
| 3 | 119.313 |
| 4 | 169.904 |
| 5 | 188.477 |
| 6 | 206.240 |

Two experimental references now anchor the comparison, but they must **not** be treated as a single per-mode target set:

- **Suzuki (1986):** Steinway Model L soundboard with rim, without strings and cast-iron frame. First six reported resonances: 49.7, 76.5, 85.3, 116.1, 135.6, 161.1 Hz. The 85.3 Hz feature is rim-sensitive and changes/disappears under rim loading/damping; it is a coupled rim/soundboard phenomenon, not an independent free oscillator.
- **Corradi et al. (2017):** Fazioli F278 soundboard measured through manufacturing stages. At stage 3 (assembled on the frame), the first six measured modes are 43.1, 46.0, 60.8, 65.7, 75.7, 81.3 Hz. The same instrument's stage-2 first six are 11.9, 19.0, 28.2, 32.9, 47.9, 50.5 Hz. The large stage-dependent shift demonstrates why a generic clamped plate cannot be calibrated by copying another piano's frequencies.

These datasets concern different pianos, geometries, boundary states and modal shapes. The current model's frequencies are therefore a **structural-topology warning**, not a direct error vector against either study. A defensible fit requires same-instrument geometry and mode-shape/bridge-mobility data; frequency-only cross-piano fitting would be misleading.

**Engineering conclusion:** do not globally rescale plate rigidity/density to force these unrelated lists to coincide, and do not add an isolated 85.3 Hz oscillator. The next model must represent manufacturing-relevant board structure and rim/frame support, then be calibrated against a consistent instrument dataset. For a generic model without measured geometry, preserve the explicit provisional/un-calibrated classification.

## 3. Frequency-regime evidence

Boutillon & Ege (2013), DOI 10.1016/j.jsv.2013.03.015, describe two distinct structural regimes:

- Below approximately 1.1 kHz, the board behaves broadly like coupled sub-plates. Their reduced model separates the ribbed regions around the main bridge and, where applicable, cut-off corners.
- Above the transition, ribs constrain propagation; the local response is better represented by the three inter-rib structural waveguides surrounding the excitation point. Irregular rib spacing localizes high-frequency modes.

Suzuki (1986) separately reports very low radiation efficiency below 80 Hz, fairly efficient radiation over roughly 100 Hz–1 kHz, and very efficient radiation above approximately 1.4 kHz. Thus a frequency-independent modal radiation gain is not a defensible acoustic model.

Miranda Valiente, Squicciarini & Thompson (2024), DOI 10.1121/10.0025925, compare FE, five-mode, Kelvin–Voigt and rigid-board representations and find that board dynamics affect string decay, transmitted bridge force and radiating-surface vibration. The board cannot be treated as a post-string equalizer.

## 4. Required replacement architecture (design gate, not yet implemented)

### Low-frequency/global regime

1. Replace the single globally clamped rectangle with a reduced coupled-substructure model: bass-side and treble-side ribbed regions separated/connected through the main bridge, plus geometrically relevant cut-off regions.
2. Add dynamic rim/case generalized coordinates and couple them to the plate boundary through physically interpretable stiffness, mass and damping. The rim mode must emerge from the coupled eigenproblem; it must not be hard-coded as a free resonator.
3. Fit mode frequencies, mode shapes, modal masses/residues and damping jointly. A frequency-only fit is insufficient because bridge mobility depends on mode shape and modal residue.
4. Preserve a documented route for crown, ribs, bridges and string-downbearing prestress. Do not silently treat the bare board measured without strings/plate as a fully strung production piano.

### High-frequency/local regime

1. Implement the three neighboring inter-rib waveguides at each active bridge region, with anisotropic dispersion and measured/defensible rib spacing and wood parameters.
2. Build a power-consistent interface between global sub-plate coordinates and local waveguide states. The crossover must conserve energy and avoid double-counting the same structural field.
3. Retain the full 1,083-state FP64 modal representation during development. Any eventual change in basis must preserve equivalent full-band structural degrees of freedom and pass an explicit state/energy equivalence test; no silent truncation is allowed.
4. Recompute acoustic radiation from structural surface velocity with a frequency- and position-dependent radiation model. Validate low-frequency cancellation and the higher-frequency radiation transition independently.

## 5. Validation plan before production replacement

- **Low modes:** compare the first six measured frequencies and normalized mode-shape correlation; separately vary rim mass/damping and verify the rim-sensitive resonance shifts/suppresses while board-dominated modes respond differently.
- **Mobility:** compare complex bridge-point mobility (magnitude and phase) at bass and treble bridge positions, not only average modal density.
- **Regime transition:** compare local modal density and mobility at multiple positions through 0.5–3 kHz; require smooth crossover near the instrument-specific rib-controlled transition, not an arbitrary fixed EQ crossover.
- **Waveguide dispersion:** compare phase/group velocity and attenuation against orthotropic plate/rib dispersion; verify spatial localization and reciprocity.
- **Radiation:** measure or reproduce frequency-dependent radiation efficiency and directivity. Keep structural energy and radiated acoustic power as separate ledgers.
- **Numerics:** FP64 throughout; convergence in time step and spatial resolution; no unexplained energy generation; deterministic reference fixtures.
- **Performance:** profile sub-plate and waveguide components independently, then closed-loop MIDI rendering at 1/6/12 voices. Never extrapolate isolated component timings as end-to-end RTF.

## 6. Windows Actions #662 — exact diagnostic evidence

- Source commit: `1db17c68752e62cc9df3d8b3473099b6162fd380`.
- Windows x64/MSVC Standalone/VST3 build: completed successfully.
- CTest: 9/9 passed.
- A4 estimate: 441.785 Hz; periodicity: 0.998846.
- Actual JUCE one-note render: 292.620 ms for the diagnostic one-second render (RTF 0.292620).
- Actual JUCE twelve-note render: 941.501 ms (RTF 0.941501). This is near the real-time boundary and does not provide a robust CPU margin.
- Isolated component profile at 12 voices: course 1,135.59 ms and board 530.206 ms per 48,000 samples. These isolated timings are a separate profile test and must not be added or substituted for the closed-loop processBlock RTF.
- Eight-zone board-port projection profile: median 10.6775 microseconds/output sample; full board remains 1,083 modes.
- The test log reports C4456 local-variable shadow warnings in `CoupledPianoCourseTests.cpp`; they did not fail compilation. They are not the priority physics defect.
- Artifact: [Actions #662 ZIP](https://github.com/udjd2772/Gameand/actions/runs/49993814116/artifacts/17089305458), 71,580,980 bytes, SHA-256 `5615debeee5ec0a20511fe36eeea8a6c9fda4a5bca72546736f421c0e3609661`.
- Versioned diagnostic release: [candidate-build-662](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-662).

## 7. Windows Actions #665 and benchmark-provenance correction

- Windows x64/MSVC Standalone/VST3 build and CTest **9/9** passed for source head `794e0c6d028371952c0dd9572bb01fa815e0ec81` in [Actions #665](https://github.com/udjd2772/Gameand/actions/runs/49996187752); documentation policy [run 49996187760](https://github.com/udjd2772/Gameand/actions/runs/49996187760) passed.
- Actual JUCE processBlock diagnostics: one-note RTF 0.234183; six-note 0.592744; twelve-note 0.811064. A4 estimate 441.785 Hz, periodicity 0.998846. 12-note peak 0.389043, RMS 0.0634513.
- Separate 12-voice component profile: course 899.909 ms, board 582.145 ms per 48,000 samples; 8-zone projection median 9.7679 microseconds/output sample. These are isolated component timings, not end-to-end RTF.
- Artifact: [Actions #665 ZIP](https://github.com/udjd2772/Gameand/actions/runs/49996187752/artifacts/17090250539), 71,580,961 bytes, SHA-256 `25a642605971a0283058fa9784532f63e825da8bce6af03a9e9997bcf7adf785`; release [candidate-build-665](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-665).
- A subsequent test-only source commit `f40410189ea295aeadc6b2a725cec1aa292eadc2` separates the Suzuki Model L and Corradi Fazioli F278 stage-specific reference lists in test output. It is not included in #665 and requires a new Windows build/test run. It does not modify production sound physics.

## 8. Explicit non-claims

This run does not establish a realistic piano timbre, measured soundboard calibration, full-system course/board energy conservation, or user listening acceptance. The current production coupling remains sample-held. The 8-course synchronized fixed-point test proves the narrower tested port-work closure only; it still holds bridge displacement over the sample and does not close the complete interface-spring/global energy ledger.

## References

1. H. Suzuki, “Vibration and sound radiation of a piano soundboard,” *J. Acoust. Soc. Am.* 80(6), 1573–1582 (1986), DOI [10.1121/1.394321](https://doi.org/10.1121/1.394321). Public author-hosted PDF: https://suzukihideo.cool.coocan.jp/suzuki_image/1986.12_Vibration%20and%20sound%20radiation%20of%20a%20piano%20soundboard.pdf
2. X. Boutillon and K. Ege, “Vibroacoustics of the piano soundboard: Reduced models, mobility synthesis, and acoustical radiation regime,” *J. Sound Vib.* (2013), DOI [10.1016/j.jsv.2013.03.015](https://doi.org/10.1016/j.jsv.2013.03.015).
3. P. Miranda Valiente, G. Squicciarini and D. J. Thompson, “Influence of soundboard modelling approaches on piano string vibration,” *J. Acoust. Soc. Am.* 155(5), 3213–3232 (2024), DOI [10.1121/10.0025925](https://doi.org/10.1121/10.0025925).
