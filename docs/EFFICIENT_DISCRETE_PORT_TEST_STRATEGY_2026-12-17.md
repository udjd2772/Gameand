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
