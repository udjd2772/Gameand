# Soundboard measurement audit — 2026-12-16

## Primary experimental reference

Hideo Suzuki, “Vibration and sound radiation of a piano soundboard,” *Journal of the Acoustical Society of America*, 80(6), December 1986, pp. 1573–1582.

PDF: https://suzukihideo.cool.coocan.jp/suzuki_image/1986.12_Vibration%20and%20sound%20radiation%20of%20a%20piano%20soundboard.pdf

The experiment examined a Steinway Model L (6-ft) grand soundboard with rim and brace, but without strings and cast-iron plate. It measured acceleration and pressure transfer functions at multiple surface points, extracted modal frequencies/damping, and evaluated surface intensity, radiated power, radiation efficiency, and normalized radiation resistance.

Reported low-order board resonances:
- 49.7 Hz: first (0,0) mode;
- 76.5 Hz: first length-direction breakup mode;
- 85.3 Hz: mode strongly associated with a rim resonance (it disappeared when the rim was damped);
- 116.1 Hz: first width-direction breakup mode;
- 135.6 Hz: another length-direction pattern;
- 161.1 Hz: (1,1) mode.

The paper reports loss factors around 0.064 for the first mode and approximately 0.02–0.03 for higher modes. It reports that radiation is very inefficient below roughly 80–90 Hz, fairly efficient from about 100 Hz to 1 kHz, and very efficient above about 1.4 kHz. In the 100–600 Hz range, the measured radiation efficiency varies substantially with driving point and measurement area (roughly 0.1–0.4 for the full top-surface measurement and 0.05–0.2 for the partial-area measurement). The normalized radiation resistance rises through roughly 1–1.4 kHz and approaches 1 above about 1.4 kHz in the reported setup.

This is not a universal piano transfer function. The test board, rim, brace, measurement area, excitation point, and incomplete assembly all matter. The measured data should constrain model structure and plausible ranges, not be transplanted as a universal soundboard preset.

## Audit of the current Gameand 12-mode plate

The current Soundboard implementation uses a simply-supported isotropic rectangular plate with provisional dimensions 1.65 m × 1.05 m, thickness 10 mm, Young's modulus 12 GPa, density 450 kg/m³, and a single rib-stiffness multiplier. Its twelve retained mode frequencies, calculated from those code parameters, are approximately:

| Mode shape index | Current model (Hz) | Suzuki measurement (Hz) | Relative difference |
|---|---:|---:|---:|
| 1 | 46.2 | 49.7 | -7.0% |
| 2 | 86.2 | 76.5 | +12.7% |
| 3 | 144.9 | 85.3 | +69.9% |
| 4 | 152.8 | 116.1 | +31.6% |
| 5 | 184.9 | 135.6 | +36.4% |
| 6 | 309.5 | 161.1 | +92.1% |

This comparison is a model-structure warning, not a direct validation test: the current rectangle's boundary conditions and mode ordering are not the measured Steinway board's geometry and mode shapes. It nevertheless demonstrates that the current generic plate constants do not reproduce even the reported low-order modal sequence. A scalar gain or a global frequency multiplier cannot repair the differing modal spacings and the missing rim-related mode.

The current implementation also retains only twelve modes, with its highest mode near 540 Hz. It therefore has no explicit soundboard degrees of freedom across most of the piano's upper partial range. Its far-field output uses only the spatial integral of each simply-supported mode as a monopole term. That approximation omits measured frequency-dependent radiation efficiency, the complex surface-intensity patterns, dipole cancellation between the two board faces, modal directivity, lid/rim scattering, and the bridge-position dependence documented in the experiment.

## Consequences for the redesign

1. Do not increase output gain to compensate for missing radiating modes.
2. Replace the twelve-mode isotropic plate with a reduced-order model whose frequencies, damping, mode shapes, and bridge-point residues are fitted to a named measured board dataset.
3. Preserve spatial bridge drive points; a single averaged force cannot reproduce the measured dependence on where the string drives the board.
4. Include a radiation transfer for each retained mode that is consistent with its spatial shape and the measurement direction. Do not assign a universal radiation-efficiency scalar.
5. Use the published low-order measurements as a regression target only after the corresponding geometry and boundary conditions are represented.
6. Obtain or digitize higher-frequency mobility/radiation data before claiming full-band acoustic calibration. Any digitized values must retain source figure, measurement type, frequency range, and uncertainty.
7. Keep the current board output marked provisional and keep all listening builds rejected until an independent reference comparison and user listening approval.

## Related primary references

- Chaigne, Cotté and Viggiano (2013), “Dynamical properties of piano soundboards,” JASA 133, 2456–2466, DOI 10.1121/1.4794387. Rib spacing and bridge spatial filtering localize board motion and alter radiated directivity.
- Plath, Pfeifle, Koehn and Bader (2017), “Radiation Characteristics of Grand Piano Soundboards in Different Stages of Production,” ISMA 2017. Reports near-field microphone-array measurements across the soundboard and excitation at multiple bridge termination positions.
- Chabassier, Chaigne and Joly (2014), “Time domain simulation of a piano. Part 1: model description,” ESAIM M2AN 48, 1241–1278, DOI 10.1051/m2an/2013136. Uses a heterogeneous, orthotropic Reissner–Mindlin board coupled to strings and the acoustic field.


## 2026-12-16 correction: one consistent clamped Ritz basis

The 1,083-mode redesign initially used half-integer wavenumbers to estimate clamped-edge frequencies, but integer-index sine functions for bridge drive, mobility, and radiation. Those were not the same spatial eigenfunctions, so the computed modal frequencies, residues, and radiation weights were internally inconsistent.

The development branch `physics/clamped-mode-shape-consistency` replaces that mixture with a separable clamped-clamped Euler–Bernoulli beam basis used as a Ritz basis for the orthotropic plate. The same peak-normalized shape function is now used for:
- bridge-zone force interpolation;
- modal mass integration;
- the Rayleigh radiation surface integral;
- driving-point mobility;
- explicit boundary-shape regression tests.

The modal mass is computed from the surface integral of the squared spatial shape instead of assuming a constant one-quarter-area mass for every mode. The frequency estimate now uses the same numerically solved clamped-beam roots as the spatial basis, rather than a separate half-integer wavenumber approximation.

This is a consistency correction, **not acoustic calibration**. The separable beam-product basis is still a reduced Ritz approximation to an orthotropic plate, not a measured Steinway/Estonia board mode set. It does not yet represent the real rim, ribs, bridge impedance, or board feedback into the strings. The next validation must compare modal frequencies, driving-point mobility, mode shapes, and radiated pressure against the Suzuki and Plath measurement data before the model can be accepted.


### Adaptive radiation integration resolution

The Rayleigh surface integral no longer uses one fixed 114 × 87 midpoint grid for every mode. Each retained mode now receives at least eight spatial integration intervals per half-wave in each board direction, while preserving the 15 mm base grid for low modes. This avoids under-resolving the high-order modes that were previously represented by only a few samples per half-wave. The integration vectors are reused during preparation; no allocation is added to the audio render callback.

This is a numerical quadrature correction, not a substitute for the missing ribbed-board/bridge geometry or measured radiation validation. Preparation cost must be profiled on Windows after the adaptive integration change.


## Front-side Rayleigh radiation boundary condition — 2026-12-16

The production receiver coordinate is in the front half-space above the soundboard. The previous implementation nevertheless subtracted a second, delayed, antiphase source with an invented rear-face depth (0.60 m) and amplitude (0.60). That construction is not the baffled-plate Rayleigh integral for a receiver in the front half-space: it mixes a rear-side contribution into a front-side transfer without modeling the case, enclosure, edge diffraction or the rear acoustic domain. It can create artificial cancellation and an arbitrary level reduction.

The mode-to-microphone coefficient now uses the front-face integral only:

p(r,ω) = i ρ₀ ω / (2π) ∫_S φₙ(x,y) exp(-ik|r-r'|) / |r-r'| dS.

The exact source-to-receiver distance and phase are retained at each quadrature point. A separate test independently reconstructs the complex first-mode coefficient using the public mode-shape function and the same documented quadrature grid, then verifies the prepared transfer to 1e-9 relative error. The test does not infer correctness from output loudness.

Research context: Chaigne, Cotté & Viggiano (2013) compare soundboard velocity fields and radiated pressure; Plath et al. (ISMA 2017) use microphone-array radiation measurements and excitation at 15 bridge termination positions. These sources motivate spatially resolved radiation, but do not provide a directly downloadable numerical dataset for this particular model. The current clamped Ritz board and baffled front-face approximation remain uncalibrated; rear radiation, rim/case scattering and room response are not modeled.

References: https://doi.org/10.1121/1.4794387 ; https://isma2017.cirmmt.mcgill.ca/proceedings/ISMA2017_Proceedings.pdf#page=49


## Candidate #246 regression correction

The first Windows run after the baffled-front-face change compiled successfully but failed the new complex-transfer regression. Inspection of the exact convention in the production source showed that the test oracle had incorrectly negated the real component: `i K (cos(kr) - i sin(kr)) = K sin(kr) + i K cos(kr)`. The expected real term was corrected to positive `K sin(kr)`. This was a test expectation defect; it did not require changing the production Rayleigh transfer. The MIDI integration diagnostic label was also updated to remove the obsolete 'two-face' wording. The corrected oracle awaits the next Windows run.


## Suzuki 1986 measured modal/radiation reference — 2026-12-16

Primary reference: Hideo Suzuki, “Vibration and sound radiation of a piano soundboard,” *JASA* 80(6), 1573–1582 (1986), DOI 10.1121/1.394321. The test article was a Steinway Model L soundboard with rim and brace but without cast-iron plate or strings. Table I (p. 1575) gives 150-point meshes for 10–210 Hz and 200–600 Hz, and 193-point meshes for 600 Hz–2.2 kHz and 2.2–5.4 kHz. Six measured low resonances are 49.7, 76.5, 85.3, 116.1, 135.6 and 161.1 Hz. The 85.3 Hz mode is rim-associated and disappears when the rim is loaded. The first-mode loss factor is 0.064 and higher modes are 0.02–0.03 (p. 1576). Radiation efficiency is very low below 80 Hz, variable below about 1.2 kHz, and high above 1.4 kHz; normalized radiation resistance approaches unity above 1.4 kHz (pp. 1578–1580).

The current generic clamped Ritz model's first six frequencies are approximately 61.64, 112.23, 119.31, 169.90, 188.48 and 206.24 Hz. This is not a one-to-one mode comparison because the current board lacks rim resonance and uses different geometry/boundary conditions. It is nevertheless not calibrated to Suzuki's data. Candidate #254 applies the measured loss-factor range as a provisional damping prior; it does not add a rim DOF or calibrated radiation efficiency.

## Boutillon & Ege high-frequency waveguide constraints — 2026-12-16

Boutillon & Ege (2013), JSV 332, 4261–4279, DOI 10.1016/j.jsv.2013.03.015, Section 3.1, Eqs. (13)–(18), models inter-rib bending waves; Section 3.2, Fig. 5 and Eq. (20), couples three adjacent guides. Section 3.3 identifies a transition zone around 1.0–1.5 kHz. The production model still uses a global plate Ritz basis above this range. A single-guide-only implementation would be incomplete; actual varying rib geometry, bridge loading and radiation terms are required before a production replacement.
