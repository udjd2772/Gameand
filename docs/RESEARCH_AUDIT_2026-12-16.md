# Piano model implementation audit — 2026-12-16

This note records two implementation references examined while rebuilding the coupled course and body model. It is an engineering design record, not a claim that the current prototype reproduces an acoustic piano.

## 1. Pianolib is a research reference, not a drop-in dependency

Castera and Chabassier's 2024 Pianolib paper identifies the source repository as:

- https://gitlab.inria.fr/pianotouch/pianolib
- License: GPLv3, as stated in the paper's data-availability statement.
- Paper: G. Castera and J. Chabassier, “Pianolib, C++ toolbox for piano simulation,” ESAIM: M2AN (2024).

The repository is therefore not to be copied into Gameand or linked as an ordinary permissive library without an explicit project-wide GPL compatibility decision. The correct next step is to study the published equations and numerical methods, record provenance, and independently implement only where the project architecture and licensing permit.

The paper and accompanying research describe a coupled nonlinear piano model with energy-aware discretization. The full physical model is not equivalent to a small bank of uncoupled string and plate oscillators. Relevant implementation principles include:

- maintain a global mechanical energy balance across contact and structural coupling;
- model string stiffness and nonlinear effects without silently replacing them with artificial harmonic sources;
- treat hammer/string contact as a dissipative nonlinear interaction;
- couple strings and the soundboard at their actual bridge boundary;
- keep the numerical update stable under the chosen time discretization.

Primary reference:
https://www.esaim-m2an.org/articles/m2an/pdf/2024/05/m2an230209.pdf

## 2. Bridge model must be identified from mobility data

Girard and Chatziioannou (2026), “Modal parameter extraction from measured bridge admittance towards finite-difference time-domain simulations,” Proc. Mtgs. Acoust. 61, 035001, DOI 10.1121/2.0002351, describes extracting bridge modal parameters from a measured impulse response using filter diagonalization, then using those modes as a moving boundary in a time-domain string simulation.

The engineering consequence is important: arbitrary bridge mass, resonance frequency, stiffness, and damping values cannot be presented as a piano bridge model. The bridge subsystem needs a measured driving-point or transfer mobility/admittance dataset, with the measurement point, direction, boundary conditions, and piano identity retained as provenance. The fitted modal model must be passive and must preserve the sign and phase of the measured response.

Reference:
https://doi.org/10.1121/2.0002351

## 3. What this means for the current Gameand code

The current CoupledPianoCourse remains an isolated mechanical prototype. It contains a shared hammer, one to three stiff-string modal sets, a moving bridge coordinate, and a provisional single bridge oscillator. It does not yet contain a measured bridge admittance, a validated soundboard, acoustic radiation, or a calibrated felt hysteresis model. It is not connected to PluginProcessor and must not be treated as the active piano engine.

The recent regression suite verifies:
- one-, two-, and three-string course allocation;
- modal frequencies against an independently evaluated stiff-string dispersion relation;
- bounded energy variation in a lossless numerical case;
- net energy reduction in a separately damped case.

These are necessary mechanics checks, not acoustic acceptance. The recent numerical gate adds explicit internal time-step refinement and compares the resulting bridge-velocity trajectories. Even a successful convergence regression only establishes that the discretized prototype approaches a stable numerical trajectory; it does not establish that its parameters or output match a real piano.

## 4. Required data and acceptance gates before active integration

1. Obtain or derive a documented bridge mobility dataset with measurement provenance and compatible licensing.
2. Fit a passive multi-mode bridge admittance and verify its frequency response, impulse response, and positive-real/passivity behavior.
3. Couple every string in a one-, two-, or three-string course through the same physical bridge boundary, including the feedback force on each string.
4. Fit hammer felt parameters against measured force/compression or force/time data; include a history-dependent state and account for dissipated energy.
5. Use a soundboard model with documented geometry/material/modal data, including ribs and bridge heterogeneity or a validated reduced-order representation.
6. Derive radiation from soundboard surface motion and validate against an independent microphone or sound-power reference.
7. Only then replace the legacy active MIDI chain. Before any listening candidate, compare low-, middle-, and high-register renders for pitch, partial frequencies, spectral envelope, attack, decay, pressure level, discontinuities, and CPU cost.

Until these gates are met and the user approves the sound, every build remains a failed project build regardless of CI status.


## Suzuki soundboard reference and candidate #254 damping prior

Suzuki (1986), JASA 80(6), 1573–1582, DOI 10.1121/1.394321, measures a Steinway Model L soundboard with rim and brace but without cast-iron plate or strings. The first six resonances are 49.7, 76.5, 85.3, 116.1, 135.6 and 161.1 Hz; 85.3 Hz is a rim resonance. The first-mode loss factor is 0.064; higher modes are 0.02–0.03. Radiation efficiency is poor below 80 Hz and rises through 1–1.6 kHz. Candidate #254 applies the measured loss factors provisionally to the current modal board and exposes the resulting T60. It does not yet model the rim resonance or the measured frequency-dependent radiation efficiency.

## Boutillon & Ege high-frequency model constraints

Boutillon & Ege (2013), JSV 332, 4261–4279, DOI 10.1016/j.jsv.2013.03.015, shows the global-plate to inter-rib waveguide transition around 1.0–1.5 kHz. The high-frequency local response at a point is the impedance sum of the central and two adjacent waveguides, whose lengths and widths differ. The production global Ritz basis does not yet implement this regime; a single-guide-only model is insufficient.


## Retrospective implementation and Windows validation update — 2026-12-16

The source has progressed from the earlier isolated course prototype described in section 3 to an active 12-voice production MIDI route. Each voice now uses one shared-hammer 1/2/3-string `CoupledPianoCourse`; course bridge force is routed to a shared 1,083-mode clamped orthotropic Ritz board with eight bridge zones and a complex baffled-front-face Rayleigh transfer. The production board coupling is still one-way and the mechanical/radiation parameters remain provisional. See [PRODUCTION_COURSE_INTEGRATION_AUDIT.md](PRODUCTION_COURSE_INTEGRATION_AUDIT.md).

Windows run [#271](https://github.com/udjd2772/Gameand/actions/runs/49701838913), source SHA `bc66ed6e6726455dc8a7abf625a68c169c6cdd3e`, passed Standalone/VST3 build and 8/8 CTest suites. Actual JUCE processor A4 measured 440.311 Hz (periodicity 0.998856); twelve-note short-run real-time factor was 0.876374. The previous #269 run failed at 1.073. This establishes a runner-specific short-run performance improvement, not calibrated piano sound or sustained polyphony.

The #271 board diagnostic reported first generic modes 61.6369, 112.228, 119.313, 169.904, 188.477, 206.24 Hz, versus Suzuki Model L values 49.7, 76.5, 85.3 (rim), 116.1, 135.6, 161.1 Hz. Because the reference board has rim/brace boundary conditions and the current plate is a generic Ritz approximation, these are not like-for-like fitted values. They are evidence that named-piano modal calibration is still required. The estimated 1.5 m pressure (peak 0.0322735 Pa, RMS 0.0025969 Pa in the integration diagnostic) is not calibrated SPL.

Performance changes at the latest hot loop precompute the real and imaginary radiation output scales, folding sample-rate and angular-frequency factors into coefficients while retaining both complex Rayleigh terms. See commits `c2eaee8` and `bc66ed6`. Full chronological report: [ENGINEERING_REPORT_2026-12-16.md](ENGINEERING_REPORT_2026-12-16.md).

**Verdict remains FAILED / NOT ACCEPTED FOR LISTENING.** CI success does not demonstrate an acoustic piano; the user has not approved the output.
