# Production bridge-port and soundboard regime audit — 2026-12-16

## Scope and verdict

This audit examines the actual production MIDI path after Windows candidate #359. It is a source-level architecture audit, not a claim that the instrument sounds or behaves like a calibrated piano.

The source now has a substantial structural model, but its bridge feedback and high-frequency soundboard regime are still provisional. The correct next task is not another arbitrary gain, damping or modal-count adjustment. It is to validate the actual energy exchange at the production bridge port, then replace the global high-frequency plate approximation with a regime-appropriate local waveguide model.

## 1. What the current source actually computes

### Soundboard forward/radiation path

- `Soundboard::render()` advances every active global clamped-Ritz mode. At 48 kHz the configured generic board has 1,083 modes below 20 kHz.
- Each mode receives the sum of active spatial bridge-zone forces and contributes to the complex Rayleigh radiation output.
- The model parameters are generic starting values: board dimensions 1.70 × 1.30 m, areal mass 7 kg/m², and orthotropic rigidities 3,825 and 1,700 N·m. They are not fitted to a named piano.

### Soundboard feedback path

- The same renderer accumulates bridge-zone displacement and velocity only for `i < bridgePortModeCount`, where `bridgePortModeCount = 64`.
- The 64-mode boundary is frequency sorted. Re-evaluating the source's clamped-beam roots and orthotropic frequency equation gives 1,433.606735 Hz for mode 64 and 1,439.977896 Hz for mode 65.
- Therefore, modes 65–1083 contribute to radiation but do not contribute to the displacement/velocity fed back to the course bridge. The 64-mode port is a low-frequency reduced port, not the full mobility of the 1,083-mode board.

### Production string/bridge/board connection

- Each MIDI voice owns a separate `CoupledPianoCourse`, including its own course bridge mass, stiffness and damping.
- The per-note bridge coordinate is connected to the shared board point through a provisional contact spring/dashpot: 480,000 N/m and 2.5 N·s/m.
- The processor supplies the shared board point displacement and velocity once per output sample. The course holds those values while it performs its internal integration substeps.
- The course reaction force is then queued as a spatial force on the shared board; the board advances once after the voices have been evaluated. Thus the feedback loop is reciprocal in sign and force routing, but delayed by one output sample and held across the course substeps. It is not a monolithic simultaneous solve.
- The course has one bridge coordinate per note; the soundboard is shared. This is a reduced approximation to the real distributed bridge, not a continuous shared bridge structure.

## 2. Why the current high-frequency board model is structurally incomplete

Boutillon & Ege (2013) distinguish two regimes:

- Below approximately 1.1 kHz, the soundboard response can be represented by coupled global sub-plates; the modal shapes are spatially extended.
- Above the limiting frequency, ribs confine propagation and response becomes localized in inter-rib structural waveguides.
- The transition occupies roughly 1–1.5 kHz.
- For a local excitation/observation point in the high-frequency regime, the reduced model uses the three adjacent waveguides. The local impedance is the sum of their impedances, (Z_Q=Z_{i-1}+Z_i+Z_{i+1}). The neighboring guide lengths differ, so multiplying one guide's modal density by three is not equivalent.

The current 64-mode feedback boundary at 1.434 kHz falls inside the reported transition band. More importantly, the 1,083-mode global clamped-Ritz plate basis continues to 20 kHz for radiation. Its high-frequency mode shapes therefore assume a global plate regime where the cited measurements and reduced theory instead indicate localization. Increasing the mode count or changing gain cannot repair that structural mismatch.

The model also lacks the real grand-piano outline, main/bass bridge geometry, rib spacing and height variation, cut-off bars/corners, bridge bending/torsion and named-board modal residues. The current radiation integral is a useful numerical framework, but it is not a calibrated high-frequency radiation model for a ribbed piano board.

## 3. What the current tests establish—and do not establish

Windows candidate #359 passed compilation and all eight CTest suites. The actual processor MIDI test measured A4 periodicity and short-run CPU cost. The soundboard test checks finite modal output, generic modal coverage, a positive-conductance frequency-domain mobility result, and a pressure floor.

These tests do not yet establish:
- production external-port passivity or a closed course+board energy balance;
- agreement between time-domain port response and frequency-domain mobility;
- correct transition behavior through 1–1.5 kHz;
- correct local high-frequency mobility or radiation;
- measured soundboard pressure, SPL, timbre or decay;
- recognizable acoustic-piano sound.

The existing `mobilityAt()` function is not used by the production renderer to generate the sample-held bridge feedback port. Its non-negative conductance test is not a substitute for testing the actual coupled audio path.

## 4. Required implementation sequence

1. Add an isolated production-port energy regression. Track course mechanical energy, board modal energy, coupling spring energy, damping work and interface power. Check the energy residual for lossless and damped cases.
2. Run the same regression at successively refined course substeps and compare bridge velocity, board point velocity and exchanged work. The current zero-order-held board state must be measured for its numerical error before changing it.
3. Replace the arbitrary per-note bridge spring/dashpot only after a documented bridge/board mobility or a defensible passive reduced bridge model is available. Preserve force sign, phase, and positive-real behavior.
4. Split the soundboard model into a low-frequency sub-plate model, a controlled 1–1.5 kHz transition, and a local three-adjacent-waveguide high-frequency model.
5. Derive radiation from the corresponding structural velocity field. Do not project localized high-frequency waveguide motion onto the old global plate modes without a justified mapping.
6. Validate modal frequencies, local driving-point mobility, radiation efficiency/directivity, decay, and pressure against independent measurements. Keep all interim builds marked not approved until user listening acceptance.

## 5. Sources and traceability

- X. Boutillon and K. Ege, “Vibroacoustics of the piano soundboard: Reduced models, mobility synthesis, and acoustical radiation regime,” *Journal of Sound and Vibration* 332 (2013), 4261–4279, DOI 10.1016/j.jsv.2013.03.015. Full paper: https://ppi-lms.polytechnique.fr/xavier.boutillon/Annexes/Boutillon2013.pdf. Relevant discussion: low-frequency sub-plate model, Section 3 high-frequency coupled waveguides, Equation (20), and Section 3.3 transition.
- A. Chaigne, B. Cotté and R. Viggiano, “Dynamical properties of piano soundboards,” *JASA* 133 (2013), 2456–2466, DOI 10.1121/1.4794387. https://pubmed.ncbi.nlm.nih.gov/23556610/
- P. Miranda Valiente, G. Squicciarini and D. J. Thompson, “Influence of soundboard modelling approaches on piano string vibration,” *JASA* 155 (2024), 3213–3232, DOI 10.1121/10.0025925. https://pubmed.ncbi.nlm.nih.gov/38742965/

All parameter values described above as provisional remain provisional. This audit does not authorize tuning them by ear or claiming acoustic validity.


## External production-port energy-ledger correction — Windows candidate #362 pending

Source commits:
- `da30de867630692ee4258a27cf3d1c9b42310a66`: `CoupledPianoCourse::storedEnergyJoules()` now includes the recoverable interface-spring potential when the course uses the production external shared-board port and has no private board modal bank.
- `0792e131ee9a18a08d5cbd53293071378ea2f851`: corrected the class-level architecture comment to describe the sample-held external board port accurately; the production coupling is reciprocal in force routing but is not a measured simultaneous mobility solve.
- `d423b59063af05bc2d849607912dc088e91da3dc`: added a regression that holds the external board port at 1 mm displacement with the course otherwise at rest and checks the exact spring energy (E=\frac12 k_c\Delta x^2). With the current provisional (k_c=480,000\,\mathrm{N/m}), the expected stored energy is 0.24 J.

This fixes an energy-accounting omission in the diagnostic API; it does not change the audio render equations or establish production-port passivity. The external board's own modal energy is still outside the course-only energy function. A full coupled energy residual and substep-convergence test remain required.

**Windows Actions #362:** https://github.com/udjd2772/Gameand/actions/runs/49812807150 — pending on source head `d423b59063af05bc2d849607912dc088e91da3dc`. Do not claim the regression or build passes until CTest completes. The previous #359 remains the latest completed Windows candidate.


## 6. Additional model equations from the primary reference

The full Boutillon–Ege paper clarifies that the low-frequency global model is not one uniform rectangle. It partitions the soundboard into two ribbed areas on either side of the main bridge and up to two cut-off corners; the main bridge itself is represented as a beam. Their low-frequency point mobility at a string attachment is therefore a bridge/plate structural impedance problem, not simply a fixed spring connected to a generic plate.

For the high-frequency waveguide model, each inter-rib space has width (p) and a point-dependent length (L_g). The transverse wave numbers are discrete, (k_{x,m}=m\pi/p), and the longitudinal bending-wave wavenumber follows the orthotropic plate dispersion relation after substituting that transverse wave number. The paper approximates longitudinal standing-wave wavenumbers using the guide length and clamped-end conditions. The first transverse branch has a cut-on at the structural limit (f_s^g); the next branch appears much higher (about 4.4 kHz for their 13 cm example). The three neighboring guide lengths are different, which is why their impedances must be computed separately before summing.

The radiation model also changes regime. For a localized guide, the spatial spectrum is constrained by the rib spacing; the acoustic first-branch cut-on is (f_a^g=c_a/(2p)), and efficient far-field radiation requires the structural wave to satisfy the supersonic condition relative to the acoustic wave. Thus a global Rayleigh integral over the current global-plate mode shapes is not a valid substitute for a localized high-frequency radiation field. The high-frequency “killer octave”/radiation-efficiency behavior can be lost if the structural and acoustic dispersion branches are not treated together.

**Implementation consequence:** the next model should use actual guide widths and lengths at each bridge/key position, compute each of the three local guide impedances independently, and derive the radiated pressure from their localized velocity fields and dispersion. Do not use a universal 13 cm guide, repeat one guide three times, or invent a smooth EQ curve to emulate the radiation transition.

Primary source sections: Boutillon & Ege (2013), Sections 2.1–2.3 (sub-plate/bridge-bar model), 3.1–3.3 (waveguide dispersion and transition), 4.1–4.2 (bridge and local mobility), and 5.1 (radiation regimes), pp. 4263–4274.



## Additional grand-piano validation reference: Fazioli F278 — Corradi et al. (2017)

A second, especially useful reference was located: R. Corradi, S. Miccoli, G. Squicciarini and P. Fazioli, “Modal analysis of a grand piano soundboard at successive manufacturing stages,” *Applied Acoustics* 125 (2017), 113–127, DOI 10.1016/j.apacoust.2017.04.010. Author postprint: https://re.public.polimi.it/retrieve/e0c31c0a-c6ac-4599-e053-1705fe0aef77/20160514-postprint.pdf

The work studies an actual Fazioli F278 grand-piano board through manufacturing stages. It explicitly includes variable thickness/diaphragming, ribs, bridge gluing, compression crown, residual stress, rim attachment and downbearing. The FE model was updated against measured modal frequencies and shapes at the free-board stage, then used to predict later stages without additional tuning. The paper reports:
- Stage 1: 52 identified modes up to 450 Hz; damping ratios 0.4–1.0%.
- Stage 2 (bridges attached): 39 modes up to 386 Hz; damping ratios 0.4–1.0%.
- Stage 3 (board attached to rim): 34 modes up to 348 Hz; damping ratios 0.8–2.8%.
- Bridge point mobility at the G3 string attachment was measured at the successive stages. Stage 2/3 trends were similar above 200 Hz; the mean mobility declined around 5 dB per decade up to approximately 2–3 kHz, then changed behavior. The FE bridge mobility agreed with experiment up to 4 kHz.

The paper's first 20 Stage-3 frequencies/damping ratios are:

| Mode | Frequency (Hz) | Damping ratio (%) |
|---:|---:|---:|
| 1 | 43.1 | 0.8 |
| 2 | 46.0 | 1.0 |
| 3 | 60.8 | 1.1 |
| 4 | 65.7 | 2.8 |
| 5 | 75.7 | 1.0 |
| 6 | 81.3 | 1.7 |
| 7 | 93.5 | 1.2 |
| 8 | 103.9 | 2.2 |
| 9 | 112.9 | 1.8 |
| 10 | 126.3 | 1.2 |
| 11 | 135.9 | 0.9 |
| 12 | 142.3 | 0.9 |
| 13 | 151.5 | 1.4 |
| 14 | 153.6 | 0.9 |
| 15 | 157.1 | 1.5 |
| 16 | 161.5 | 0.9 |
| 17 | 170.9 | 1.4 |
| 18 | 174.8 | 1.3 |
| 19 | 185.0 | 1.1 |
| 20 | 191.2 | 1.2 |

This is a much stronger grand-piano reference than an arbitrary rectangular plate, but it is **not** a direct target for the current generic 1.70 × 1.30 m board: F278 is a different instrument with its own bridge/rib geometry and manufacturing state. Use it as an independent benchmark for a separate Fazioli-like research profile or for broad model-structure checks, not as a calibration dataset for the current board. The postprint is CC BY-NC-ND 4.0; retain attribution and license restrictions, and do not redistribute adapted figures or claim access to raw experimental FRF arrays. The paper provides plots and identified low-mode data, not a downloadable numerical broadband FRF dataset.

### Engineering consequence

The present global Ritz plate's first mode (61.6369 Hz) and first several modes do not reproduce this Fazioli Stage-3 low-mode sequence. That discrepancy is expected because the geometry, bridges, ribs, rim and manufacturing state differ; it nevertheless reinforces that the current generic modal bank cannot be described as a fitted grand-piano board. A valid calibration campaign needs one target instrument's actual board geometry, modal shapes/frequencies, bridge mobility, and radiation measurements at consistent manufacturing/assembly conditions.


## 7. Frequency-domain mobility inconsistency — resolved in Windows candidate #366

The initial source audit found that `Soundboard::mobilityAt()` hard-coded a modal loss factor of 0.02 for every mode, while the time-domain renderer used 0.064 for the first mode and 0.025 for higher modes. The frequency-domain diagnostic therefore did not represent the time-domain bank.

This was corrected before candidate #366:
- `52434876ca913f5bd3712b36309c6dd40e8a2fdf` changed `mobilityAt()` to use each prepared `mode.lossFactor`.
- `c05a7691060008f2654f083f06242ec49996ae31` added an independent full-complex reconstruction regression using each mode's prepared frequency, modal mass, shape and loss factor.
- Windows Actions #366 (run [49814096214](https://github.com/udjd2772/Gameand/actions/runs/49814096214)) completed Standalone/VST3 build and 8/8 CTest suites successfully.

The scalar mean-conductance interval of 0.00075–0.00120 s/kg remains only a broad sanity envelope, not a comparison against complex measured FRFs, resonant peaks, phase or point-specific bridge mobility. No direct measured-data fit is claimed.


## Windows candidate #362 — 2026-12-16 — CI PASS / NOT LISTENING-APPROVED

- Actions: https://github.com/udjd2772/Gameand/actions/runs/49812807150
- Source: `d423b59063af05bc2d849607912dc088e91da3dc`
- Windows 2022 / MSVC: Standalone and VST3 compilation passed; **8/8 CTest suites passed**.
- The new production external-port energy regression passed: 1 mm held board displacement with the course at rest produced the expected interface spring energy **0.24 J** for the provisional 480,000 N/m spring.
- Twelve-note processor gate: **0.785525×** realtime (separate post-test diagnostic 0.790021×). Six-note gate: **0.533465×** (separate diagnostic 0.535635×). Single-note A4 processor render: 0.172415×.
- A4 estimate 441.799 Hz, periodicity 0.998741, peak 0.292087, RMS 0.0304987. These remain signal-path diagnostics, not acoustic/timbre evidence.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49812807150/artifacts/17006739947), 71,512,944 bytes; SHA-256 `6e453aac4e248b257a4ba5b4743353aaaac1304bfee8c8134ec63bc41bd9e21e`.
- Release publication steps were skipped for this push-triggered run. This is an Actions artifact, not a published GitHub Release.
- **Verdict: engineering candidate only.** No acoustic validation or user listening approval. “FAILED pending … validation” diagnostic labels are explicit product-validation gates, not failed CTest assertions.

## Source changes under Windows candidate #366 — PENDING

- `8791430e5ac53de32826073b68576f34fc668cc5` exposes the prepared soundboard modal mass for independent frequency-response diagnostics.
- `52434876ca913f5bd3712b36309c6dd40e8a2fdf` fixes `Soundboard::mobilityAt()` to use each mode's prepared loss factor instead of a second hard-coded 0.02 damping value. The time-domain renderer is unchanged.
- `c05a7691060008f2654f083f06242ec49996ae31` adds an independent full-complex mobility reconstruction using each prepared mode's frequency, modal mass, shape and loss factor. It detects future divergence between the frequency-domain diagnostic and the time-domain modal bank.
- `dd696a1243dca4317bfa455ce2163e8f0cf6417f` corrects diagnostic line endings in the external-port energy regression.
- Windows Actions #366: https://github.com/udjd2772/Gameand/actions/runs/49814096214 — pending. Do not claim these source changes pass until this run completes.


## Windows candidate #366 verification — 2026-12-16

Actions #366 [run 49814096214](https://github.com/udjd2772/Gameand/actions/runs/49814096214) built Standalone/VST3 on Windows 2022/MSVC and passed 8/8 CTest suites. The external board-port spring energy test reported 0.24 J for 1 mm at the provisional 480,000 N/m. Coupled course/board diagnostics remained explicitly pending measured residues and full physical validation. Actual processor MIDI diagnostic gave A4 441.799 Hz, periodicity 0.998741; 12-note realtime factor 0.902294. MIDI/soundboard estimated pressure at 1.5 m was 0.0322735 Pa peak / 0.0025969 Pa RMS using provisional board geometry. These results do not establish a measured mobility fit, full coupled passivity, calibrated SPL, or listening acceptance. Artifact SHA-256: `55e746cb65c0801cdf939269d52073bf4d000fc567033b011325fc67ef8a002b`. Artifact only; Release publication skipped.


## 8. Reciprocal bridge-port modal coverage correction — 2026-12-16

### Source-level finding

The shared soundboard time-domain state and radiation sum advance the full active bank (1,083 modes at 48 kHz). However, the bridge port returned to active piano courses previously accumulated only `i < bridgePortModeCount`, with `bridgePortModeCount = 64`. Consequently, the force/velocity feedback seen by the strings omitted all higher retained modes even though those modes contributed to the soundboard's radiated pressure. This was an arbitrary implementation truncation, not a measured bridge-port bandwidth or physical cutoff.

### Implementation change

- `Soundboard::bridgeDisplacementAt()` and `bridgeVelocityAt()` register the requested one-of-eight bridge zones in a mutable bitmask. The processor queries these ports for each active course before advancing the shared board.
- `Soundboard::render()` snapshots and clears that request mask, advances the complete modal bank once, and accumulates displacement/velocity only for the requested zones. It no longer limits port accumulation to the first 64 modal indices.
- This preserves the shared modal state and spatial bridge shape while avoiding eight port sums when only a subset of bridge zones is connected to active voices.
- `tests/physics/ModalPianoTests.cpp` independently reconstructs the first-sample impulse displacement from all active modes: `F / Fs^2 * sum(phi_i^2 / m_i)`. The test compares that full-bank result with the actual port output; a 64-mode cutoff fails.

### Interpretation and remaining risk

This correction makes the port's modal coverage consistent with the soundboard renderer. It does not prove that the port is passive or that the full piano model is physically accurate. The course reads the previous sample's board displacement/velocity, then its reaction force is applied to the next board sample. That staggered one-sample coupling can create or remove discrete energy and requires an explicit coupled work residual and convergence study. No measured F278 or other named-piano modal residues are being substituted into the generic board. The existing 4.8e5 N/m and 2.5 Ns/m interface constants remain provisional.

### Verification record

- Source/test head: `3b4b18aaabefd1d5395d90afe6414d8a074863c8`.
- Windows Actions: [49818282803](https://github.com/udjd2772/Gameand/actions/runs/49818282803), pending at the time of the initial source record. Results must be appended only after the workflow completes.
- No acoustic listening approval is implied.

## 9. Local interface dashpot dissipation invariant — 2026-12-16

The bridge/board contact law is `F_c = k(x_bridge - x_board) + c(v_bridge - v_board)`. Defining relative velocity `v_r = v_bridge - v_board`, the dashpot's instantaneous dissipated power is `P_d = c v_r^2 >= 0`; the sign of slip cannot make a passive viscous element generate energy.

`CoupledPianoCourse::evaluate()` now returns the relative velocity from the exact state at which it evaluates `F_c`. `renderOneSample()` stores the final substep's force and matching relative velocity. The public diagnostic reports `c * v_r^2` and exposes that matching velocity. The regression exercises the production-style external shared-board port with nonzero damping and board velocity, verifies the constitutive identity, and keeps the independent spring-energy ledger regression.

This proves only the local dashpot sign/constitutive invariant. It does not establish global passivity of the sample-held board/course connection. The external board state is still held over the course update and the reaction is applied to the board on its next update; global discrete work residual and timestep convergence remain required. No acoustic or measured-piano claim follows.