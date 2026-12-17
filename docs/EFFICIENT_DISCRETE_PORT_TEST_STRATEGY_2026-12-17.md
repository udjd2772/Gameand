# Efficient discrete bridge-port regression — 2026-12-17

## Test objective

Validate the soundboard-side discrete power-conjugate identity and ledger bookkeeping, not acoustic realism or the production course/board co-simulation. The test must detect:
- wrong force-zone routing or missing zone contributions;
- incorrect per-zone work decomposition under simultaneous loads;
- incorrect discrete-gradient velocity reconstruction;
- unloaded-zone and out-of-range accessor errors;
- stale counters after prepare/reset.

## Efficient test structure

The former regression applied three sinusoidal loads for 8,192 output samples and only checked the force/velocity reconstruction on the final sample. That was unnecessarily long for an algebraic identity.

It is replaced with a deterministic 256-sample sweep across all eight bridge zones:
- all zones receive varied, signed forces over the sweep;
- a rotating inactive zone checks exact zero handling;
- each sample checks each zone's \(F_zv_{z,d}\Delta t=W_z\) identity and the aggregate sample identity;
- after the sweep, the test checks the full-bank recurrence balance and the cumulative sum of all zone work against aggregate input work;
- prepare clears cumulative and last-sample diagnostics.

This reduces the repeated full 1,083-mode recurrence work by 32x (8,192 to 256 samples) while increasing spatial coverage from three fixed zones to all eight zones and checking the port identity on every sample instead of only the final sample.

## Test layers and intended cost

1. **Fast algebraic port checks:** performed per sample in the 256-sample sweep; only eight-zone scalar reductions are added outside the existing modal update.
2. **Full-bank recurrence ledger:** remains enabled during the same sweep, retaining all 1,083 FP64 modes and checking exact storage/input/dissipation closure.
3. **Course/board coupling experiments:** remain separate, because they require synchronized state and force/flow histories. Do not conflate the board-side algebraic identity with global conservation.
4. **Processor/MIDI and acoustic checks:** remain separate acceptance gates. A successful unit test or build is not a listening pass.

No modal count, precision, damping, sample rate, or production audio-path behavior is reduced to make this test faster.


## Windows CI execution policy

The Windows workflow previously ran four diagnostic executables through verbose CTest and then launched the same four executables a second time in separate steps. Since each executable is already registered with CTest, those launches were duplicate work and did not add coverage. The workflow now runs the registered suite once with bounded two-way parallelism. Verbose CTest output still preserves the per-test diagnostic measurements in the job log. This changes test scheduling only; it does not skip a registered test or weaken any acceptance threshold.


## Windows #606 result and follow-up coupling gate

Windows x64/MSVC Actions #606 passed CTest 9/9 in 28.03 s with the registered suite executed once. The all-eight-zone, 256-sample test reported aggregate/zone input work of 3.8698e-05 J, port reconstruction residual -3.38813e-20 J, and recurrence closure residual 5.42101e-20 J. This confirms the board-side discrete recurrence and power-conjugate diagnostic identities for the tested sweep.

The separate production-style partitioned probe reported a 4x course-side work of 0.000628457 J and board recurrence input work of 0.000654868 J, a difference of 2.64108e-05 J. The 1x and 4x differences are nearly equal, so merely increasing course oversampling does not close the discrepancy. This remains a comparison of different discrete work definitions under sample-held/staggered coupling; it is neither a measured physical energy loss nor a conservation failure.

The next efficient experiment must avoid another long full-bank sweep: first construct a reduced synchronized fixture with one course and one analytically defined board coordinate, use the same discrete force impulse and conjugate displacement increment on both sides, and verify the combined work/storage identity over a short deterministic trajectory. Only after that passes should the same interface map be exercised against the complete 1,083-mode board. Do not retrofit the production audio path based only on the current residual.


## Synchronized analytical reference fixture

A short 4,096-step, two-coordinate reference regression now uses one course mass, one board mass, and a lossless interface spring. It advances the relative coordinate with implicit midpoint and evaluates a single shared midpoint spring force. The corresponding impulse is applied with equal and opposite signs to the two masses.

For relative displacement r = xb - xc, reduced mass mu, and spring stiffness k, the reference is

    mu * r_ddot + k*r = 0
    F_mid = k*(r_n + r_(n+1))/2

The discrete interface work is J * delta_r / delta_t = F_mid * delta_r. The regression checks that this equals the potential-energy increment and is the negative of the relative kinetic-energy increment, while total energy remains constant. This verifies the synchronized power-conjugate reference map independently of the production code. It does not yet validate the production course/soundboard interface or measured piano parameters.

The next step is to connect this validated discrete map to reduced production course and board state updates without altering the shipping render path, then verify the mapping against a small board modal fixture. The full 1,083-mode board remains a later integration check.


## Isolating wall-clock real-time acceptance tests — 2026-12-17

The JUCE processor render regression includes an absolute real-time gate for six- and twelve-note renders (render-time / audio-duration must remain below 1.0). Unlike deterministic numerical tests, this threshold is sensitive to concurrent CPU work. Windows #612 ran CTest with `--parallel 2`; the processor render test overlapped the full 1,083-mode modal recurrence and component-profile tests. Its six-note RTF was 0.703999, while the twelve-note RTF rose to 1.16658. The twelve-note output remained finite and non-silent, but the concurrent timing is not a clean benchmark.

Do not weaken or delete the absolute real-time acceptance threshold to make a noisy hosted run green. Instead, CMake now marks `gameand_processor_render_tests` as `RUN_SERIAL TRUE`. CTest may still parallelize the deterministic physics tests, but the wall-clock benchmark runs alone. The <1.0 six-note and twelve-note RTF requirements remain unchanged. A rerun on Windows is required to determine whether the isolated production render meets the threshold.


## Candidate #619 and discrete-gradient versus projected port velocity — 2026-12-17

Windows candidate #619 (source `1830e046c6297d206091a56f341dce3a31ba1631`) passed CTest 9/9 and the isolated six-/twelve-note processBlock real-time gates (RTF 0.624745 / 0.921349). The 12-voice component profile was 1,069.7 ms course plus 621.26 ms board for 48,000 samples. These are hosted-runner diagnostics only.

The production staggered port passes the board's last projected modal displacement/velocity into each course, then submits a sample-average contact force to the board. The board's exact discrete recurrence work ledger has a different power-conjugate velocity, defined as (v_d=W/(F\,dt)). The two velocities are not assumed equal. A partitioned work residual near (2.6414\times10^{-5}) J at 1x/2x/4x remains a diagnostic gap, not a conservation proof or a quantified physical energy leak.

The new regression compares, for the same loaded output samples and same bridge zone, (a) the instantaneous modal velocity projection returned by the production Soundboard API and (b) the discrete-gradient velocity reconstructed from the exact recurrence work. It records RMS and maximum differences at 1x/2x/4x. This test is deliberately observational: it does not use the discrete-gradient velocity to drive the course, does not equate the two definitions, and does not modify production audio. The results will guide a mathematically power-conjugate synchronized interface design.

## Windows #622 observation and interpretation — 2026-12-17

The same-sample production-API velocity probe now has a completed Windows result. RMS values are shown as projected modal velocity / discrete-gradient velocity / difference, with the final value the maximum absolute difference:

- 1x: 0.00514539285 / 0.00535045172 / 0.000305858788 m/s; max difference 0.000891750419 m/s.
- 2x: 0.00514471714 / 0.00534976017 / 0.000305847515 m/s; max difference 0.000891742422 m/s.
- 4x: 0.00514470819 / 0.00534975364 / 0.000305854210 m/s; max difference 0.000891740435 m/s.

The difference is nearly invariant with this oversampling sweep. That points away from a simple “increase substeps until the mismatch vanishes” fix. It does not, by itself, identify the correct physical interface map: the instantaneous modal projection and the recurrence's discrete-gradient velocity are different discrete-time quantities. The next derivation must choose a shared port state/impulse and a compatible work increment, then verify the resulting course and board storage changes on both sides.

The partitioned course/board work residual remains 2.64140803e-05 J (1x), 2.64114386e-05 J (2x), and 2.64107791e-05 J (4x). Keep it visible and unresolved; do not reclassify it as damping, conservation, or a proven energy leak. Windows Actions #622 passed Standalone/VST3 and CTest 9/9. Twelve-note processBlock RTF was 0.920712 and six-note RTF 0.623111 on this hosted runner. The Windows artifact is 71,570,582 bytes, SHA-256 `2ec96617a368971aa7f2ea286a353f5f9dda672328de0e6e85b87314111f2470`.

This observation does not alter the production render path. The next work item is an independent synchronized production-state reference map, first with one course and a reduced board, then with a multi-zone/full 1,083-mode check. Preserve FP64 and the full modal bank. Acoustic calibration/listening acceptance remains open.

## Windows #628 — eight-zone force-affinity test result — 2026-12-17

The new test creates three identical, already-excited full soundboards (1,083 modes, all eight bridge-force zones) and applies the same simultaneous per-zone force vector scaled by 1x, 2x, and 3x. It checks each zone's discrete-gradient velocity against the affine-in-scale property implied by the fixed-state recurrence work expression. The maximum second-difference residual was **8.23994e-18 m/s**. This is a very tight algebraic closure for the specific fixed-state recurrence calculation.

This is useful for future implicit multi-zone port work because the zone velocity response has the expected affine force dependence at a frozen pre-step state. It does not yet give the synchronized course/board solve, since the course's force and endpoint states depend on the unknown coupled update. Nor does it establish global energy conservation or physical correctness of the interface.

Windows PR diagnostic Actions #628 passed Standalone/VST3 build and CTest 9/9. The existing modal-piano diagnostic reported f1=110 Hz, periodicity=0.999099, 229 contact samples, maximum compression 0.000771917 m, bridge peak 9.65375, and soundboard peak 0.406813. Actual processBlock RTF was 0.289591 for the single-note render, 0.622351 for six notes, and 0.926914 for twelve notes on the hosted runner. A4 estimate was 441.785 Hz with periodicity 0.998846. The processor test's own output remains explicitly pending final acceptance.

Artifact: 71,570,695 bytes, SHA-256 d03cd59327a645c91f35f4256c383c1276e934e6571d7adc50a6ce8d20c07bd2, [download from Actions #628](https://github.com/udjd2772/Gameand/actions/runs/49971348002/artifacts/17079197101), expiry 2026-12-31.

Next step: derive the exact multi-zone discrete port map from the recurrence's full force-vector quadratic work form, then construct a synchronized implicit reference with one course and a reduced board. Only after that closes both course and board storage/work identities should it be compared against the production staggered port. Preserve current production audio until the reference demonstrates a measurable improvement.


## Windows #636 — simultaneous eight-port energy closure reference — 2026-12-17

The next-sample affine intercept is now exposed separately from the previous-sample diagnostic intercept. For each zone, the next-step offset is accumulated from the recurrence's post-update modal state, so the affine relation v_next^d = b_next + C F uses the state that actually precedes the next board update. The 8x8 compliance matrix remains symmetric and precomputed; no production audio path consumes this API yet.

A new deterministic reduced reference advances eight independent course-side bridge coordinates simultaneously against the full 1,083-mode Soundboard recurrence. For each output sample it forms the dense 8x8 implicit spring system, solves it with deterministic partial-pivot Gaussian elimination, applies all eight simultaneous bridge forces, then advances the board once. This keeps the work-conjugate discrete-gradient board velocity and course midpoint velocity in the same coupled solve.

Windows Actions #636 passed Standalone/VST3 build and CTest 9/9. Across 512 samples:
- maximum board port-work residual: 3.64806502471e-19 J;
- maximum combined course/board storage plus board dissipation residual: 4.91279109407e-19 J;
- maximum spring equation residual: 2.6645352591e-15 N;
- predicted and measured aggregate board work: 8.99293303166e-05 J each.

The near-roundoff residuals demonstrate closure of this particular reduced discrete reference and its chosen energy variables. The course side is eight independent point masses with linear bridge springs, not the full nonlinear CoupledPianoCourse with hammer, stiff-string modes, unison strings, and the production moving bridge. The board is the full 1,083-mode recurrence. Thus the result is a reference-method validation, not production global energy conservation and not acoustic validation.

The existing production staggered port still reports a work-definition gap of 2.64140803e-05 J / 2.64114386e-05 J / 2.64107791e-05 J at 1x/2x/4x. Do not hide this residual, reinterpret it as damping, or replace the production coupling until a full-state synchronized reference includes the actual course's discrete update and closes its energy ledger.

The Windows processBlock RTF was 0.293085 / 0.644824 / 0.944874 for one / six / twelve notes. This passed the current <1.0 gate on the hosted runner, but the twelve-note margin is only about 5.5%; treat it as a runner-specific timing result and continue measuring. A4 estimate/periodicity was 441.785 Hz / 0.998846. These values do not establish piano timbre, calibrated radiation, or listening approval.

Artifact: [Windows #636](https://github.com/udjd2772/Gameand/actions/runs/49977866366/artifacts/17082430516), 71,580,974 bytes, SHA-256 d1b83ed10d3c105b54a7aec9bedf555eedff6ba39cb90e7f21499ca7dadd0f94.

Next gate: replace the reduced point-mass course block with a reduced but state-faithful CoupledPianoCourse reference. Derive the course-side discrete port response at the same force/impulse time point, then couple it to the board affine map and compare both subsystem energy ledgers. Only after that should the solve be extended to multiple actual courses. Preserve FP64, all 1,083 modes, and the current production render path while testing.


## Full-course internal spring-port refinement gate — 2026-12-17

Windows Actions #639 recorded a local internal-port baseline from the actual three-string CoupledPianoCourse: maximum/accumulated absolute spring-potential-versus-relative-port-work residuals were 8.14137634e-07 J / 0.0023469815 J at 1x, 4.07042939e-07 J / 0.00117342626 J at 2x, and 2.03512973e-07 J / 0.000586708445 J at 4x. The approximately 0.5 ratios indicate first-order refinement of this output-sample-held port diagnostic. A follow-up regression now gates both residual ratios below 0.65 at each refinement step. This is not global course/board conservation and does not modify production rendering. Corrected source verification remains pending in Windows Actions #643/#644.


## Actual-course discrete power-port solve experiment — 2026-12-17

- Test source commit `f2a41da105f0ce1dae41710b97012c4a9d565751` adds a decomposition of the existing production-style work gap. It compares measured `board discrete input work - course board-port work` with the predicted `sum(F_avg * (v_discrete - v_held) * dt)`; the remainder is asserted below `1e-12 J`. This isolates the mismatch between the held geometric velocity supplied to the course and the soundboard recurrence's exact force-conjugate discrete-gradient velocity. Windows verification of this source was superseded before its PR build completed.
- Test source commit `ef88466d85c2363a3e3b2cf78465133444d54864` adds a scalar fixed-point reference using an actual `CoupledPianoCourse` and the full 1,083-mode `Soundboard`. It solves `F = F_course(v_d)` with `v_d = offset + compliance * F` by replaying a copy of the course from the same pre-sample state; after convergence the real course advances once and the board receives the resulting sample-average force. Interface damping is enabled (`2.5 Ns/m`).
- The reference tests synchronized power-port work exchange only. It intentionally retains sample-held board displacement, so it does not establish interface-spring potential closure, total global energy conservation, or a production-ready algorithm. It does not modify the processor render path.
- A follow-up correction in `40930796579432307baa4151376fb48affb8d3fb` measures only the converged fixed-point force residual rather than the largest transient residual encountered during iteration. Windows verification is pending in Actions #654 (PR) / #653 (push).
- Next gate: first validate the measured work-gap decomposition; then validate fixed-point convergence and per-sample port-work closure. Only after both pass should a multi-voice/multi-zone real-course solver be prototyped, with interface-spring storage independently audited before any production integration.


## Actual-course synchronized power-port reference — Windows #655 rerun — 2026-12-17

The scalar fixed-point reference using the real `CoupledPianoCourse` and the full 1,083-mode `Soundboard` passed on Windows Actions #655 attempt 2. The converged force residual was 7.29665217e-11 N, the maximum board/course discrete port-work residual was 2.57286258e-19 J, and convergence required at most six iterations. The source was unchanged from the first attempt; attempt 1's processor timing gate failure (12-note RTF 1.1172) was not reproduced. Attempt 2 measured 12-note RTF 0.59261, six-note 0.435783, and single-note 0.200696.

This result validates synchronized power-port work exchange for one actual course and the full board recurrence. It does not close the course's interface-spring potential ledger because board displacement is still sample-held; it is not a multi-course/multi-zone full-state solver and is not production global energy conservation. Do not integrate this reference into production based on this result alone.

The timing spread across unchanged attempts is evidence that hosted-runner timing has substantial variance. Keep performance tests serialized, compare repeated runs, and preserve the 1,083 modes, FP64 state, and configured integration substeps. Do not lower the timing gate's physical model fidelity to make a noisy benchmark pass.


## 2026-12-17 — Eight actual piano courses with synchronized full soundboard

- Source under validation: `21663aab5ef6aa4678a7ce7417ba3ee65d9d5fd1` (eight-course diagnostic and newline-literal correction).
- Windows Actions #660 (`49992426199`) and #661 (`49992433029`) both completed successfully; each built Standalone/VST3 and reported CTest 9/9 passing.
- New regression uses eight actual `CoupledPianoCourse` instances, each retaining three stiff-string modal states, against the complete 1,083-mode `Soundboard`. Eight spatial bridge zones are solved simultaneously using the board's next-sample discrete-gradient velocity offset and 8×8 compliance map. The Jacobi fixed-point reference runs 512 samples, up to 32 iterations/sample, with integration oversampling 2 and bridge-contact damping 2.5 Ns/m. It does not modify the production audio path.
- Windows measurements: maximum fixed-point force residual = 9.9919184e-11 N; maximum course/board port-work residual = 3.12555158e-19 J; maximum iterations = 7. The 8-port reduced analytical reference also remains at board work residual 3.64806502471e-19 J, coupled-step residual 4.91279109407e-19 J, and spring-solve residual 2.6645352591e-15 N.
- Existing partitioned production-path course/board work residual remains approximately 2.6411e-05 J. This is still a known staggered/sample-held coupling discrepancy, not a conservation pass. The synchronized reference still holds bridge displacement over the sample and does not close the complete interface spring-potential/global course-plus-board energy ledger.
- The JUCE MIDI render diagnostic on both Windows runs measured 48 kHz, estimated A4 441.785 Hz, periodicity 0.998846, peak 0.280964, RMS 0.0296588, and realtime factor about 0.252. Its log explicitly labels acoustic acceptance as pending. Build/test success is not listening approval or proof of realistic piano timbre.
- Windows artifacts: #660 artifact 17088490146 (71,580,971 bytes; ZIP SHA-256 `499c47153a5b4690042b6e07b2005ee3b41fce3314cdcd4ab456591c9c812a42`); #661 artifact 17087614819 (71,580,952 bytes; ZIP SHA-256 `e2d366e3800e3537d734d5a1e1c053700454b3b686294a280bf64a1e92d71d3c`).
- Next engineering gate: integrate the synchronized multi-course solve into a production-appropriate coupling design only after accounting for per-course internal spring/interface storage and sample-varying bridge displacement; then measure full-system energy balance and real-time cost. Preserve FP64, all 1,083 modes, and configured substeps.
