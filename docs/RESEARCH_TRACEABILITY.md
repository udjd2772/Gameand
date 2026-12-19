# Research source-to-code traceability ledger

**Audit date:** 2026-12-16  
**Source baseline:** `bc66ed6e6726455dc8a7abf625a68c169c6cdd3e`  
**Status:** literature-informed reduced model; not a fully validated physical piano.

## How to read this ledger

Each entry separates: (1) what a cited work actually investigates, (2) the design decision taken here, (3) the code/test surface, (4) why the implementation changed, and (5) what remains unproven. A citation is not proof that the paper's complete equations or parameters were copied. Where source-code parameters have not been fitted against the paper's measurements, this is stated.

## A. Primary technical sources

### A1. Chaigne & Askenfelt — piano string/hammer simulation

**References**
- A. Chaigne and A. Askenfelt, “Numerical simulations of piano strings. I. A physical model for a struck string using finite difference methods,” *JASA* 95(2), 1112–1118 (1994), [DOI 10.1121/1.408459](https://doi.org/10.1121/1.408459).
- A. Chaigne and A. Askenfelt, “Numerical simulations of piano strings. II. Comparisons with measurements and systematic exploration of some hammer-string parameters,” *JASA* 95(3), 1631–1640 (1994), [DOI 10.1121/1.408549](https://doi.org/10.1121/1.408549).

**Research content:** nonlinear hammer/string interaction, damped stiff-string dynamics, finite-difference time integration, bridge force, and comparison of simulated behavior with measurements. Part II explores hammer/string parameters and their effect on sound.

**Applied here:** a stiff-string core, velocity-dependent strike/contact, compression-only hammer/felt force, and explicit force transfer through a course bridge. The project moved away from free-running oscillators because they do not establish a mechanical excitation/bridge path.

**Code/test:** `StiffString.*`, `CoupledPianoCourse.*`, `CoupledPianoCourseTests.cpp`, `MidiSoundboardIntegrationTests.cpp`.

**Change reason:** user audition reports described weak, striking/ticking, noise-like or FM-like results; earlier nonzero/pitch checks did not establish piano-like output. A mechanical contact and bridge-load path was introduced so diagnostics could inspect force and energy rather than only audio amplitude.

**Observed result:** course topology, force/contact, convergence and energy tests exist; actual processor MIDI rendering is measured. This is a reduced modal implementation, not the full finite-difference model. Hammer parameters and bridge are not fitted to the papers' measurement sets. No claim of measured waveform agreement.

### A2. Bensa et al. — stiff strings and dispersion

**Reference:** J. Bensa, S. Bilbao, R. Kronland-Martinet and J. O. Smith III, “The simulation of piano string vibration: from physical models to finite difference schemes and digital waveguides,” *JASA* 114(2), 1095–1107 (2003), [DOI 10.1121/1.1587146](https://doi.org/10.1121/1.1587146).

**Research content:** stiff-string dispersion, frequency-dependent loss, stable finite-difference schemes, relation to digital waveguides, and coupled-string extensions.

**Applied here:** inharmonic stiff-string modal frequencies and reduced modal damping, with key-dependent scale parameters; a course is treated as a multi-string mechanical entity rather than a chorus effect.

**Code/test:** `StiffString.*`, `PianoScale.*`, `CoupledPianoCourse.*`, their physics regression tests.

**Change reason:** an ideal harmonic oscillator cannot reproduce stretched partials or register-dependent decay. Multiple strings need a physical course/bridge relation, not just pitch detuning.

**Observed result:** 1/2/3 string course topology and modal pitch/stability checks. Production detuning remains nominally zero; full longitudinal/geometric nonlinear behavior and measured decay fitting are absent.

### A3. Boutillon — experimental hammer felt

**Reference:** X. Boutillon, “Model for piano hammers: Experimental determination and digital simulation,” *JASA* 83(2), 746–754 (1988), [DOI 10.1121/1.396117](https://doi.org/10.1121/1.396117).

**Research content:** experimental force/deformation behavior of piano hammer felt and a nonlinear hysteretic spring representation.

**Applied here:** nonlinear compression-only contact with explicit hammer mass and force law. The implementation uses a reduced exponent law, not a fitted per-hammer measured curve.

**Code/test:** `CoupledPianoCourse.h/.cpp`, `CoupledPianoCourseTests.cpp`.

**Change reason:** linear contact/gain scaling cannot represent nonlinear hammer compression and contact separation.

**Observed result:** contact sign/validity, force diagnostics and energy behavior are tested. No per-register measured felt curve or flexible shank is implemented.

### A4. Stulov — hereditary felt hysteresis

**Reference:** A. Stulov, “Hysteretic model of the grand piano hammer felt,” *JASA* 97(4), 2577–2585 (1995), [DOI 10.1121/1.411912](https://doi.org/10.1121/1.411912).

**Research content:** felt has history-dependent hysteresis; a hereditary memory-kernel model is compared with dynamic felt behavior.

**Applied here:** one reduced relaxation/history state to make contact rate/history-sensitive.

**Code/test:** `CoupledPianoCourse.h/.cpp` felt state and relaxation parameter; course tests.

**Change reason:** a static power spring cannot represent loading/unloading history.

**Observed result:** this is not Stulov's full exponential memory kernel and has not been fitted to measured force loops. Explicitly provisional.

### A5. Chabassier, Chaigne & Joly — coupled piano and vibroacoustics

**References**
- J. Chabassier, A. Chaigne and P. Joly, “Modeling and simulation of a grand piano,” *JASA* 134(1), 648–665 (2013), [PubMed record](https://pubmed.ncbi.nlm.nih.gov/23862839/).
- J. Chabassier, A. Chaigne and P. Joly, “Time domain simulation of a piano. Part 1: model description,” *ESAIM: M2AN* 48(5), 1241–1278 (2014), [DOI 10.1051/m2an/2013136](https://doi.org/10.1051/m2an/2013136); [open Numdam record](https://www.numdam.org/articles/10.1051/m2an/2013136/).

**Research content:** coupled string/hammer/bridge/soundboard/vibroacoustic modeling; orthotropic heterogeneous Reissner–Mindlin board, nonlinear damping/contact, energy-consistent time-domain methods and comparison with grand-piano recordings.

**Applied here:** separate course and shared-board subsystems; bridge force as the mechanical interface; spatially distributed board drive; modal structural response and radiated pressure. This motivated replacing arbitrary oscillators and ad hoc rear-radiation sources.

**Code/test:** `CoupledPianoCourse.*`, `ModalPiano.*`, `PluginProcessor.*`, course, modal, integration and processor render tests.

**Change reason:** the prior architecture did not have a defensible force path from hammer to string to bridge to radiated pressure.

**Observed result:** a reduced one-way course-to-board route and actual JUCE MIDI render exist. The production board is not yet reciprocally coupled to the course; per-note bridge coordinates are not one global bridge; no full heterogeneous Reissner–Mindlin board, longitudinal strings, full acoustic field/PML or named-piano calibration. This is not a reproduction of the complete Chabassier model.

### A6. Orthotropic plate / Ritz modal methods

**Source class:** classical orthotropic Kirchhoff–Love plate theory and Rayleigh–Ritz variational modal methods; the project-specific basis and assumptions are described in `SOUNDBOARD_MEASUREMENT_AUDIT.md` and `REALTIME_MODAL_ENGINE_RESEARCH.md`. These are theory families, not a claim to have implemented a particular paper verbatim.

**Research content:** anisotropic bending stiffness, areal mass, boundary conditions, variational mode shapes and eigenfrequencies.

**Applied here:** clamped Ritz basis, orthotropic stiffness terms, mode normalization and modal recurrence. The idealized clamped plate was selected as a tractable real-time approximation to a complex ribbed soundboard.

**Code/test:** `ModalPiano.h/.cpp`, `ModalPianoTests.cpp`.

**Change reason:** the earlier 12-mode isotropic board had inadequate spatial/modal richness and did not represent orthotropic bending.

**Observed result:** active model contains up to 1,083 modes, eight drive zones and clamped boundary regressions. Its generic first modes differ from measured Suzuki Model L values; the board has not been fitted to a named instrument. It omits explicit rib-waveguide behavior and realistic bridge/rim/case boundaries.

### A7. Suzuki — measured piano soundboard modal data

**Reference:** H. Suzuki, “The velocity of sound propagation in the soundboard of a piano,” *JASA* 80 (1986), as cited in the project's soundboard measurement audit. See the original bibliographic trail and measurement context in `SOUNDBOARD_MEASUREMENT_AUDIT.md`.

**Research content used:** measured modal/propagation behavior of an actual piano soundboard, used as a comparison anchor for low-order modal frequencies and damping assumptions. The measured board includes real rim/brace/support conditions, unlike the idealized free-standing plate.

**Applied here:** a sanity comparison, not a direct parameter fit.

**Code/test:** soundboard modal diagnostics and `ModalPianoTests.cpp`.

**Reason:** a generic plate needs comparison with actual piano measurements; otherwise plausible equations may still produce unrealistic modal spacing.

**Observed result:** current generic first modes 61.6369, 112.228, 119.313, 169.904, 188.477, 206.24 Hz versus the audit's Model L comparison values 49.7, 76.5, 85.3 (rim), 116.1, 135.6, 161.1 Hz. These are not strictly like-for-like boundary conditions. The mismatch demonstrates the need for a fitted structural model, not a valid calibration.

### A8. Rayleigh integral and baffled-piston radiation

**Source class:** Rayleigh integral for a vibrating surface in an infinite rigid baffle; standard linear acoustics. The project uses a complex transfer from each modal surface velocity/displacement to a reference receiver.

**Applied here:** complex baffled-front-face radiation weights, retaining real and imaginary terms and a reference receiver position. Coefficients are precomputed during `Soundboard::prepare`.

**Code/test:** `ModalPiano.cpp/.h`, `ModalPianoTests.cpp`, `MidiSoundboardIntegrationTests.cpp`.

**Change reason:** earlier arbitrary delayed negative-source/rear-radiation constructions were not a physically grounded substitute for acoustic radiation. The complex integral gives a defined structural-to-pressure path.

**Observed result:** numerical quadrature and coefficient regression pass; #271 estimates peak pressure 0.0322735 Pa and RMS 0.0025969 Pa at 1.5 m in one integration diagnostic. This is uncalibrated model pressure, not calibrated SPL. Only baffled front-face radiation is represented; full case/lid, rear hemisphere, room and microphone response are missing.

### A9. Pianolib — open-source model as research reference

**Reference:** Pianolib project source and license metadata in its upstream repository; consulted as an architectural/research reference. The project records the GPLv3 status and does not include Pianolib as a linked runtime dependency.

**Research content used:** comparison of physical-model decomposition and implementation trade-offs, not a source of verified measured parameters for this engine.

**Applied here:** design review only; no code copied or linked on the basis of this research note.

**Reason:** inspect mature physical-model approaches without silently importing incompatible licensing or representing borrowed code as original.

**Observed result:** no dependency claim. Before any future code reuse, re-audit the exact upstream revision, license obligations and provenance.

## B. Parameter and data provenance

| Parameter/data | Current origin | What is justified | Missing validation |
|---|---|---|---|
| 88-key scale table | project scale dataset and analytic consistency checks | internally consistent key-frequency/geometry priors | named piano's measured speaking lengths, string gauges, tension and winding |
| String bending stiffness | core-diameter/material approximation | plausible inharmonicity trend | composite wound-string measurement per register |
| String damping | reduced model parameters | stable decay behavior in tests | measured partial decay curves |
| Hammer exponent/relaxation | provisional reduced felt law, informed by cited literature | nonlinear unilateral contact behavior | fitted dynamic force-compression loops by hammer/velocity |
| Bridge mass/loss/resonance | provisional physical priors | stable course-level coupling fixture | measured bridge admittance, phase and passivity fit |
| Soundboard orthotropic constants | generic plate priors | anisotropic plate calculation | actual wood/rib geometry, moisture, crown, residual stress |
| Board modal damping | literature-informed prior | plausible initial decay | modal bandwidth/decay fit for a named board |
| Radiation transfer | baffled-front Rayleigh integral | defined front-face structural radiation approximation | measured pressure/velocity transfer, microphone and room calibration |

## C. Historical architecture changes and reasons

1. **Free-running oscillator / isolated-string stage → stiff-string mechanics.** Reason: pitch and nonzero audio are insufficient; piano partials and decay require stiffness/loss and physically interpretable excitation.
2. **Independent string strikes → shared hammer/course.** Reason: one piano hammer excites a unison course; separate independent strikes distort energy distribution and contact timing.
3. **Detached string output → bridge-force output.** Reason: body radiation must be excited through a mechanical interface, not arbitrary direct audio summation.
4. **Low-order isotropic board → orthotropic high-order Ritz bank.** Reason: the old board had inadequate modal/spatial degrees of freedom and no anisotropic bending.
5. **Ad hoc delayed rear source → complex Rayleigh front-face transfer.** Reason: avoid arbitrary phase/gain sources and define a structural radiation calculation.
6. **Repeated per-sample radiation constants → precomputed mode coefficients.** Reason: reduce hot-loop arithmetic while preserving the same complex transfer.
7. **Isolated component tests → actual JUCE MIDI processor render.** Reason: prove the production event-to-audio route is active and measure its CPU cost.

## D. Verification history and interpretation

| Windows run | SHA prefix | 6-note factor | 12-note factor | Outcome |
|---|---|---:|---:|---|
| #264 / 49697772857 | `28d6c28` | 0.827 | 1.142 | failed 12-note real-time gate |
| #269 / 49700045956 | `36ffa02` | 0.738 | 1.073 | failed 12-note real-time gate |
| #270 / 49701832585 | `c2eaee8` | — | — | cancelled when superseded |
| #271 / 49701838913 | `bc66ed6` | 0.612 | 0.876 | Windows build, 8/8 tests and short-run timing gate passed |

Run #271 source: `bc66ed6e6726455dc8a7abf625a68c169c6cdd3e`; estimated A4 440.311 Hz; periodicity 0.998856; peak 0.204131; RMS 0.0481633; twelve-note real-time factor 0.876374. This is CI evidence only. It is not a listening approval or a sustained performance guarantee.

## E. Source and verification links

- [Active architecture](ARCHITECTURE.md)
- [Chronological engineering report](ENGINEERING_REPORT_2026-12-16.md)
- [Development log](DEVELOPMENT_LOG.md)
- [Soundboard measurement audit](SOUNDBOARD_MEASUREMENT_AUDIT.md)
- [Production course integration audit](PRODUCTION_COURSE_INTEGRATION_AUDIT.md)
- [Research bibliography](RESEARCH.md)
- [Windows run #271](https://github.com/udjd2772/Gameand/actions/runs/49701838913)
- [PR #4 commit history](https://github.com/udjd2772/Gameand/pull/4/commits)
- [Chaigne & Askenfelt DOI 1994-I](https://doi.org/10.1121/1.408459)
- [Chaigne & Askenfelt DOI 1994-II](https://doi.org/10.1121/1.408549)
- [Bensa et al. DOI](https://doi.org/10.1121/1.1587146)
- [Boutillon DOI](https://doi.org/10.1121/1.396117)
- [Stulov DOI](https://doi.org/10.1121/1.411912)
- [Chabassier et al. 2013 PubMed](https://pubmed.ncbi.nlm.nih.gov/23862839/)
- [Chabassier et al. 2014 Numdam](https://www.numdam.org/articles/10.1051/m2an/2013136/)


### A9. Real-time scheduling of key-specific coupled-course tuning (2026-12-16)

**Code mapping:** `PluginProcessor::prepareToPlay()` populates `preparedKeyTensions[0..87]` by invoking the existing coupled-course Schur-complement tension solver for MIDI keys 21–108. `PluginProcessor::noteOn()` now reads the cached value. The key-to-tension model, string parameters, and subsequent course physics are unchanged.

**Reason for change:** the prior callback ran a 56-step bisection, with each residual evaluating up to 32 modal-compliance terms. That work is unnecessary on the real-time event path and can produce note-on deadline spikes.

**Expected/verified distinction:** moving the calculation to preparation bounds the callback's work more tightly; it does not establish a measured CPU reduction. Course parameter validation and `CoupledPianoCourse::prepare()` still execute in `noteOn()`. Windows build, render diagnostics, worst-case event timing, and listening validation are pending for this change.


### A10. Windows candidate #273 results and follow-up real-time preparation change (2026-12-16)

**Candidate evidence:** run #273, source SHA `5f384dd6b3fbcd1e238ef76095c62bebf6caecde`, Windows x64/MSVC Standalone + VST3 build success, CTest 8/8, explicit diagnostic executables success, artifact `16957545039`. The test reports A4 440.311 Hz / periodicity 0.998856, six-note realtime factor 0.611, twelve-note factor 0.905, and provisional 1.5 m pressure estimate 0.0322735 Pa peak / 0.0025969 Pa RMS. These are model diagnostics, not calibrated SPL or proof of piano timbre. Run #271 had twelve-note factor 0.876; no performance improvement is established.

**Code follow-up:** commit `6c82dce9967bf727f32e845d5e663589a0cecd8f` moves complete `CoupledPianoCourse::prepare()` setup for each of the 88 keys into `prepareToPlay()`, retaining fully prepared per-key course states in heap-owned storage. `noteOn()` copies the corresponding prepared state and strikes it. This follows the previous removal of the 56-step tension bisection from the MIDI callback. Expected benefit: remove repeated modal coefficient construction and mode/substep validation from note-on. No measured benefit is claimed until a new Windows run measures event-path timing and 12-note realtime factor. This source change is pending build/test verification.


### A11. Prepared 88-key course cache and Windows candidate #275 (2026-12-16)

**Implementation:** commit `6c82dce9967bf727f32e845d5e663589a0cecd8f` moves complete `CoupledPianoCourse::prepare()` work for each key to `prepareToPlay()`. The 88 prepared course states are held in heap-owned storage. MIDI note-on copies the selected prepared state and strikes it. This is an engineering real-time scheduling change, not a new physical formula; no new literature-derived parameter was introduced.

**Validation:** Actions #275 compiled Windows Standalone/VST3 and passed CTest 8/8. Actual processor A4 estimate 440.311 Hz, periodicity 0.998856; explicit six-note factor 0.605327 and twelve-note factor 0.865826. Candidate #273 measured twelve-note factor 0.905382 on the same diagnostic harness. The observed change is about 4.4% lower render time per simulated second in this runner pair. More repeated runs are needed to separate code effect from host timing variance. The pressure estimate 0.0322735 Pa peak / 0.0025969 Pa RMS at 1.5 m remains provisional and uncalibrated. Acoustic acceptance remains failed/unapproved.

**New test work:** commit `6a27ffc8db7eafcbd5d1e67656f0af38b62d6833` adds actual processor output checks for MIDI notes 105–108, guarding against high-key cache preparation rejection. Actions #276 is pending; no result yet.

### A12. High-register mode retention and physical strike calibration (2026-12-16)

`CoupledPianoCourse::prepare()` previously rejected each string if fewer than four modes survived its 0.30 × sample-rate cutoff. The top piano keys naturally retain only three partials under this anti-alias limit. The minimum is now one valid mode; the cutoff is unchanged. The production processor test explicitly exercises MIDI notes 105–108.

The production MIDI strike velocity was an uncalibrated affine function (`0.55 + 4.0 × normalized velocity`). Research review added Goebl & Bresin (2001), Bensa et al. (2003), Palmer & Brown (1991), and a 2013 high-speed hammer/string interaction study to `RESEARCH.md`. New `PianoDynamics` converts MIDI velocity through the inverse Disklavier empirical fit, with a bounded 0.15–7.0 m/s range and a zero-velocity no-strike case. The production course receives this physical hammer speed; no output gain adjustment is used. This is an instrument-specific provisional calibration, not a universal MIDI standard.

Actions #276 built successfully but failed CTest because the actual JUCE processor-render executable segfaulted. The physics suites passed; processor stack allocation was identified as the likely cause and test fixtures were moved to heap ownership. A follow-up pointer-access correction was necessary after that refactor. The current source SHA `757351769231bd7f67d6d382bcd2112057c4a304` requires a fresh Windows build. No acoustic acceptance is claimed.

### A13. Key-dependent frequency-dependent string damping — Bensa et al. (2003)

**Source evidence:** Bensa et al. report the fitted loss laws `b1 = 4.4e-3 f0 - 4e-2` and `b2 = 1.0e-6 f0 + 1e-5` in Eqs. 37a–37b and Table I anchors for C2, C4, and C7. Both coefficients increase with fundamental frequency; the paper also notes wrapped bass strings differ from plain strings.

**Code mapping:** the production modal course uses `sigma(k)=sigma0+sigma1*k²`, with modal damping `2*m*sigma(k)`. Replacing fixed note-independent production constants with `PianoStringLoss::fromFundamentalHz(f0)` directly maps the published empirical coefficients to the existing modal loss law. Tests compare C2/C4/C7 against Table I and check the whole 88-key curve is finite and nondecreasing.

**Reason:** the previous identical `sigma0=1.2 s^-1` and `sigma1=2e-5 m²/s` across all notes contradicts the measured key dependence and fails to represent the stronger treble decay. The new coefficients alter partial decay by frequency and register through the physical model, not through post-render gain.

**Limit:** this is a fitted profile from one studied grand piano, not a universal piano parameter set. Wound-string behavior and bridge/soundboard impedance must still be separated and calibrated; this coefficient fit does not solve those issues.

### A14. Empirical register-dependent string decay law — Bensa et al. (2003)

**Reference mapping:** Bensa et al., JASA 114(2), Table I and Eqs. 36–37. The paper's fitted coefficients are `b1=4.4e-3*f0-4e-2` and `b2=1.0e-6*f0+1.0e-5`, with `f0` in Hz. The tabulated C2/C4/C7 values agree with these approximations.

**Code mapping:** `PianoStringLoss::fromFundamentalHz()` returns `sigma0` and `sigma1`; `PluginProcessor::prepareToPlay()` applies them to every string in the note's course. `CoupledPianoCourse` already evaluates each partial with `sigma0 + sigma1*k^2` and sets modal damping to `2*m*sigma`. Tests check table anchors and monotonicity over all 88 keys.

**Reason and outcome:** replaces identical uncalibrated loss coefficients for every key with a measured register-dependent fit. It changes the physical decay envelope and partial-dependent damping; it is not a gain or equalizer change.

**Limit:** the fit is transferred from the grand piano studied by Bensa et al. and cannot be assumed universal. Wrapped bass strings and frequency-/position-dependent bridge losses need separate modeling. The new source SHA `738710a5b56fcacf083ea032a9c56029755a9fca` is awaiting Windows build and tests.

### A15. Stulov hereditary felt kernel — implementation derivation, pending

**Source:** Stulov (1995), Eqs. 3–14 and Table II. The exponential kernel is `R(t)=(epsilon/tau0)*exp(-t/tau0)`. With `g(u)=u^p`, define the memory state `z(t)=(1/tau0) integral_0^t exp(-(t-s)/tau0) g(u(s)) ds`; then `tau0*z_dot=g(u)-z` and `F=F0*(g(u)-epsilon*z)`. This is a first-order state-space realization of the hereditary convolution, not a dashpot term proportional to compression rate.

**Numerical plan:** use the exact first-order-hold update for linearly interpolated `g(u)` over substep `h`: `a=exp(-h/tau0)`, `z1=a*z0+(1-a)*g0+[1-(tau0/h)*(1-a)]*(g1-g0)`. This avoids explicit-Euler instability when the measured relaxation time is shorter than the internal step. Store one memory state per local string/felt contact and decay it after separation. Keep the contact force unilateral and nonnegative.

**Energy check:** for the unclipped hereditary law with monotone `g(u)=u^p`, a candidate free-energy functional is `Psi=F0*[u^(p+1)/(p+1)-epsilon*u*z+epsilon*p/(p+1)*z^((p+1)/p)]`. Using `tau0*z_dot=u^p-z`, its dissipation rate is `D=F0*epsilon/tau0*(u-z^(1/p))*(u^p-z) >= 0`. The implementation must verify this energy accounting numerically and separately handle the unilateral separation clamp; the formula must not be assumed valid across a contact-state discontinuity without tests.

**Parameter transfer:** Stulov Table II provides medium-hammer anchors at A0/A3/A6 (MIDI 21/57/93): `(epsilon,tau0)=(0.947,11.5 us),(0.968,5.5 us),(0.985,2.1 us)`. A provisional interpolation can populate only the dimensionless hysteresis ratio and relaxation time. Do not copy the tabulated stiffness coefficient directly: the paper uses compression normalized by string diameter and instrument-specific force scaling. The project's stiffness and exponent must be calibrated independently. This research item is not yet implemented in the production code.

### A16. Production state-space implementation of Stulov hereditary hammer felt (2026-12-16)

Source mapping: PianoHammerFeltCalibration.h/.cpp interpolates Stulov (1995) Table II medium-hammer anchors at MIDI 21/A0, 57/A3, and 93/A6. CoupledPianoCourse::Parameters::feltHysteresisRatio carries epsilon; the existing feltRelaxationSeconds carries tau0. CoupledPianoCourse::feltMemory[3] stores one local contact-memory state per string. PluginProcessor::prepareToPlay applies the key-dependent values before MIDI rendering.

Numerical implementation: renderOneSample computes initial and final compression powers over each kick-drift-kick substep and advances memory using a=exp(-h/tau0) and the exact first-order-hold expression z1=a*z0+(1-a)*g0+[1-(tau0/h)*(1-a)]*(g1-g0). This avoids explicit-Euler instability for the 2.1–11.5 microsecond anchor range. evaluate remains side-effect free and computes unilateral force max(0,F0*(u^p-epsilon*z)).

Energy and limits: the candidate hereditary free-energy term is added to storedEnergyJoules. The test compares hereditary contact against the elastic reference and checks finite, nonnegative contact force. The analytical dissipation inequality applies to the unclipped constitutive law; unilateral force clipping and the transition to separated contact require separate scrutiny. The force scale and exponent were intentionally not transferred from Stulov because the paper's normalized compression/force convention differs from this model. No instrument-specific calibration or listening approval is claimed.

Tests: PianoScaleTests.cpp verifies the three literature anchors and finite monotone interpolation across all 88 notes. CoupledPianoCourseTests.cpp exercises hereditary energy and unilateral-force behavior. Windows build and all eight tests are running under Actions #300 (49713812859); outcome not yet known at the time of this entry.


Correction (2026-12-16): Actions #300 (49713812859) was cancelled when a source-only include fix superseded its commit. The active verification is #302 (49714148490), source SHA 86dbf52294b96d37cc6582ee49a6602a9380db0c.

### A17. Stulov force-scale and compression normalization — dimensional mapping correction (2026-12-16)

Source check: Stulov's symbol list defines y as dimensionless hammer-felt compression U/d, where d is string diameter. Table I gives d at A0/A3/A6 as 4.9/1.075/0.875 mm. Table II gives medium-hammer F0 and p at those notes as 200.6 kN/2.95, 9.43 kN/3.40, and 9.31 kN/3.12, in addition to epsilon/tau0. Eqs. 11–14 use F0*g(y), g(y)=y^p.

Correction to A15/A16 wording: F0 cannot be inserted against raw metre compression, but it can be mapped dimensionally by using y=U/d and F0 in newtons. The production code presently uses only epsilon/tau0 and retains its prior force scale/exponent; it has not yet implemented this normalization. The next step is to add a key-dependent felt profile (F0,p,d) and test force/contact-time against the paper's A0/A3/A6 reference cases. These values describe the particular Estonia grand piano studied by Stulov, not a universal hammer profile. The project's scale-source equivalence must be checked before claiming direct instrument calibration.

Reference: V. Stulov, JASA 97(4), 2577–2585 (1995), DOI 10.1121/1.411912; symbol list and Tables I–II, Eqs. 11–14.

### A18. Windows verification of the first hereditary-only felt transfer and dimensional correction (2026-12-16)

Actions #302, run 49714148490, source SHA 86dbf52294b96d37cc6582ee49a6602a9380db0c: Windows x64/MSVC Standalone and VST3 compilation succeeded. CTest passed 7/8; the only failing test was the actual JUCE processor twelve-note real-time threshold. Measured 12-note render factor was 1.17174 (must be below 1.0), six-note factor 0.793545. A4 render peak/RMS were 0.0380337/0.00696107 and periodicity 0.98306, materially lower than the prior non-hereditary candidate's 0.229797/0.045737 and 0.99905. This confirms the epsilon/tau-only transfer with the old dimensional force law was not an acceptable production result.

Follow-up correction: the original paper's symbol list and Tables I-II define y=U/d and provide d, F0 and p anchors. The new source maps F0 kN to N, uses compression normalized by d, interpolates F0/d/tau logarithmically and p/epsilon linearly, and shares the total hammer force across the course's strings. It also precomputes the exact memory-update coefficients and removes duplicated contact-mode traversal. Current Windows verification is Actions #314, run 49715538807, source SHA fe518732f090936443d81d24bd46e3745376e6bc; result pending.


Verification correction: Actions #314 (49715538807) compiled the production plugin sources but failed during build of the PianoScale test executable because two escaped newline literals in that test file had been expanded into physical line breaks. This was a test-source formatting error, not a physics assertion. The literals are repaired; Actions #315 (49716244353), source SHA 9ee4d67decbd72ab083d9a030387ee1c22863a62, is the authoritative retry. No test result is claimed yet.

### A19. Dimensional Stulov felt model — Windows candidate #315 (2026-12-16)

**Source:** `9ee4d67decbd72ab083d9a030387ee1c22863a62`; Actions run #315, `49716244353`. Windows x64/MSVC Standalone and VST3 build succeeded. CTest passed 8/8, including the A0/A3/A6 Stulov F0/d/p/epsilon/tau anchor checks, hereditary course energy/contact regression, and actual JUCE processor MIDI render.

**Processor diagnostics:** A4 estimated 440.414 Hz, periodicity 0.996829, peak 0.326358, RMS 0.0585484. Six-note realtime factor 0.489872; twelve-note factor 0.727274. MIDI notes 105–108 rendered nonzero peaks (0.0417339, 0.0396123, 0.0375583, 0.0406805). The twelve-note case is below real time in this CI runner. These are software/model diagnostics, not measured SPL or acoustic user acceptance.

**Artifact:** `Gameand-Windows-x64`, artifact ID `16961527303`, 71,394,786 bytes, SHA-256 `294125000f0fe6e987593461e1ffc1f513a15fc8d1318b8e77354dce4e01dd85`. The workflow uploaded the artifact; release publishing was skipped because this is a PR diagnostic build.

**Interpretation:** adding the paper's dimensional force mapping corrected the under-excitation seen in #302 and the optimized exact memory update restored the 12-note runtime margin. Acoustic acceptance remains unapproved until the rendered artifact is auditioned.

### A20. Literature-derived unison detuning profile (2026-12-16)

Implementation: PianoUnisonTuning.h/.cpp provides a key-dependent outer-string spread and per-string cents/frequency ratios. The profile is 1 cent at MIDI 21-50, rises linearly to 2 cents at F6/MIDI 89, then to 5 cents at C8/MIDI 108. Triads receive symmetric [-spread/2,0,+spread/2] offsets; bichords receive [-spread/2,+spread/2]; single-string bass courses remain at 0 cents. The geometric mean of each course's ratios is exactly 1.0, so the published scale pitch remains the course center.

Research basis: Kirk (1959), DOI 10.1121/1.1930231, reports listener preference for roughly 1-2 cents maximum deviation in three-string unisons. The Hamburg piano-construction dissertation reports about 1-2 cents through F6 and up to 5 cents in the high treble, while emphasizing note-to-note and piano-to-piano variation. This is a smoothed default envelope, not a transcription of measured per-key data. Capleton (2004), DOI 10.1121/1.1636461, warns that bridge-admittance anisotropy can create false beats, so realistic unison behavior ultimately requires shared bridge mobility and measurement.

Tests: PianoScaleTests verifies monotonic spread, 1/2/5-cent anchors, symmetric two-/three-string offsets, and geometric-mean pitch preservation. Windows run #320 (49717274532), source commit aa95683e5011e6426bdfac0b9b87e3b73961f946, is pending.

### A21. Windows validation of unison detuning candidate #320 (2026-12-16)

Source SHA aa95683e5011e6426bdfac0b9b87e3b73961f946; Actions run #320, 49717274532. Windows x64/MSVC Standalone/VST3 build passed; CTest 8/8 passed, including the new spread/symmetry/geometric-mean tests and actual JUCE processor rendering. A4 measured 439.584 Hz, periodicity 0.999127, peak 0.326241, RMS 0.0579981. Six-note realtime factor 0.677941; twelve-note factor 0.896937. Top register MIDI 105–108 peaks were 0.0417338, 0.0396122, 0.037549, 0.0405908. Artifact Gameand-Windows-x64 ID 16961738577, 71,494,529 bytes, SHA-256 8c12e20ea94aa799f6c6395d0525a3756c51605fc3eff673a5fbea1717e27079.

The profile is active in the production processor and creates symmetric course beating while preserving nominal geometric-mean pitch. It remains a smoothed prior, not measured individual-string tuning. CI success does not establish listening approval.

### A22. Reciprocal shared soundboard bridge port (2026-12-16; Windows validation pending)

The production processor previously sent each course's string/bridge drive force to the shared 1083-mode soundboard but did not return board motion to the courses. The new port computes displacement and velocity at the eight bridge zones from the lowest 64 sorted soundboard modes during the existing modal update loop. Each active course samples the shared zone state at its key position, applies a bridge-to-board contact spring/damper (4.8e6 N/m, 0.25 Ns/m provisional), and sends the equal-and-opposite contact reaction back into the shared soundboard. The same shared board state is therefore visible to all active notes, creating cross-note mechanical coupling.

The course still retains its local bridge coordinate. The shared board port is reduced-order (64 modes for feedback; all 1083 modes remain in radiation/rendering) and staggered by one sample: all courses see the previous board state, then their reactions are summed and the board advances once. This is an explicit partitioned coupling, not a monolithic energy-conserving solve. It requires finite-state, energy, 12-note real-time and artifact diagnostics before acceptance. Port unit tests cover reset, finite motion and nonzero reciprocal force. Source commit 555a1bfc28f3d2f1a0f86fdca21a9c90d846a4f7; Windows Actions result pending.


Validation correction for A22: Actions #321 (49718891705), source SHA 555a1bfc28f3d2f1a0f86fdca21a9c90d846a4f7, built successfully but CTest failed 2/8. ModalPianoTests segfaulted because the additional large Soundboard object overflowed the test stack. The processor test failed the six-note non-clipping gate; the 4.8e6 N/m staggered feedback spring was too stiff for the one-sample partitioned port and shifted A4 to 438.016 Hz. The test board is now heap-allocated and the provisional external-port impedance is reduced to 4.8e5 N/m with 2.5 Ns/m damping. Run #322 (49720121400) validates this correction.

### A23. Capleton two-plane false-beat model and production gap

Capleton (2004), DOI 10.1121/1.1636461, derives a matrix model in which reactive bridge-admittance anisotropy produces two nearby transverse-polarization eigenfrequencies for a single string partial. The false-beat envelope can be inherited by a coupled unison, and the mistuning that minimizes visible beating can differ from the isolated-string frequency difference. The model includes two orthogonal motion planes and a coupled oscillator matrix, not merely three independent scalar strings.

Production gap: CoupledPianoCourse still has one scalar transverse modal bank per physical string and the current shared-board bridge port is scalar. PianoUnisonTuning therefore adds only between-string detuning; it cannot reproduce single-string false beats. Planned next model: two polarization modal subbanks per physical string with measured/fitted 2x2 complex bridge admittance per partial. Avoid arbitrary split values; fit the bridge anisotropy from recordings or measured mobility. Tests should cover isolated-string decay-envelope beating, coupled-unison eigenfrequencies, energy/passivity and spectral decay.

### A24. Reciprocal shared-board candidate #322 — Windows validation (2026-12-16)

Source SHA 4610989c150a516f4d0f53f19087ff77e074d5fe; Actions #322 / run 49720121400. Windows x64/MSVC Standalone/VST3 build passed; CTest 8/8 passed, including Soundboard port reset/force response and external-course reciprocal force. Actual JUCE processBlock: A4 estimated 441.976 Hz, periodicity 0.998727, peak 0.286449, RMS 0.0298388. Six-note peak/RMS 0.194389/0.0375444, realtime factor 0.635494. Twelve-note peak/RMS 0.372743/0.0620737, realtime factor 0.917009. Top notes 105–108 peaks 0.0131523, 0.0125981, 0.0118992, 0.0113942. Artifact Gameand-Windows-x64 ID 16963561786, 71,502,790 bytes, SHA-256 55cc91b5ace21770bd18ef121b26310c11c25e87eca769814d292357c7244e44.

The first 4.8e6 N/m one-sample feedback spring failed the six-note clipping gate and shifted pitch. The current 4.8e5 N/m, 2.5 Ns/m provisional port passes all gates and retains a below-real-time twelve-note result. A4 is now about 1.98 Hz sharp relative to 440 Hz and output RMS is lower than the preceding one-way candidate; this indicates that the shared bridge impedance still requires calibration. This is a successful CI build, not acoustic approval.

### A24. Correct Stulov force normalization across multi-string courses

Source: Stulov (1995), JASA 97(4), 2577–2585, DOI 10.1121/1.411912, Section V and Fig. 4 (pp. 2582–2583). The paper explicitly simulates the A3 medium hammer against one string of a three-string course. Its F0 is therefore a per-string contact coefficient. The former production code divided F0 by stringCount, erroneously constraining the summed hammer reaction to approximately the single-string force. The correction removes that division: each local string contact uses F0, total hammer force is the sum of all string forces, and stored hereditary free energy is summed per string. A Windows unit regression compares identical one- and three-string contacts and requires the initial total-force ratio to be near 3.0. This is a model-normalization correction, not a gain stage. Real hammer crown/contact distribution still requires instrument-specific measurement.

### A25. Dynamic finite-width hammer excitation

References:
- Chaigne & Askenfelt (1994), JASA 95(2), 1112–1118, DOI 10.1121/1.408459, Eqs. 4–5, pp. 1113–1114: hammer force is distributed over a finite spatial segment through a normalized spatial window g(x,x0), not concentrated at a mathematical point.
- Stulov (1995), “A Simple Grand Piano Hammer Felt Model,” Proc. Estonian Acad. Sci. Eng. 1(2), 172–182, DOI 10.3176/eng.1995.2.05, Table 1: hammer crown radii A0/A3/A6 = 17/11/5 mm.

Implementation: per-key radius is log-interpolated from those three anchors. With circular crown indentation u, contact half-width a=sqrt(2Ru-u²), 0<=u<=R. A uniform normalized contact window over [x0-a,x0+a] projects onto sinusoidal string mode n as sin(n*pi*x0/L)*sinc(n*pi*a/L). The centre displacement continues to define the Stulov felt compression; the spatial average shapes force transfer to the string modes. This is an explicit reduced-order approximation and not a measured felt pressure profile. Tests verify the three radius anchors, monotonic key profile, positive compression-dependent width, and the independent analytic sinc projection.


### A24. Finite-width piano damper modal dashpot

Production previously applied an instantaneous, mode-independent 18 s⁻¹ release damping increment. This has been replaced by a spatially distributed damper model. For each partial, S_k=½−cos(2kπx_d/L)sin(kπw_d/L)/(2kπw_d/L), and σ_d,k=c S_k/(μL)[2Z₀/(c+2Z₀)]², where Z₀=√(Tμ) and c=2Z₀s_d. Modal damping is 2m_k σ_d,k d(t). The damper contact fraction approaches 1 after note-off using an exact exponential with 15 ms time constant; note-on assumes the key action has already lifted it.

Provisional prior values transferred from the Unsampled Piano model: x_d/L=0.14, w_d=20 mm, s_d=0.1, and no damper above MIDI 86. These are not measurements of the target Estonia-Minion piano. Bank's thesis notes the difficulty and lack of empirical damper-characteristic data; target-specific release-envelope fitting is required. Regression tests cover the analytic pad average, partial dependence, exact time constant and disabled-damper case.

Sources:
- Unsampled Piano, “Dampers,” https://unsampled.mgth.fr/docs/parameters/dampers/ (model equations and provisional parameter priors).
- Balázs Bank, Piano Modeling thesis, §5.2.4, https://home.mit.bme.hu/~bank/thesis/pianomod.pdf (discusses physical damper modeling and calibration limitations).


### A25. MIDI CC64 sustain and half-pedal

The processor now consumes MIDI controller 64. Its normalized value P sets the released-note damper target to 1−P, allowing full sustain and intermediate half-pedal. The course uses exact exponential transitions with separate 5 ms lift and 15 ms fall time constants. A per-voice keyDown state ensures that pedal release re-engages only notes whose keys have been released. Regression tests validate the damper target transitions and compare actual JUCE processBlock late-release RMS with CC64 down versus no pedal.

Scope limits: key/action and pedal mechanical travel, sostenuto, una corda, felt bounce, and individual damper geometry remain unmodeled. These timings are transferred priors and require target-instrument calibration.

 
## Validation correction — Actions #49802565243

Windows configuration succeeded but the build stopped in PluginProcessor.cpp because JUCE 8 does not expose MidiMessage::controllerSustain as a class member. The MIDI controller number is the standardized literal 64. Replaced the unavailable symbol with the explicit CC64 number in commit 9f5fb77f9c2536a0fb415c3f245449e8465eca9a. No test was reached in run #49802565243; the corrected Windows run #49803364390 is pending. 


### A26. Longitudinal string-wave research and production gap

Current production strings contain transverse stiff-string modes only. Chabassier, Chaigne & Joly (2013), DOI 10.1121/1.4809649, model coupled transverse and longitudinal displacement fields with geometric strain; the small-slope coupling term is \(e=u_x+\frac12v_x^2\). Their model predicts phantom partials and precursors and transfers both transverse and longitudinal bridge forces. Bank & Sujbert (2005), DOI 10.1121/1.1868212, provide a modal treatment of longitudinal vibration generated by transverse motion and its relevance to low piano notes.

The production engine currently has no longitudinal modal coordinates or longitudinal soundboard/radiation port. A transverse-only cubic stiffness correction would not reproduce longitudinal resonances and must not be represented as a full solution. Planned architecture: energy-consistent coupled longitudinal/transverse modal coordinates, longitudinal damping based on evidence, and a longitudinal bridge-force path. Validate modal frequencies, energy exchange, phantom partial positions and measured bass-note spectra before enabling. No arbitrary frequency/gain injection.

Sources:
- Chabassier, Chaigne & Joly (2013), JASA 134, 648–665, DOI 10.1121/1.4809649; https://perso.ensta.fr/~touze/PDF/Batwoman/chabassier-jasa.pdf
- Bank & Sujbert (2005), JASA 117, 2268–2278, DOI 10.1121/1.1868212; https://doi.org/10.1121/1.1868212


## Windows Actions #356 failure analysis and half-pedal test correction — 2026-12-16

Run #356 (49803364390), source `9f5fb77f9c2536a0fb415c3f245449e8465eca9a`: Windows configure and Standalone/VST3 compilation passed. CTest passed 6/8. The sustain-pedal processor regression passed after holding CC64 beyond five seconds; top-register notes 105–108 were non-silent. The half-pedal mechanics test failed because its setup struck the course (damper contact=0) and then raised the target to 0.5, which is a damper fall, while the assertion incorrectly expected the lift time constant. The test now starts from the prepared fully seated damper (contact=1), lowers the contact target to 0.5, and checks the exact lift exponential; it then checks return to contact=1 against the separate fall exponential. The production model equations are unchanged by this test correction.

The actual twelve-note processor test measured 1123.19 ms per simulated second (real-time factor 1.12319), above the hard 1.0 gate. Six-note factor was 0.772401. The single-note MIDI render factor was 0.258451, A4 estimate 441.799 Hz, periodicity 0.998741, peak 0.292087 and RMS 0.0304987. These are signal-path diagnostics only; they do not establish timbre quality. The twelve-note gate remains failed. Next engineering step is to isolate the shared 1083-mode soundboard cost from the twelve active course solvers before making any stability or physical-parameter compromise. No release or listening candidate is approved from #356.


## Windows Actions #357 — 2026-12-16 — test correction confirmed, realtime gate still fails

Run #357 (49808404145), source `9edc0d8e83d4050f07d487847ed7820ab0fafd6f`: Windows 2022/MSVC configuration and Standalone/VST3 compilation passed. CTest passed 7/8. The corrected half-pedal lift/re-engagement regression passed, confirming that the prior failure was the test's reversed initial condition rather than a production time-constant defect. The sole remaining failure is the twelve-note processor realtime gate: measured render factor 1.11897 (1118.97 ms per simulated second), still above 1.0. Six-note factor was 0.770556; single-note factor was 0.264567. The processor render diagnostic measured A4 441.799 Hz and periodicity 0.998741; these do not establish piano timbre or acoustic realism. Since CTest failed, later diagnostics, packaging, artifact upload and release publication were skipped. No build artifact was produced or approved.

### Source optimization after #357

The hot modal loop previously recalculated `2 * modalMass * damperDecayRate` for every active string mode at every integration evaluation, although both factors are invariant after `prepare()`. The coefficient is now precomputed once per mode as `damperDampingCoefficient = 2 * modalMass * damperDecayRate`. The evaluator checks damper contact once and uses the original baseline damping directly when contact is zero; when contact is nonzero it applies the same coefficient multiplied by the current contact amount. This preserves the physical damping law and all modal counts, sample rates, and integration substeps; only invariant arithmetic is moved out of the sample loop. This is a performance hypothesis, not a measured improvement until the next Windows run. Next validation must compare the 12-note realtime factor and all mechanics/energy/convergence tests. No acoustic claim is made.


## Windows candidate #359 — 2026-12-16 — CI PASS / NOT LISTENING-APPROVED

- Actions: https://github.com/udjd2772/Gameand/actions/runs/49810140301
- Source commit: `fb9c59504c857926a01a88e1a290f12ef6ba2a6e`
- Windows 2022 / MSVC: Standalone and VST3 compiled; all **8/8 CTest suites passed**.
- Twelve-note processor gate: **0.76859×** realtime (768.59 ms per simulated second); separate post-test diagnostic: 0.773374×. Six-note gate: 0.54890×; separate diagnostic: 0.548668×.
- Single A4 processor diagnostic: estimated 441.799 Hz, periodicity 0.998741, peak 0.292087, RMS 0.0304987. These are signal-path measurements only, not timbre or acoustic validation.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49810140301/artifacts/17007576015), 71,512,672 bytes; SHA-256 `6011023283f419d1d3f64fe221b35821448b88cd7bedbedc148189bcc15d6851`.
- The PR-release step was skipped for this push-triggered run. This is an Actions artifact, not a published GitHub Release.
- **Verdict: engineering candidate only.** No acoustic validation or user listening approval. The diagnostic labels “FAILED pending … validation” in the test output denote unresolved product-validation gates, not failed CTest assertions.


## Soundboard/bridge regime and production-port audit — 2026-12-16

Source reviewed: `source/physics/ModalPiano.cpp`, `ModalPiano.h`, `CoupledPianoCourse.cpp`, and `PluginProcessor.cpp` at the current branch snapshot.

1. The radiation renderer advances all 1,083 global clamped-Ritz modes (up to 20 kHz), but the bridge displacement/velocity feedback port is accumulated from only the first 64 frequency-sorted modes. Re-evaluating the source's own generic plate constants gives mode 64 at 1,433.6067 Hz and mode 65 at 1,439.9779 Hz. This is a model cutoff, not a measured piano frequency.
2. Boutillon & Ege (2013), *Journal of Sound and Vibration* 332, 4261–4279, DOI [10.1016/j.jsv.2013.03.015](https://doi.org/10.1016/j.jsv.2013.03.015), describe an approximately 1.1 kHz transition from global/sub-plate behavior to localized inter-rib waveguides, with a 1–1.5 kHz transition zone. Their high-frequency local point impedance uses the three adjacent waveguides (Z_{i-1}+Z_i+Z_{i+1}), not an indefinitely extended homogeneous global-plate modal basis. The current 64-mode port cutoff sits inside that transition, while the global modal radiation bank continues to 20 kHz. This is a structural-model limitation; merely increasing the 64-mode count would not fix it.
3. In the production route, each note still has its own reduced bridge coordinate. It is coupled to the shared board through provisional constants (k_c=4.8\times10^5\,\mathrm{N/m}) and (c_c=2.5\,\mathrm{N\,s/m}). The course samples the shared board port once per output sample; its internal substeps hold that port state, and the reaction is applied to the board's next sample. This is a delayed, sample-held reciprocal approximation, not a simultaneous shared bridge/board solve.
4. `Soundboard::mobilityAt()` is a separate frequency-domain sum over the active modal bank; the production audio path does not use it to generate the time-domain bridge-port state. Its positive-conductance test therefore does not prove passivity or energy consistency of the production sample-held coupling.
5. No measured bridge transfer mobility, bridge attachment residues, actual rib spacing/guide lengths, named-board modal fit, or full production course+board energy ledger is present. The present spring/dashpot values and generic board constants remain provisional.

### Required next engineering gate

Do not tune these constants by ear or by output gain. First add a production-route regression that records course energy, board modal energy, interface spring energy and interface work over a lossless isolated strike; then quantify the energy residual and time-step dependence of the current sample-held port. In parallel, separate the soundboard into (a) a measured/validated low-frequency sub-plate model, (b) an explicit 1–1.5 kHz transition, and (c) a point-specific three-adjacent-waveguide high-frequency mobility model. The high-frequency radiation field must be derived from localized structural motion rather than reusing global plate modes by assumption. Preserve this as an unvalidated research branch until the passivity, convergence, mobility and pressure comparisons pass.

Additional evidence:
- Boutillon & Ege (2013) full paper: https://ppi-lms.polytechnique.fr/xavier.boutillon/Annexes/Boutillon2013.pdf
- Chaigne, Cotté & Viggiano (2013), JASA 133, 2456–2466, DOI [10.1121/1.4794387](https://doi.org/10.1121/1.4794387), report rib-spacing-driven localization and bridge spatial filtering: https://pubmed.ncbi.nlm.nih.gov/23556610/
- Miranda Valiente, Squicciarini & Thompson (2024), JASA 155, 3213–3232, DOI [10.1121/10.0025925](https://doi.org/10.1121/10.0025925), compare soundboard models and their influence on string vibration: https://pubmed.ncbi.nlm.nih.gov/38742965/


## External production-port energy-ledger correction — Windows candidate #362 pending

Source commits:
- `da30de867630692ee4258a27cf3d1c9b42310a66`: `CoupledPianoCourse::storedEnergyJoules()` now includes the recoverable interface-spring potential when the course uses the production external shared-board port and has no private board modal bank.
- `0792e131ee9a18a08d5cbd53293071378ea2f851`: corrected the class-level architecture comment to describe the sample-held external board port accurately; the production coupling is reciprocal in force routing but is not a measured simultaneous mobility solve.
- `d423b59063af05bc2d849607912dc088e91da3dc`: added a regression that holds the external board port at 1 mm displacement with the course otherwise at rest and checks the exact spring energy (E=\frac12 k_c\Delta x^2). With the current provisional (k_c=480,000\,\mathrm{N/m}), the expected stored energy is 0.24 J.

This fixes an energy-accounting omission in the diagnostic API; it does not change the audio render equations or establish production-port passivity. The external board's own modal energy is still outside the course-only energy function. A full coupled energy residual and substep-convergence test remain required.

**Windows Actions #362:** https://github.com/udjd2772/Gameand/actions/runs/49812807150 — pending on source head `d423b59063af05bc2d849607912dc088e91da3dc`. Do not claim the regression or build passes until CTest completes. The previous #359 remains the latest completed Windows candidate.


## Corradi et al. (2017) grand-piano soundboard validation source

- Reference: R. Corradi, S. Miccoli, G. Squicciarini and P. Fazioli, *Applied Acoustics* 125 (2017), 113–127, DOI 10.1016/j.apacoust.2017.04.010.
- Author postprint: https://re.public.polimi.it/retrieve/e0c31c0a-c6ac-4599-e053-1705fe0aef77/20160514-postprint.pdf
- Instrument: Fazioli F278 grand piano; measurements at free-board, bridge-glued and rim-attached manufacturing stages.
- Useful reported evidence: 52/39/34 identified modes at stages 1/2/3, respectively, to 450/386/348 Hz; Stage-3 damping ratios 0.8–2.8%; bridge point mobility measured at G3 bridge location; FEM bridge mobility agrees with measurements to 4 kHz.
- The model explicitly includes variable thickness, ribs, bridge gluing, crown/residual stress, rim attachment and manufacturing sequence. This supports a physically detailed structure over a single homogeneous rectangle.
- Limitation: different piano and geometry from the current generic board; the PDF postprint is CC BY-NC-ND 4.0 and does not provide raw broadband FRF arrays. Do not copy/adapt figures or claim the current model is fitted to F278.
- Detailed findings and first-20 Stage-3 modal data are recorded in [BRIDGE_PORT_AUDIT_2026-12-16.md](BRIDGE_PORT_AUDIT_2026-12-16.md).


### Additional soundboard mobility audit finding — resolved before Windows candidate #366

The original audit found that the time-domain soundboard bank used per-mode loss factors (0.064 for its first mode and 0.025 for higher modes), while `Soundboard::mobilityAt()` hard-coded 0.02 for every mode. This inconsistency was corrected by commit `52434876ca913f5bd3712b36309c6dd40e8a2fdf`, which uses each prepared `mode.lossFactor`; commit `c05a7691060008f2654f083f06242ec49996ae31` added an independent full-complex response reconstruction regression. Windows candidate #366 (run [49814096214](https://github.com/udjd2772/Gameand/actions/runs/49814096214)) completed the Windows Standalone/VST3 build and passed 8/8 CTest suites.

The 0.00075–0.00120 s/kg mean-conductance window remains a generic scalar sanity envelope, not a measured complex-FRF fit. The code/test consistency defect is resolved; measured point-specific mobility calibration is still open. See `docs/BRIDGE_PORT_AUDIT_2026-12-16.md`.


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


## A8. Complete modal coverage in the reciprocal soundboard bridge port — 2026-12-16

**Research/design basis:** the reduced soundboard modal expansion used by the renderer represents the board state as a sum over its retained mode shapes. A port displacement or velocity derived from that state must use the same retained basis at the queried point; an arbitrary index cutoff changes the represented mechanical subsystem. This is a consistency requirement of the modal expansion, not a claim that any one paper specifies this software's eight-zone implementation.

**Source finding:** the production soundboard advanced and radiated all 1,083 retained modes but returned bridge displacement/velocity to the courses from only the first 64. The feedback port therefore did not represent the same modal state as the output renderer.

**Code/test:** `source/physics/ModalPiano.h/.cpp` now tracks queried bridge zones and reduces every active mode at those requested locations. `tests/physics/ModalPianoTests.cpp` independently computes the first-sample impulse displacement from the full sum `F/Fs^2 * sum(phi_i^2/m_i)` and compares it with the port output.

**Change reason:** remove a non-physical, unvalidated 64-mode cutoff while avoiding the unnecessary cost of reducing all eight spatial ports when only a few are connected to active voices.

**Observed result:** source-level behavior and regression expectation are established. Windows compilation/CTest for source head `3b4b18aaabefd1d5395d90afe6414d8a074863c8` is tracked by Actions run `49818282803`; do not mark as passed until the run completes. Even after CI, this change does not validate passivity, simultaneous coupling, measured mobility, or acoustic quality. The one-sample stagger and generic uncalibrated board parameters remain open limitations.

## A9. Bridge–soundboard interface dashpot power invariant — 2026-12-16

**Physical principle:** a linear viscous interface element with relative velocity `v_r = v_bridge - v_board` and damping coefficient `c >= 0` dissipates `P_d = c*v_r^2`, which cannot be negative. The spring component stores `0.5*k*(x_bridge-x_board)^2` and is not dissipation.

**Implementation:** `CoupledPianoCourse::evaluate()` now returns relative velocity from the same state as the interface force. The final substep's relative velocity is retained and exposed with the local dissipated-power diagnostic `bridgeContactDissipationWatts()`.

**Regression:** the external shared-board port test compares the reported power against `c*v_r^2` for nonzero damping and moving-board velocity; the existing external spring-energy test remains separate.

**Scope limitation:** this local invariant does not close the full discrete energy balance across the sample-held external board port. It does not validate measured bridge mobility, board radiation, or acoustic quality. The complete coupled passivity and convergence audit remains open.

## A10. Soundboard calibration and energy-consistent coupling research — 2026-12-17

### Published evidence reviewed

- Miranda Valiente, Squicciarini & Thompson (2024), “Influence of soundboard modelling approaches on piano string vibration,” *JASA* 155(5), 3213–3232, DOI [10.1121/10.0025925](https://doi.org/10.1121/10.0025925). The study compares a full finite-element soundboard, a five-mode reduced modal model, a Kelvin–Voigt equivalent and a rigid boundary. It reports that soundboard dynamics affect string decay, bridge force and radiated board vibration. Implication: mode count alone is not a quality metric; a reduced model must be fitted and compared by bridge mobility/force and decay observables. The current generic 1,083-mode plate is not calibrated to this paper's test object.
- Corradi, Miccoli, Squicciarini & Fazioli (2017), “Modal analysis of a grand piano soundboard at successive manufacturing stages,” *Applied Acoustics* 125, 113–127, DOI [10.1016/j.apacoust.2017.04.010](https://doi.org/10.1016/j.apacoust.2017.04.010). The study uses experimental modal analysis to update a finite-element board model and compares bridge point mobility with experiment, reporting agreement up to 4 kHz. Implication: calibrate the board with measured point mobility magnitude and phase, and account for bridges, ribs, crown/residual stress and boundary condition. Do not treat a generic clamped orthotropic rectangle as an instrument-specific board.
- Chabassier, Chaigne & Joly (2013), “Modeling and simulation of a grand piano,” *JASA* 134(1), 648–665, DOI [10.1121/1.4809649](https://doi.org/10.1121/1.4809649). The global model couples damped stiff strings, nonlinear hammer contact, an orthotropic Reissner–Mindlin soundboard and acoustic radiation; the discrete equations use energy-preserving schemes and Schur-complement/Lagrange-multiplier coupling. Implication: the current sample-held port is a provisional real-time approximation, not equivalent to the paper's energy-preserving global scheme. A power/work ledger and synchronized coupling are mandatory before claiming passive global interaction.
- Chaigne, Cotté & Viggiano (2013), “Dynamical properties of piano soundboards,” *JASA* 133(4), 2456–2466, DOI [10.1121/1.4794387](https://doi.org/10.1121/1.4794387). Experimental observations show that rib-spacing irregularity can localize board velocity patterns and the bridge can spatially filter the effective vibrating area. Implication: uniform plate modes and eight coarse bridge zones are only a generic approximation; future geometry and port residues should represent rib/bridge heterogeneity.

### Relevance to the present source

The current renderer advances 1,083 clamped orthotropic plate modes, applies forces through eight bridge zones, and uses reciprocal spring/damper force routing with a one-sample-held external board state. The model currently lacks measured point-mobility magnitude/phase fits, an instrument-specific rib/bridge geometry, and a synchronized global energy-preserving update. More modes do not repair incorrect modal masses, residues, damping, spatial shapes or port phase. The next calibration target is complex bridge mobility over frequency at several bridge locations; fit frequency, residue/modal mass and loss jointly, then validate withheld positions/frequencies. The global coupling test must separately account for stored energy, internal damping, interface spring energy, dashpot dissipation and discrete port work.

### Performance work guardrail

The 2026-12-17 optimization moves sparse requested-zone bit decoding outside the 1,083-mode loop. It changes neither modal coefficients nor retained modes. The next Windows benchmark must compare exact numerical outputs within a tight floating-point tolerance and repeat 6-/12-note timing. It is not accepted as a performance improvement until measured.

## A11. Instrument-specific soundboard modal basis — 2026-12-17

**Published evidence reviewed**

- Berthaut, Ichchou & Jézéquel (2003), “Piano soundboard: structural behavior, numerical and experimental study in the modal range,” Applied Acoustics 64, 1113–1136, DOI 10.1016/S0003-682X(03)00065-3. Experimental modal analysis is compared with detailed FE and analytical representations. The abstract reports good frequency- and spatial-domain agreement for the numerical model and notes that the complex structure exceeds the analytical model's capabilities. Source: https://www.sciencedirect.com/science/article/pii/S0003682X03000653.
- Corradi et al. (2017), “Modal analysis of a grand piano soundboard at successive manufacturing stages,” Applied Acoustics 125, 113–127, DOI 10.1016/j.apacoust.2017.04.010. The model includes rib/bridge gluing, crown and residual stresses; experimental modal data update material properties. Bridge point mobility is compared with measurements, with reported agreement up to 4 kHz. Source: https://www.sciencedirect.com/science/article/pii/S0003682X17303444; author postprint: https://eprints.soton.ac.uk/408405/1/20160514_postprint.pdf.

**Source-to-code finding:** `Soundboard::prepare()` currently creates a generic clamped orthotropic rectangular-plate Ritz basis and maps it to eight coarse bridge zones. It does not contain instrument-specific rib, bridge, rim/support, crown, residual-stress or frame geometry. The existing first six generic modes differ from the Suzuki comparison values recorded in `ModalPianoTests.cpp`; because the measurement configurations are not established as identical, this is a calibration warning rather than a direct numerical error metric.

**Decision:** reject frequency-only hand tuning and arbitrary added modes. A replacement must be tied to a specified measured piano/configuration or a reproducible geometry-informed reduced FE/substructure model. Fit complex bridge mobility across several bridge positions, including magnitude and phase; jointly validate mode shapes, residues/modal masses, damping and radiation transfer on held-out data.

**Current limitation:** the current generic board remains a provisional baseline. This source review does not establish that it reproduces a real grand-piano soundboard. No acoustic acceptance is implied.


## A12. Soundboard crown and string-downbearing prestress — 2026-12-17

**Source:** Mamou-Mani, Frelat & Besnainou (2008), “Numerical simulation of a piano soundboard under downbearing,” *JASA* 123(4), 2401–2406, DOI 10.1121/1.2836787. PubMed: https://pubmed.ncbi.nlm.nih.gov/18397042/.

**Published finding:** the FE model includes ribs, bridges and crown; string downbearing is represented using prestress theory. Linear and nonlinear prestress calculations are compared, and the study evaluates downbearing effects on modal frequencies and mobility, including the influence of initial crown.

**Source-to-code finding:** the current production board is a generic clamped orthotropic rectangular-plate Ritz model. It has no crown geometry, string-downbearing load field, prestressed equilibrium solution or prestress-dependent tangent stiffness.

**Engineering decision:** do not approximate prestress by manually shifting a few modal frequencies. A geometry-informed replacement must obtain the prestressed equilibrium (or consume a measured modal basis explicitly identified with the target instrument's stringing/downbearing state) before modal reduction. Modal shapes and bridge mobility must be revalidated after prestress.

**Status:** research/design requirement only. No source physics was changed by this review, and it does not imply acoustic validation.


## A13. Rim-sensitive low modes and frequency-regime soundboard structure — 2026-12-17

**Sources**
- H. Suzuki (1986), JASA 80(6), 1573–1582, DOI [10.1121/1.394321](https://doi.org/10.1121/1.394321).
- X. Boutillon & K. Ege (2013), DOI [10.1016/j.jsv.2013.03.015](https://doi.org/10.1016/j.jsv.2013.03.015).
- R. Corradi, S. Miccoli, G. Squicciarini & P. Fazioli (2017), Applied Acoustics 125, 113–127, DOI [10.1016/j.apacoust.2017.04.010](https://doi.org/10.1016/j.apacoust.2017.04.010); author postprint: https://files01.core.ac.uk/download/83102175.pdf.
- P. Miranda Valiente, G. Squicciarini & D. J. Thompson (2024), DOI [10.1121/10.0025925](https://doi.org/10.1121/10.0025925).

**Published findings:** Suzuki's Steinway Model L board (with rim, without strings/cast-iron frame) has reported low resonances 49.7, 76.5, 85.3, 116.1, 135.6 and 161.1 Hz; the 85.3 Hz feature is sensitive to rim loading/damping. Separately, Corradi et al. measured a Fazioli F278 through manufacturing stages: stage-2 first six modes are 11.9, 19.0, 28.2, 32.9, 47.9, 50.5 Hz, while stage-3 assembled-on-frame first six are 43.1, 46.0, 60.8, 65.7, 75.7, 81.3 Hz. These are different instruments and configurations and are not interchangeable per-mode targets. The Corradi study explicitly shows that manufacturing stage/boundary condition changes low modes and bridge mobility; its FE model accounts for ribs, bridges, crown and residual stresses. Boutillon & Ege describe a coupled-subplate low-frequency regime and a three-neighboring-inter-rib-waveguide high-frequency regime. Miranda Valiente et al. show that soundboard representation affects string decay and bridge force.

**Source-to-code finding:** the current generic clamped-Ritz bank reports first six frequencies 61.6369, 112.228, 119.313, 169.904, 188.477 and 206.240 Hz. It has no dynamic rim/case generalized coordinates, no bridge-separated sub-plate topology, and no explicit three-adjacent-waveguide high-frequency model. Cross-study frequency differences are a structural-model warning, not a direct error vector: the reference pianos, geometries, strings/frame state and modal shapes differ.

**Engineering decision:** reject global rigidity/density retuning against another piano's frequency list and reject isolated synthetic rim oscillators. Develop a geometry-informed coupled rim/case + sub-plate low-frequency system and a power-consistent local three-waveguide high-frequency system. Fit/validate against one consistent instrument dataset using complex bridge mobility, mode shapes, modal residues/masses, damping and radiation. Retain FP64 and all 1,083 active states during development; avoid double-counting at the regime crossover.

**Code/test surface:** `source/physics/ModalPiano.cpp`, `source/physics/ModalPiano.h`, `tests/physics/ModalPianoTests.cpp`, `tests/processor/PhysicsComponentProfileTests.cpp`, and future rim sensitivity, low-mode shape, complex mobility, waveguide dispersion/crossover and radiation tests.

**Status:** research-backed design gate only. No physical source behavior changed by the literature audit. The modal test now prints Suzuki and Corradi datasets separately and labels them as context, not one-to-one calibration targets. Detailed specification: [SOUNDBOARD_REGIME_REDESIGN_2026-12-17.md](SOUNDBOARD_REGIME_REDESIGN_2026-12-17.md).


## A14. Complete stiff-string PDE, inharmonic spectrum and production code map — 2026-12-19

**Primary sources**
- X. Gràcia and T. Sanz-Perela, “The wave equation for stiff strings and piano tuning,” Reports@SCM 3(1), 1–16 (2017), [institutional handle](https://hdl.handle.net/2117/101752), Eqs. (3), (8), (14)–(16).
- J. A. Kemp, “On inharmonicity in bass guitar strings with application to tapered and lumped constructions,” SN Applied Sciences 2, 636 (2020), [DOI 10.1007/s42452-020-2391-2](https://doi.org/10.1007/s42452-020-2391-2), Eq. (7).
- C. Karp, “The Inharmonicity of Strung Keyboard Instruments,” Acustica 60 (1986), [paper](https://loopholes.blog/wp-content/publications/Karp-Inharmonicity-1986.pdf).

**Governing equations**
\[
\mu y_{tt}=Ty_{xx}-EI_Ay_{xxxx}-2\mu\sigma_0y_t+2\mu\sigma_1y_{xxt}+p_{\rm ext}(x,t).
\]
For ideal pinned ends, \(y(0)=y(L)=y_{xx}(0)=y_{xx}(L)=0\), \(k_n=n\pi/L\), and
\[
\omega_n^2=(T/\mu)k_n^2+(EI_A/\mu)k_n^4,\quad B=\pi^2EI_A/(TL^2).
\]
The full spectrum is \(f_n=n f_\circ\sqrt{1+Bn^2}\), with \(f_\circ=(2L)^{-1}\sqrt{T/\mu}\). Since \(f_1=f_\circ\sqrt{1+B}\), the same spectrum relative to actual fundamental is \(f_n=nf_1\sqrt{(1+Bn^2)/(1+B)}\).

**Boundary and code mapping**
- Pinned closed form is not the clamped-end solution. The active production course adds bridge coordinate \(y=(x/L)x_b+\sum q_n\sin(n\pi x/L)\); full coupled poles can differ from isolated string basis frequencies.
- CoupledPianoCourse::prepare: direct physical modal frequency calculation, production \(\sigma_0+\sigma_1k_n^2\) damping, finite-pad modal damper and bridge coupling.
- CoupledPianoCourse::stringAtStrike: bridge-shape coordinate plus modal displacement.
- PianoScale::tensionForFundamental: inverse of the first-partial stiff-string relation.
- ModalString::prepare: actual-fundamental-normalized B spectrum and conversion \(EI_A=BTL^2/\pi^2\).
- ModalString::renderBridgeForce: geometric tension term \(\Delta T=EA\sum k_n^2q_n^2/4\), absent from active CoupledPianoCourse rendering path.
- Production PDE \(\sigma_1\) has units m²/s; ModalString's coefficient multiplying \(\omega_n^2\) has units s and is a distinct loss prior.

**Limits:** uniform string, constant \(T,\mu,EI_A\), Euler-Bernoulli bending, pinned ends and small transverse motion. Wound-string mass distribution, compliant supports and full course/bridge/board poles need separate modelling and calibration. No acoustic acceptance follows from the derivation.


## A15. Piano mensure and 88-note average inharmonicity reference — 2026-12-19

**Sources**
- J. Engelbrecht, A. Mägi and A. Stulov, “Grand Piano Manufacturing in Estonia: The Problem of Piano Scaling,” *Proc. Estonian Acad. Sci. Eng.* 5(2), 155–167 (1999), [DOI 10.3176/eng.1999.2.06](https://doi.org/10.3176/eng.1999.2.06), especially Eqs. (1)–(15), Table 1, pp. 155–163.
- Anthony Willey, RPT, 2020-07-06 13:06 Best Answer, [PTG Pianotech thread](https://my.ptg.org/communities/community-home/digestviewer/viewthread?GroupId=43&MessageKey=8a9b4611-cf64-41ce-9334-5426aa073960&CommunityKey=6265a40b-9fd2-4152-a628-bd7c7d770cbf&tab=digestviewer), Best Answer values at lines 294–397 / duplicated 477–575 in the public rendering.

**Findings and equation mapping**
- Engelbrecht et al. present an 88-note Parlour mensure and equations for per-string tension \(T=(2fL)^2\mu\), density/core diameter selection, choir transition tension smoothing, and wound-string mass. Table 1's sigma is a relative tensile-stress ratio, not inharmonicity B.
- Willey provides the 88-note sequence A0–C8, described expressly as a smooth idealized curve based on average parameters from multiple pianos he measured, not as the measured values of any single piano.
- Willey's partial equation \(F_n=F_0 n\sqrt{1+B n^2}\), with \(F_1=F_0\sqrt{1+B}\), is algebraically equivalent to \(F_n=F_1 n\sqrt{(1+B n^2)/(1+B)}\).

**Files and code surface**
- Full research note and 88 row MIDI/pitch mapping: PIANO_SCALING_AND_WILLEY_INHARMONICITY_DATA.md.
- Machine-readable reference series: data/anthony_willey_88_B_A0_C8.csv.
- Existing per-key mensure: source/physics/PianoScale.cpp, explicitly attributed to an Estonia-Minion scale, not to the Parlour table.
- Production stiffness construction: source/PluginProcessor.cpp uses steel core diameter and an assumed Young's modulus to obtain bending rigidity; the Willey average series is not currently a PianoScaleEntry runtime field.

**Decision:** retain Parlour and Estonia-Minion as distinct sourced scale datasets; retain the Willey curve as a non-authoritative generic B prior for future comparisons. Do not overwrite or silently blend measured/calculated per-instrument geometry with the generic averaged curve. No physics parameters or runtime behavior changed by this documentation task.
