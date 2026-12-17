# Discrete power-conjugate bridge-port diagnostic — 2026-12-17

## Purpose

The soundboard recurrence's exact input work is not interchangeable with a continuous-time force-times-velocity quadrature. The previous spatial ledger decomposed the exact work by bridge zone, but it did not expose the discrete flow variable conjugate to the force actually held over one output sample.

This change defines that diagnostic flow without changing the production audio/coupling path.

## Definition

For each bridge zone \(z\), the board recurrence ledger accumulates the exact discrete input-work contribution \(W_z[n]\) for the most recently rendered sample. Let \(F_z[n]\) be the total sample-held force accumulated at that zone and \(\Delta t=1/f_s\). Define

\[
v_{z,d}[n] = \frac{W_z[n]}{F_z[n]\Delta t}
\quad\text{when }F_z[n]\ne0,
\]

and zero for an unloaded zone. Thus, by construction,

\[
\sum_z F_z[n]v_{z,d}[n]\Delta t
= \sum_z W_z[n].
\]

The velocity is a discrete-gradient / power-conjugate diagnostic associated with the exact recurrence map. It is not the instantaneous physical bridge velocity, and it depends on the simultaneous force vector because the recurrence input-work partition includes cross-zone terms. The per-zone work allocation remains the existing algebraic partition \(W_z=\mathrm{scale}(u_z\,\mathrm{phaseTerm}+u_z\,u_{total})\).

## Implementation

- Added last-sample per-zone force, exact input work, and discrete-gradient velocity accessors to Soundboard.
- The diagnostic is computed only while the existing opt-in discrete-energy ledger is enabled.
- The original modal recurrence, force routing, FP64 state, all 1,083 modes, and radiation path are unchanged.
- Reset, prepare, and ledger-toggle lifecycle paths clear the new sample diagnostics.
- Added a simultaneous three-zone regression that reconstructs the exact last-sample board input work from \(F_zv_{z,d}\Delta t\), checks finite values and unloaded-zone zeros, and checks out-of-range access.

## Interpretation and next step

This supplies a well-defined discrete force/flow pair on the board side. It does **not** yet make the current staggered course/board exchange energy-conserving: the course's substep force history and the board's sample-held force map still need a common synchronized interface solve. The next valid experiment is a reduced synchronized course/board reference that uses this discrete port map and compares the complete combined storage/work balance. Do not replace the exact recurrence work with a continuous \(Fv\) estimate, and do not call this an acoustic improvement.

## Verification status

Windows x64/MSVC Actions verification is required for the new accessors and regression. Build success, recurrence-ledger closure, and listening approval remain separate acceptance gates.
