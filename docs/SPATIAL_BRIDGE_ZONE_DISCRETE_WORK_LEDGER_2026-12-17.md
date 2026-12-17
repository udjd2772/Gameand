# Spatial bridge-zone discrete input-work ledger — 2026-12-17

## Purpose

The soundboard already accumulated an exact discrete recurrence input-work total, but it did not identify which spatial bridge-force zone contributed that work. The production coupling has multiple spatial ports, so an aggregate number cannot reveal whether one port or a cross-zone interaction dominates.

This change adds a per-zone decomposition of the same recurrence identity. It does not alter the modal update, force routing, coefficients, FP64 state, mode count, or audio output.

## Discrete derivation

For one retained board mode, the implemented recurrence is

`q[n+1] = a q[n] - r^2 q[n-1] + u_total`,

where `u_total = sum_z u_z` and each `u_z` is the displacement increment due to the force applied at bridge zone `z`:

`u_z = F_z * shape_z * forceToDisplacementScale`.

The recurrence storage used by the existing ledger obeys

`Delta S - D = scale * (u_total * (a*q[n] - 2*r^2*q[n-1]) + u_total^2)`.

Define `phaseTerm = a*q[n] - 2*r^2*q[n-1]`. The per-zone contribution is assigned as

`W_z = scale * (u_z * phaseTerm + u_z * u_total)`.

Summing over zones gives

`sum_z W_z = scale * (u_total * phaseTerm + u_total^2)`,

including simultaneous-zone cross terms exactly. This is an algebraic partition of the discrete recurrence input work, not a continuous-time `F*v` estimate. The cross-term allocation is symmetric in the sense that each zone's own increment is multiplied by the total increment.

## Implementation

- Added `Soundboard::modalDiscreteInputWorkAtBridgeZoneDiagnosticJoules(zone)`.
- Accumulated eight FP64 zone ledgers only when the existing opt-in discrete energy ledger is enabled.
- Cleared all zone counters both when toggling the ledger and when resetting the board.
- Retained the original aggregate input-work calculation unchanged.
- Added a three-zone, 8,192-sample, full-1,083-mode regression. It verifies finite per-zone values, nonzero work in the three driven zones, and that the sum of all eight zone contributions reproduces the aggregate discrete input-work ledger within a scale-aware FP64 tolerance. It also checks reset clears all zone counters.

## Interpretation and limitations

The previous production probe compared the course's substep-integrated port work against the board's exact discrete recurrence input work. These are not the same discrete-time work definition. Their numerical difference is useful as a diagnostic gap, but it must not be labeled a proven physical energy-conservation residual without a power-conjugate discrete interface mapping. The new zone ledger makes the board-side quantity spatially attributable; it does not by itself make the staggered/sample-held production coupling energy conserving.

No acoustic acceptance is claimed. Full course-plus-board energy balance, calibrated board/modal measurements, full moving-bridge piano validation, and listening approval remain open.

## Verification

- Windows x64/MSVC build, physics unit tests, coupled-course diagnostics, moving-bridge diagnostics, deterministic A4 diagnostics, actual JUCE MIDI render diagnostics, and artifact upload passed in Actions run #578: https://github.com/udjd2772/Gameand/actions/runs/49955437748.
- The #578 processor diagnostic reported A4 estimate 441.785 Hz and 12-note real-time factor 0.867083. These are engineering diagnostics, not listening approval.
- The next Windows run must verify the new per-zone test and compile/link changes before this implementation is considered verified.
