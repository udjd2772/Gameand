# Production course–soundboard coupling audit — 2026-12-17

## Verdict

The active production path is mechanically bidirectional in force routing, but it is not a simultaneous, energy-conserving discretization of the combined course and soundboard. The current implementation must remain classified as a provisional sample-held coupling. This audit is source inspection only; it does not establish an audible root cause or acoustic realism.

## Source trace

Inspected branch: `physics/soundboard-modal-redesign`, head `10ae94a9735d936bb7dfe1be4787e5996c3493c4`.

- `source/PluginProcessor.cpp`, `GameandAudioProcessor::renderVoiceMix()`: for each active voice, the processor reads `Soundboard::bridgeDisplacementAt()` and `bridgeVelocityAt()`, supplies those values to `CoupledPianoCourse::setExternalBoardPortState()`, advances the course once, and queues its bridge contact force with `Soundboard::addBridgeForce()`. After all voices, it advances the shared board once with `soundboard.render()`.
- `source/physics/ModalPiano.cpp`, `Soundboard::render()`: the soundboard advances all `activeModes` and then computes requested port displacement/velocity from the updated modal states. The port projection currently includes every active mode; the separate compensated regression checks the full modal bank. At 48 kHz the configured generic plate produces 1,083 active modes.
- `source/physics/CoupledPianoCourse.cpp`, `evaluate()`: with `boardModeCount == 0`, the external board displacement and velocity are held values. The interface force is the provisional spring/dashpot law
  `F = k (x_course - x_board) + c (v_course - v_board)`.
  The same force enters the course bridge equation with opposite sign. The external port values do not change during the course's internal substeps.
- `CoupledPianoCourse::renderOneSample()` executes multiple internal substeps per output sample, while the external soundboard state is sampled once per output sample. The shared soundboard is advanced only after every voice has completed its course update.

## Consequences

1. The course sees the previous board sample throughout all its internal substeps; this is a zero-order-held boundary state, not a simultaneous solve.
2. The board receives the aggregate course reaction only after all courses have advanced. Its updated displacement/velocity is returned on the next output sample.
3. Equal-and-opposite interface force routing is necessary but insufficient to prove discrete energy conservation. The staggered state update and held boundary work can create an energy residual even when the continuous-time port signs are reciprocal.
4. `CoupledPianoCourse::storedEnergyJoules()` can account for its local interface spring potential using the held external displacement, but it does not include the shared soundboard's modal energy or the exact discrete work exchanged across the complete production interface. It therefore cannot serve alone as a global production energy ledger.
5. The benchmark's full-modal port projection is a numerical/performance test. Passing its compensated FP64 reference check does not validate the physical interface, force calibration, or total energy balance.

## Required next engineering gate

Do not tune gain, damping, modal count, or precision to mask this issue. Add a deterministic production-interface test that records, per output sample:

- course-side interface force and relative port velocity;
- soundboard-side generalized force and port velocity;
- course and soundboard stored energy separately;
- interface work using a clearly specified discrete quadrature;
- physical damping and other modeled dissipation separately;
- residual `Delta(E_course + E_board) - W_external + D` with sign conventions documented.

Run the same impulse/strike cases at multiple internal-substep counts and output sample rates. Check convergence of the energy residual as the substep interval is refined, including 1-, 6-, and higher-substep cases. Test a single course first, then two courses at distinct zones, then a multi-note chord. A test must fail if energy grows beyond a scale-aware tolerance in a nominally lossless configuration.

The redesign candidate should replace the sample-held interface with a compatible-step coupled update: either a monolithic solve of the course and board port unknowns, or a passive discrete-time mobility/admittance interconnection whose work variables are power-conjugate and whose update has a demonstrated energy inequality. Do not select a specific solver until the current residual and conditioning are measured.

## Acceptance boundaries

- Keep all internal physical states, coefficients, reductions, and acoustic signal calculations in FP64.
- Keep all active soundboard modes; no mode truncation as a performance workaround.
- The 1,083-mode orthotropic plate and its Rayleigh radiation remain provisional, generic parameters rather than a measured named-instrument model.
- A successful Windows build or numerical port-projection regression is not a listening approval.
- No claim is made here that this coupling defect alone explains the user's earlier weak/noisy sound reports.
