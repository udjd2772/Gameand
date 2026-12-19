# Real-time physical piano engine — numerical design notes

## Current model boundary

The current renderer uses a prepared 88-key course cache and one shared two-dimensional orthotropic soundboard. The soundboard's modal basis is prepared offline from a structured C1 Hermite Kirchhoff–Love plate finite-element model. The production configuration requests 48 mass-normalized modes and uses eight spatial bridge ports.

All plate/course modal state and the physical calculations are FP64. Mesh assembly and the generalized eigensolve occur during preparation; the audio callback performs only the preallocated state updates and port operations. No basis generation or heap allocation is added to the note-on path.

## Sample-domain modal realization

Each board mode is a damped second-order oscillator. The bridge force is held constant over one output interval, so its exact zero-order-hold transition advances both displacement and velocity. The shared board exposes:
- endpoint physical velocity from the propagated velocity coordinate;
- interval-average velocity for the exact force/work pairing;
- midpoint displacement for the implicit sample interface.

These values are different measurements of the same state. The interval-average velocity satisfies (F\bar v\Delta t=F(q_{n+1}-q_n)); it is the correct variable for interval input work. Endpoint velocity is the instantaneous kinematic state at the sample boundary.

## Real-time design boundary

The current work is focused on completing and validating the physical engine. No timing target is used to justify reducing modal count, lowering precision, reducing configured substeps, or weakening physical acceptance. Once the engine and its physical validation are complete, profiling may guide optimizations that preserve the equations, state precision and output.

## Numerical validation

Windows x64/MSVC Push #1013 and PR #1014 both passed the Standalone/VST3 build and CTest 19/19. The production 48-mode eigenbasis had maximum relative residual 3.42941e-10, mass-norm error 3.64153e-14 and mass-orthogonality error 3.02964e-15. The source-side A4 estimate was 440.285 Hz. These are numerical/build results, not a listening approval or a device-independent performance claim.
