# Discrete bridge-port work diagnostics — 2026-12-17

## Change summary

The coupled-course render path now records signed work on the course side, the soundboard side, and the relative bridge/board port over the most recently integrated output sample. The accumulators use the same internal substep endpoints at which the mechanics evaluates bridge contact force and relative velocity. They are fixed-size scalar accumulators: no allocation, mode removal, precision change, or additional render-time traversal is introduced.

Public read-only diagnostics:
- `bridgeContactCoursePortWorkJoules()`
- `bridgeContactBoardPortWorkJoules()`
- `bridgeContactRelativePortWorkJoules()`

## Sign convention

Let (F_c) be the bridge contact force returned by `evaluate()), positive in the direction that is subtracted from the course bridge equation and added to the soundboard modal equations. Let (v_c) be the course bridge velocity, (v_b) the board-side velocity at the port, and (v_r=v_c-v_b).

The discrete trapezoidal accumulators are:
- Course-side work: (W_c=-\int F_c v_c\,dt)
- Board-side work: (W_b=+\int F_c v_b\,dt)
- Relative-port work: (W_r=+\int F_c(v_c-v_b)\,dt)

With identical endpoint forces and endpoint velocities, the required algebraic identity is (W_c+W_b+W_r=0). The regression checks this identity with a scale-aware floating-point tolerance in the external-board-port fixture.

This is an interface sign/quadrature identity, **not** proof of global energy conservation. It does not yet close the course storage change, the board recurrence storage change, hammer/felt work, physical damping, or the exact discrete board input-work ledger into one invariant. In the sample-held production path, board-side port velocity is the held value observed by the course; it is not a synchronized board update.

## Validation state

Source changes are on `physics/soundboard-modal-redesign`:
- Header/API: `62edc4568c57ada46367d4840710c4f46300be7d`
- Initial work accumulation: `ca7f7cec3c8d826498ec3d5060c162b6ad23cb24`
- Regression: `7da6cf98c1d69e55403b7ae22fef3804ef78b3ef`
- Midpoint-state quadrature correction: `b6b8c3e9b3179bdce050ebc20d92ced83bcbc810`
- Preserve the first evaluated bridge velocity separately so both force-evaluation states enter the trapezoidal work integral: `f9ed202f520cfccd5434676af4fec2a6dfde548a`

Windows x64/MSVC validation for the latest source commit is queued as [Actions #554](https://github.com/udjd2772/Gameand/actions/runs/49946649943). Documentation policy is queued as [run #381](https://github.com/udjd2772/Gameand/actions/runs/49946649887). No build/test pass is claimed until those runs complete.

## Next gate

1. Confirm #554 builds Standalone/VST3 and passes CTest.
2. Extend the regression to a board with nonzero port velocity and independently verify the two signed work channels.
3. Record before/after course storage and soundboard recurrence storage around the same communication interval.
4. Compare the measured discrete work with the exact board recurrence input-work increment; keep the held-port and synchronized-reference cases separate.
5. Only after the ledger closes under lossless and damped cases should a synchronized passive coupling candidate be selected.

FP64 mechanics/DSP and all 1,083 active soundboard modes remain unchanged. This is a diagnostic engineering step, not acoustic calibration or listening approval.

The interface-work regression now drives a nonzero external board-port velocity and requires nonzero board-side work, so the sign identity exercises both sides of the port rather than a stationary-board special case. Test commit: `35256e8`. Its Windows build is pending; the prior run was superseded by this test update.
