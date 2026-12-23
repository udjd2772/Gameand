# Gameand current engine architecture

## Product and execution boundary

Gameand is a Windows x64 JUCE Standalone/VST3 instrument. The host calls the audio processor; MIDI note events are dispatched inside `processBlock`. Key-dependent physical parameters and the soundboard eigenbasis are prepared before real-time rendering. The active mechanical state and audio calculations use FP64; conversion to the host sample type occurs at the output boundary.

## Signal and mechanics path

```text
MIDI note / velocity / note-off
           |
           v
88-key prepared physical course cache
           |
           v
shared hammer + felt contact
           |
           v
one-, two- or three-string stiff-string course
           |
           v
course bridge coordinate and reaction force
           |
           v
8-zone simultaneous board/course port solve
           |
           v
shared 2-D orthotropic soundboard
           |
           v
surface velocity -> baffled front-face radiation -> JUCE output
```

Each note uses one `CoupledPianoCourse` with a shared hammer and the string count specified by the per-key scale table. The string model includes bending stiffness and frequency-dependent losses. Hammer/felt contact uses a nonlinear compression law with a hereditary memory term. Release and damper behavior are still approximations and need instrument-specific calibration.

## Scale and per-key preparation

`PianoScale.cpp` supplies an 88-note A0–C8 mensura based on the published Estonia-Minion grand scale. The processor derives a pitch-constrained effective tension from speaking length, linear density and core bending rigidity. Per-string unison offsets are supplied separately by `PianoUnisonTuning`; they are synthetic register-dependent tuning values, not measured offsets from the target instrument. The generic Anthony Willey average-B data is retained as reference data and is not automatically applied to runtime parameters.

The 88 prepared course parameter sets are built in `prepareToPlay`, not on MIDI note-on. The note-on path selects a prepared course, copies its initial state, and applies the hammer strike velocity.

## Two-dimensional orthotropic soundboard

### Finite-element basis

`CoupledOrthotropicPlateEigenmodes.h` builds a two-dimensional Kirchhoff–Love plate model. Each mesh node has four C1 Hermite degrees of freedom:

- transverse displacement (w);
- slope (w_x);
- slope (w_y);
- mixed derivative (w_{xy}).

`OrthotropicKirchhoffPlateElement.h` assembles the full orthotropic bending tensor, including the coupling terms. The current production mesh is 8×6 elements over 1.70 m × 1.30 m, with 252 full degrees of freedom and 140 free degrees of freedom after the current clamped-perimeter constraints. The generic spruce material inputs and uniform material-axis angle are configuration values, not measurements of a named instrument.

### Generalized eigenproblem

The offline assembly forms the symmetric stiffness and consistent mass matrices and solves

[
K\phi_m=\lambda_m M\phi_m,\qquad f_m=\frac{\sqrt{\lambda_m}}{2\pi}.
]

Eigenvectors are normalized with respect to (M). The production request is 48 modes at 48 kHz; sample-rate-specific preparation retains only modes below the configured 0.45 sample-rate cutoff. The current 140-free-DOF production mesh uses the direct dense FP64 generalized solver. Systems above 512 free DOFs use sparse shift-invert on K⁻¹M: a natural-order FP64 banded Cholesky factor of the assembled stiffness matrix applies the inverse, a configurable deterministic start block is K-orthogonalized, and the block-expanded K-inner-product Krylov basis is fully reorthogonalized. The exact repeated-spectrum regression uses a three-vector block for triply repeated eigenvalues. The larger 660-free-DOF plate path uses a four-vector block and raises its basis cap to at least ten times the requested mode count (bounded by the matrix dimension) to retain sufficient expansion depth. The full symmetric QᵀMQ matrix is diagonalized to recover the largest reciprocal eigenvalues (the lowest generalized frequencies), including independent directions within repeated eigenspaces. The returned vectors are M-normalized and their true generalized residuals are recomputed against the original sparse K/M operators. The actual bandwidth is derived from the CSR sparsity pattern rather than hardcoded. Both solver routes and mesh assembly run during preparation, not in the audio callback. The 16×12 nested-grid regression exercises the 660-free-DOF sparse path and checks independently recomputed K/M residuals and min-max eigenvalue ordering. The corrected Stage 50 path passed Windows CTest on Push #1105 (run 50728024497): 48 refined-grid modes, maximum relative generalized residual 2.8431861e-7, mass-norm error 1.54543045e-13, mass-orthogonality error 2.32911510e-8, and maximum refined/coarse eigenvalue increase -1.02058925e-3. These numerical results validate the tested eigensolve, not a measured piano.

### ZOH modal dynamics and bridge ports

Each retained mode is a damped second-order oscillator. The board uses the exact zero-order-hold state transition for a force held constant over one output sample, propagating (q_m) and (v_m) together. Eight bridge ports project the same mode shapes used by rendering.

The simultaneous course/board coupling solves the eight-zone force residual (R(F)=G(F)-F) by replaying every active course from the same pre-sample state. An 8×8 inverse residual Jacobian is initialized to (-I) when no valid approximation is available, then updated by a good inverse-Broyden rank-one formula from successive force and residual differences; this retains cross-port sensitivities without finite-difference course replays. For consecutive samples with the same active course/contact set, the converged inverse-Jacobian approximation is retained and used as the next sample's initial approximation. Note admission/retrigger/voice stealing, Note Off, sustain-pedal changes, voice retirement, or any failed solve invalidates it, so the next solve restarts from (-I). Candidate steps remain constrained by the existing local trust bound, with scalar Anderson and ordinary Picard updates retained as fallbacks. The 32-iteration ceiling and (10^{-13}) relative force-residual tolerance are unchanged. This warm start changes only the numerical iteration history, not the residual equation or physical state transition. Windows verification of sustained 256-voice convergence is pending; do not treat the algorithm change as accepted before the new run completes.

Three interface values must remain distinct:
1. midpoint displacement ((q_n+q_{n+1})/2), supplied to the course/board implicit sample solve;
2. interval-average velocity ((q_{n+1}-q_n)/\Delta t), conjugate to a force held over that interval and used for work accounting;
3. physical endpoint velocity (v_{n+1}), projected from the propagated modal velocity state.

For mass-normalized modes the stored energy is (E_m=\tfrac12(v_m^2+\omega_m^2q_m^2)). The interval input work and damping loss are computed from the same state transition. Endpoint velocity is not substituted for interval-average power velocity.

### Radiation

The current board output integrates the area-averaged surface velocity using plate mode shapes and a 12×10 quadrature. A baffled front-face monopole approximation and propagation-delay history produce a far-field pressure estimate. It is an engineering radiation model, not a calibrated microphone transfer or room model.

## Verification and limitations

The production plate regression checks the coupled basis, generalized residual, mass normalization, orthogonality, modal response, midpoint/velocity port maps, exact interval work and decay. The JUCE processor regression checks actual MIDI rendering and A4 source-side pitch. Windows PR #1014 and Push #1013 both passed the Standalone/VST3 build and all 19 CTests.

Remaining work includes instrument-specific geometry and modal calibration, measured bridge mobility, realistic rim/rib/bridge constraints, hammer and damper measurements, full acoustic radiation and room response, and listening assessment. No green CI status can replace those gates.

## Fixed 256-voice MIDI allocation

The processor has exactly 256 voice slots, 256 active-index entries and 256 matching course-replay workspaces. The configured default and only supported polyphony value are 256; attempts to select a different value are ignored. The editor displays the fixed value and disables the selector. Timestamped MIDI events are handled in order inside processBlock: audio up to each event offset is rendered first, then Note On, Note Off or sustain-controller state is applied before the following audio segment. A Note On initializes a slot from the sample-rate-prepared 88-key course cache. If all 256 slots are active, the allocator reuses the slot with the smallest assignment age, keeping the active-index count fixed rather than growing storage. The 257th-note allocation test checks bounded slot reuse, and a separate sustained regression holds 256 same-pitch voices over 64 consecutive 64-sample processBlock calls. The sustained test checks active-slot retention, shared-board solver convergence, port-work residual, finite stereo output and non-silence; its first full Windows run failed on one sample after the 32-iteration cap, so the persistent inverse-Jacobian correction is under revalidation. It is not a real-time-factor gate or acoustic acceptance. No performance optimization is authorized before MIDI-to-audio functional integration is complete.