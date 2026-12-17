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
