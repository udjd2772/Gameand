# Engineering report — 2026-12-17

## Scope and classification

This is a source and test audit of the active development branch `physics/soundboard-modal-redesign`. All intermediate work remains **FAILED / NOT ACCEPTED** until the complete physical model passes numerical validation and the user explicitly accepts the sound by listening. A Windows compiler or CTest pass is diagnostic evidence only.

## Source state examined

- Repository: https://github.com/udjd2772/Gameand
- Active development branch: `physics/soundboard-modal-redesign`
- Source revision examined before this report: `fb444eb506b0426276ebd3bbee4159b7ad80193d`
- Active pull request: [#4](https://github.com/udjd2772/Gameand/pull/4)
- Production renderer: `source/PluginProcessor.cpp`
- Course model: `source/physics/CoupledPianoCourse.cpp`
- Shared board model: `source/physics/ModalPiano.cpp`
- Scale and hammer calibration: `PianoScale.cpp`, `PianoHammerFeltCalibration.cpp`

## Physical-model findings

### Production string and hammer path

The production note path now uses a single `CoupledPianoCourse` per voice. A course contains one shared hammer state and one, two, or three stiff-string modal banks. String frequency derives from speaking length, tension, linear density and bending stiffness, rather than a free-running oscillator. A finite hammer contact patch distributes the felt force across string modes. The hammer/felt model includes a reduced hereditary relaxation state with note-dependent parameters interpolated from published Stulov anchors; it is not the complete measured felt model and has not been fitted to a named instrument's force/compression history.

The scale table is based on the Estonia-Minion mensura. Core-only steel bending stiffness remains an approximation for wound strings. Per-string unison offsets are now applied through the scale/unison tuning code, but no measured per-string tuning map is available.

### Bridge and soundboard connection: corrected description

The current source is more advanced than the earlier text in `docs/PRODUCTION_COURSE_INTEGRATION_AUDIT.md` that described the production board as one-way coupled. The actual processor now:
1. reads the shared soundboard displacement and velocity at the note's spatial bridge zone;
2. supplies those values to the course's external board port;
3. computes the course/board contact spring-damper reaction;
4. applies the opposite reaction to the course bridge and sends the board-side force back into the shared soundboard; and
5. advances the shared modal board once per output sample after the active courses have contributed their forces.

The board has 1,083 retained orthotropic clamped-plate modes and eight precomputed bridge-force/feedback zones. The port state is sample-held between shared-board updates. This is a reciprocal force-routing architecture, but it is not yet a simultaneous, energy-preserving global bridge/board solve. The one-sample held port can introduce phase and energy errors that are not excluded by the current isolated course energy tests. The new test added with this report checks the sign and antisymmetry of the external-port spring reaction in both displacement directions; it does not certify global energy conservation.

The generic board geometry, modal masses/residues, damping priors and radiation transfer remain provisional. They are not fitted to measured modal shapes, bridge mobility, microphone responses or a named piano. The current front-face Rayleigh pressure is a model estimate, not calibrated SPL.

## Latest Windows Actions evidence

Latest checked Windows run before this report:
- [Windows Build and Test #392](https://github.com/udjd2772/Gameand/actions/runs/49836458269), source `fb444eb506b0426276ebd3bbee4159b7ad80193d`.
- Windows 2022 / MSVC configure succeeded.
- Standalone and VST3 compilation succeeded.
- CTest: **7/8 passed**. The processor render test failed its twelve-note real-time threshold.
- A4 diagnostic at 48 kHz: estimated 441.887 Hz, periodicity 0.998831, peak 0.280905, RMS 0.030139.
- Six-note render: 750.239 ms per approximately one second of audio (real-time factor 0.750239).
- Twelve-note render: 1,132.55 ms per approximately one second (real-time factor 1.13255); the gate requires less than 1.0.
- Float32 and float64 one-note smoke checks produced finite nonzero output at 44.1, 48, 96, 192 and 384 kHz. These short smoke checks do not prove equal physical-time behavior or real-time operation at those rates.
- Because CTest failed, diagnostics/artifact upload/release steps were skipped. No artifact from run #392 is available. This candidate is **FAILED / NOT APPROVED**.

The user's current engineering priority is physical piano modeling, not weakening temporal accuracy or hiding the real-time failure. Keep the 0.10 cycles/sample substep accuracy ceiling. Do not reduce modal counts, remove physical coupling, normalize chords, or silently change the selected output rate, precision or polyphony to make tests pass.

## Product configuration carried forward

- Sample-rate choices: 44.1 / 48 / 96 / 192 / 384 kHz.
- Output encoding targets: 16/24/32-bit integer PCM, 32-bit float and 64-bit float; actual standalone endpoint negotiation and integer PCM conversion remain incomplete.
- Internal physical state and mixing: float64.
- Polyphony choices: 32 / 64 / 128 / 256 / 384; default 128.
- Maximum allocated voice capacity: 384.
- No automatic reduction of selected sample rate, precision, polyphony or model quality. The user will choose lower settings manually if their CPU requires it.
- Windows standalone and VST3 only. All builds and validation must run on GitHub-hosted Windows runners.

These are requirements and code/configuration targets, not a claim that every maximum setting is already real-time capable or device-negotiated.

## New test added

`tests/physics/CoupledPianoCourseTests.cpp` now includes a two-direction external shared-board port regression. It imposes equal positive and negative board displacements, checks the expected opposite force/bridge-motion signs, and checks antisymmetry within tight numerical tolerances. This guards against a sign reversal or asymmetric reaction in the mechanical interface.

The test still requires a Windows Actions run. It is a mechanical invariant test, not an acoustic acceptance test.

## Next modeling gates

1. Validate the production external port with a coupled global energy/work ledger across the course and all shared-board modes. The test must account for work at both sides of the port and the discrete-time update schedule.
2. Replace the sample-held port with a synchronized, power-consistent coupling update; preserve the existing temporal-resolution limit.
3. Replace independent per-note bridge spring coordinates with a spatially continuous, shared bridge representation or a measured passive bridge mobility network.
4. Fit soundboard modal masses, residues, damping and bridge transfer against published or measured mobility data; retain explicit uncertainty where the source does not provide a parameter.
5. Compare attack, partial amplitudes/inharmonicity, register balance, decay and radiated pressure against independent piano measurements before any listening candidate is promoted.
6. Keep the user-facing polyphony/rate/precision choices intact. Performance failures remain visible and must be solved without degrading the physical model.

## Research traceability

The model direction is grounded in the existing `docs/RESEARCH.md` and `docs/RESEARCH_TRACEABILITY.md` references, including Chaigne & Askenfelt (1994) for struck strings, Bensa et al. (2003) for stiff-string dispersion, Boutillon (1988) and Stulov (1995) for hammer felt, Chabassier et al. (2013/2014) for coupled piano systems, and Miranda Valiente et al. (2024) for the influence of soundboard modeling on string vibration. These works motivate the architecture; the current reduced implementation must not be described as a reproduction or validation of their complete models.


## Real-time profiling follow-up — 2026-12-17

The Windows run #49839609492 compiled the VST3 and Standalone targets and passed 7/8 CTest cases. The new external bridge-port sign/symmetry regression passed. The remaining failure is the 12-note processor render: 1,359.98 ms for approximately 1 second of audio (real-time factor 1.35998); the six-note render was 875.997 ms (factor 0.875997). The 1-note processor diagnostic was 336.377 ms for the test's approximately one-second render. The failure is therefore specifically the higher-polyphony production path, not a missing note or silent output.

A semantics-preserving soundboard hot-loop optimization was committed: decode the requested bridge-port zone bitmask once per sample rather than re-running the bit scan for each of the 1,083 retained board modes. Every requested port still accumulates every retained mode; no mode count, physical coefficient, integration substep, sample rate, or output level was reduced. This is a targeted CPU optimization hypothesis and remains unverified until the next Windows timing run. See the engineering report for full context.


## Precision policy and source audit — 2026-12-17

The user clarified that numerical precision may be increased but must never be reduced; high-precision physical simulation and realistic reproduction are central product requirements. This is a hard invariant for all future engineering work.

A direct source inspection of the current branch confirms FP64 (double) state and calculations in the inspected core paths:

- CoupledPianoCourse.h/.cpp: string modal coordinates, hammer and bridge state, felt-memory state, board modal state, accelerations, contact forces, substep time, and stored-energy ledger use double.
- ModalPiano.h/.cpp: string modal recurrence/state, soundboard modal coordinates and coefficients, bridge-zone state, complex radiation integrals and mobility use double / std::complex<double>.
- PluginProcessor.cpp: physical parameter preparation, coupled-course tension solve, voice pressure sum and pressure-to-output scaling use double; both float and double JUCE processBlock entry points are present.
- PluginProcessor.h: the processor exposes float and double buffers and stores sample rate, sustain state and prepared key tensions as double.

The MIDI velocity API currently receives a float normalized MIDI control value, which is converted to double for subsequent physical calculations. This input representation is not a reason to demote any physical state or solver arithmetic. Likewise, float audio output is an optional external boundary format only; double processing is also exposed. This inspection covers the listed core files and is not a claim that every source file in the repository has been exhaustively type-audited.

**Binding rule:** FP64 remains the minimum precision for all internal physical state and intermediate simulation arithmetic. FP32 must not be used as an internal storage/compute optimization, and final output conversion must not feed back into the solver. Higher precision can be explored when supported by conditioning/error analysis and regression evidence. Performance work must preserve FP64 and physical-model order/accuracy; do not lower precision, mode count, integration accuracy or selected quality settings to mask real-time failures.

The two documentation commits recording this policy are present on physics/soundboard-modal-redesign. The commit-specific workflow lookup returned no push-event runs for the documentation-only commit; this is not a build result and does not validate the current code. The prior Windows performance failure remains unresolved until a new Windows source-validation run is observed.


## Processor audio-path precision trace — 2026-12-17

A line-by-line trace of `source/PluginProcessor.cpp` (the current branch revision) confirms the precision boundary in the actual JUCE render path:

- `renderVoiceMix()` returns `double`; it advances every active course and the shared soundboard and returns the board's acoustic pressure without converting it to the host sample type.
- `processBlockImpl<Sample>()` receives either `AudioBuffer<float>` or `AudioBuffer<double>`, but the per-sample physical render result is first held as `const auto pressurePascals` (therefore double), and the calibration coefficient is a `constexpr double`.
- The product of pressure and calibration remains double. The only conversion to `Sample` occurs in the explicit `static_cast<Sample>(...)` immediately before writing the final host output buffer.
- The same templated implementation is used by both float and double `processBlock` overloads. No value read back from the output buffer is used as a physical state or fed into the next sample's solver.

**Conclusion for this traced path:** internal physical audio generation, pressure accumulation, and output scaling are FP64; FP32 is used only when the host requests a float output buffer, at the final write boundary. This confirms the processor's audio signal precision boundary, but does not certify every DSP/source file in the repository or prove acoustic correctness. MIDI velocity still enters through JUCE's float normalized input API and is converted to double before physical use.

The Windows workflow declares `workflow_dispatch`, but the currently available GitHub connection exposes no workflow-dispatch action. The workflow file was inspected; no new run was launched from this session. A documentation-only update is not a substitute for the required Windows source build, physics tests, real-time benchmark, or listening approval.


## Production physics-directory FP32 type sweep — 2026-12-17

Extended the source audit across every production file currently under `source/physics/` on this branch: MovingBridgeString, PassiveStringBridge, PianoDynamics, PianoHammerFeltCalibration, PianoScale, PianoStringLoss, PianoUnisonTuning, StiffString, CoupledPianoCourse, and ModalPiano, including their headers and implementations. A source-text sweep found no `float`, `std::complex<float>`, float vector/array storage, or explicit float casts in the production physics directory. The reviewed APIs, physical parameters, state, and calculations use double; ModalPiano also uses `std::complex<double>` for complex quantities.

The only production-source float declarations found in the broader `source/` directory are the JUCE host callback buffer type and the normalized MIDI velocity parameter in `PluginProcessor.h/.cpp`. The callback's float buffer is already traced above: physical pressure and calibration remain double and conversion occurs only at the final host output write. The MIDI velocity is an ingress control representation, converted to double before hammer-velocity/physical calculations. UI files contain no float declarations in this sweep.

**Scope/limitations:** this is a source-text/type audit of the complete current `source/physics/` directory and the processor/editor entry files, not a proof about every third-party/JUCE internal, compiler register behavior, generated code, or every test/utility file. It does not establish numerical accuracy, solver conditioning, acoustic realism, or real-time capability. Those require separate numerical reference, convergence, energy/passivity, Windows benchmark, and listening gates.


## 384 kHz compatibility audit and correction — 2026-12-17

A cross-check against the requested 44.1/48/96/192/384 kHz sample-rate set found one remaining inconsistent ceiling in the legacy standalone `StiffString::prepare()`: it rejected rates above 192 kHz even though the current coupled-course and modal soundboard path had already been extended to 384 kHz. Although the active plugin processor currently renders through `CoupledPianoCourse` rather than this standalone solver, leaving a compiled physics solver with a contradictory ceiling would make the engine's sample-rate contract inconsistent.

Corrected the `StiffString` input ceiling to 384000 Hz and added a regression case that prepares a high-register string at 384 kHz, strikes it, and checks 4096 output samples for finiteness. No physical precision, spatial order, substep policy, or quality setting was reduced. This is a source/test change only: Windows compilation and CTest have not yet run, so the regression is pending execution and must not be counted as passed.


## Windows Actions #399 result and performance bottleneck — 2026-12-17

The Windows runner built both Standalone and VST3 targets. Seven of eight CTest executables passed, including the newly added 384 kHz high-register `StiffString` regression. The processor render test failed its 12-note real-time condition. It rendered 1 second of audio in 1368.73 ms (RTF 1.36873); the six-note result was 890.016 ms (RTF 0.890016). The single-note render was 324.056 ms (RTF 0.324056). The test also confirmed finite/non-silent output at 44.1/48/96/192/384 kHz, with the 384 kHz peak at 0.243815, and completed sustain/top-register diagnostics. Since CTest failed, later workflow diagnostics and artifact/release publication were skipped. This is a failed build-validation run, not a successful release or listening candidate.

The active render path advances each active course using velocity-Verlet integration with a stability-selected three internal substeps at the tested rate, and performs two coupled force evaluations per substep. Each force evaluation visits the retained string modes for each active voice. The performance issue therefore scales with simultaneous active courses and modal work; do not reduce retained modes, substeps, FP64 precision, or polyphony defaults to satisfy the gate. Optimization must preserve the governing force terms and be followed by the full Windows physics suite and 6-/12-note timing comparison.


## Modal force reduction optimization candidate — 2026-12-17

The coupled-course force evaluator previously updated two scalar reductions inside every retained string-mode iteration: the physical bridge RHS and the diagnostic string-to-bridge drive total. Since the second quantity is precisely the aggregate hammer-plus-modal string drive, the evaluator now accumulates it once and adds the aggregate to the bridge RHS after the modal traversal. The governing bridge equation is unchanged; only the order/grouping of FP64 summation changes. This removes a duplicate dependent accumulation from the mode hot loop and may help MSVC optimization. All modes, substeps, damping, contact laws, and FP64 precision are retained. Windows Actions #400 is the required verification; no performance gain or numerical pass is claimed before its results.

## Windows Actions #400 — optimization verification and bottleneck isolation — 2026-12-17

[Run #400](https://github.com/udjd2772/Gameand/actions/runs/49855544076), source commit `b7d64cd341b1344ff6c37c44ba7b0704ed8effe7`, completed as **failure**. Windows x64/MSVC configuration and Standalone/VST3 compilation succeeded. Seven of eight CTest cases passed; the only failure was the actual JUCE processor real-time render gate. One-note: 330.675 ms / RTF .330675. Six-note: 921.277 ms / RTF .921277. Twelve-note: 1,399.55 ms / RTF 1.39955. The required twelve-note RTF is below 1.0. The physics and MIDI/soundboard diagnostics that ran remained finite and non-silent; A4 estimate was 441.887 Hz with periodicity .998831. The run skipped artifact collection and release publication.

### Interpretation

The preceding force-reduction rewrite did not establish a performance gain. Run #399 measured 324.056 / 890.016 / 1,368.73 ms for 1 / 6 / 12 notes, respectively, so #399 and #400 are close. An earlier successful CTest run measured 238.95 / 632.402 / 902.294 ms, a nearly uniform 1.4–1.5x difference across workload sizes. This strongly cautions against attributing the full difference to a source change: hosted Windows CPU contention/frequency variation is a plausible confounder. Nevertheless, #400 itself fails the strict real-time gate and cannot be accepted.

### Next profiling boundary

The production render has two dominant candidate cost domains that must be measured separately before another optimization is chosen:

1. Every active note advances its `CoupledPianoCourse` with velocity-Verlet integration, currently three stability-selected internal substeps at 48 kHz and two full force evaluations per substep. Each evaluation traverses the retained modes for up to three strings and performs the coupled bridge reduction/correction.
2. The shared `Soundboard::render()` advances all 1,083 retained board modes every output sample, then projects the requested bridge-port zones and sums acoustic radiation. This cost is present even with a single active note and is shared across polyphony.

The next experiment should add component-level timing/operation diagnostics around these exact production components and compare repeated measurements on the same runner. Only then should data layout, vectorization, or algorithmic restructuring be selected. Preserve all FP64 state and calculations, modal order, physical contact/damping terms, integration accuracy, and the user's manual polyphony/rate choices. No artifact was uploaded; no acoustic listening acceptance is implied.

### Shared soundboard FP64 structure-of-arrays optimization — Windows run pending

The shared 1,083-mode soundboard hot path has been reorganized from an array-of-structures recurrence into contiguous FP64 structure-of-arrays state and coefficient buffers. Bridge-zone transfer shapes are now stored zone-major, and each requested port is projected as a contiguous reduction across modes. The modal force projection is expressed as an explicit ordered eight-zone sum. The governing recurrence, all 1,083 modes, eight bridge zones, complex Rayleigh radiation coefficients, sample rate, and FP64 state are retained. No model order, physical coefficient, or integration accuracy was reduced. The intended benefit is improved cache locality and MSVC auto-vectorization of the long modal and port-projection loops; this is a hypothesis, not a measured gain. Windows Actions must compile and run the full physics suite, compare the same 1/6/12-note timings, and preserve pressure/port regression results before this change can be accepted.

## Windows Actions #401/#402 — storage safety and performance findings

Run [#401](https://github.com/udjd2772/Gameand/actions/runs/49860870959) compiled on Windows x64/MSVC but failed 3 of 8 CTest cases: the modal-piano and MIDI/soundboard integration executables crashed, and the 12-note render gate measured 1,115.62 ms / RTF 1.11562. Inspection found that the large 1,083-mode soundboard state and associated arrays were stored inline in `Soundboard`, making local test instances unusually large. Moving this state into heap-owned storage allocated during `prepare()` eliminated the two crashes in the next run. The audio render path performs no allocation for this storage migration.

Run [#402](https://github.com/udjd2772/Gameand/actions/runs/49864424587) built Standalone and VST3 successfully; the modal-piano and MIDI/soundboard integration tests both passed, as did the new object-size and pre-prepare-reset regression. CTest still failed 1/8: the six-note real processor render took 1,002.87 ms / RTF 1.00287, narrowly exceeding the strict 1.0 threshold. The single-note case took 413.749 ms / RTF .413749; the 12-note test did not run because the six-note assertion failed first. This is a confirmed storage-safety correction but not a full build/test pass or a listening-approved result.

## Fused soundboard recurrence and bridge-port projection — pending verification

The prior SoA soundboard renderer advanced all 1,083 modal coordinates in one loop and then performed another full modal traversal for each requested bridge zone. The latest source change fuses bridge-port displacement/velocity accumulation into the recurrence loop. For each mode, the renderer computes `next`, uses it directly for port displacement, and uses `(next - oldDisplacement) * sampleRate * shape` for port velocity before storing the new modal state. This is algebraically equivalent to the previous post-update projection. It preserves all eight physical drive zones, all requested port zones, all retained modes, modal coefficients, radiation calculation, and FP64 state. It is intended to remove redundant state-array traversals and improve multi-note scaling; measured benefit and numerical equivalence remain pending Windows Actions.


## Windows Actions #410 — fused modal/port traversal rejected

The fused soundboard traversal compiled under Windows x64/MSVC and retained passing modal-piano and MIDI/soundboard integration tests, but the full CTest suite failed 1/8 at the 12-note real-time gate. Timings were 358.498 ms (one note), 896.007 ms (six notes), and 1,307.12 ms (twelve notes), with the 12-note render exceeding the one-second audio duration. No artifact or release was produced. The experiment accumulated bridge-port projections mode-major inside the recurrence loop. Although algebraically equivalent, it did not demonstrate the intended performance benefit and likely reduced the compiler's ability to vectorize the contiguous zone-major projection reductions. It was reverted; the SoA data layout and heap-owned soundboard storage remain. The next step is component-level profiling of per-voice course advancement versus shared-board recurrence and projection before selecting another optimization.

## Windows Actions #411 — restored source verified, real-time gate remains open

Run [#411](https://github.com/udjd2772/Gameand/actions/runs/49869905610) built the Standalone application and VST3 under Windows x64/MSVC. Seven of eight CTest tests passed. The modal-piano and MIDI/soundboard integration tests passed, so the prior stack-storage regression remains corrected. The processor render test failed only at twelve notes: 1,270.26 ms for the one-second render (RTF 1.27026). One-note timing was 395.001 ms and six-note timing was 880.176 ms. The build produced no artifact or release. The result does not validate real-time 12-note operation and does not establish acoustic quality.

## Soundboard model research finding — do not tune a generic plate by ear or frequency alone

The current `Soundboard::prepare()` creates a separable clamped orthotropic rectangular-plate Ritz basis. This is a provisional mathematical surrogate, not a measured grand-piano board. Berthaut et al. (2003, DOI 10.1016/S0003-682X(03)00065-3) report that detailed numerical models can match experimental modal behavior where analytical models have limitations. Corradi et al. (2017, DOI 10.1016/j.apacoust.2017.04.010) demonstrate a stronger workflow: update a geometry-aware FE model from measured modal data, represent rib/bridge gluing and crown/residual stress, and validate bridge point mobility against experiment.

The current implementation has no explicit instrument-specific rib, bridge, rim/support, crown or residual-stress geometry. Its generic modal frequencies differ from the Suzuki comparison list printed by the current test, but the compared board configurations are not proven identical; this is a calibration warning, not a quantitative model-error claim. Do not hand-adjust a few frequencies or synthesize arbitrary resonances. Replace or calibrate the board using a specified piano's measured modal basis or a geometry-informed reduced FE/substructure model. Fit complex bridge point mobility (magnitude and phase) at several positions and frequencies, and validate withheld positions/frequencies. Jointly validate modal shapes, residues/modal masses, damping and radiation transfer. Until then, the existing board is provisional and cannot support a claim of realistic piano soundboard reproduction.



## Addendum — component-level performance measurement (2026-12-17)

The previous performance acceptance test times the entire JUCE MIDI rendering pipeline. That figure is useful as a real-time gate but cannot identify whether cost is dominated by per-note coupled-course integration or the shared soundboard.

A test-only executable was added to measure these paths separately:
1. Prepare 1, 6, and 12 representative three-string course models at 48 kHz.
2. Render one second of each course population and retain each course's bridge-contact force trace.
3. Independently run the shared 1,083-mode soundboard for one second, replaying those traces and requesting the bridge ports associated with the active notes.
4. Report course milliseconds, board milliseconds, normalized per-course/per-sample costs, and a finite-output check.

This harness deliberately does not add timing calls to the real-time callback. Its course parameters are representative test values rather than a fitted piano scale, and the separate replay does not reproduce closed-loop course/board feedback. It is intended to localize computational cost, not certify end-to-end equivalence or sound quality. The existing actual-processBlock benchmark remains the end-to-end real-time gate.

Source commit: `c6d415fe28470f9b1dbbef9b9589483e0064f7c4`. Windows Actions #414 (`49873387890`) was pending at report time, so compilation and timing data remain unverified. No release artifact or acoustic success is claimed.


## 병합 충돌 해결 및 FP64 성능 최적화 — 2026-12-17

### 병합 충돌 해결

- PR #4 대상 main은 브랜치보다 두 커밋 앞서 있었으며, 공통 조상 이후 README.md에 후보 빌드 #247 공지 한 건만 추가되어 있었다.
- 작업 브랜치에는 더 최신 후보 #253 공지와 이후의 연구·개발 기록이 존재했다. 오래된 #247 공지를 되살리지 않고 브랜치의 최신 README와 전체 트리를 보존한 병합 커밋 6970b9a613e065c2be34f2fa188ed286f78220df를 생성했다. 부모는 기존 브랜치 헤드 24d0623337f8bb203d8b0cf0e8f092355dc3b530와 당시 main 헤드 7089528e752dc802e30117f4a54b220a12efd141이다.
- 브랜치 ref는 기대 헤드 SHA를 지정한 non-force 업데이트로 이동했다. 이후 GitHub PR #4는 mergeable=true를 반환했고, 상태는 CI 검사 진행 중인 unstable이었다. 이는 충돌이 해결되었다는 뜻이며, PR 자체를 병합했다는 뜻은 아니다.

### 기준 프로파일 — Windows Actions #414

- 실행: https://github.com/udjd2772/Gameand/actions/runs/49873387890
- Windows x64/MSVC Standalone 및 VST3 빌드 성공, CTest 9/9 성공, 진단 아티팩트 업로드 성공. Release 게시 단계는 건너뜀.
- 48 kHz, 48,000 샘플, 3현 코스 기준 독립 프로파일:
  - 1 voice: 코스 109.790 ms, 보드 199.408 ms.
  - 6 voices: 코스 672.847 ms, 보드 291.281 ms.
  - 12 voices: 코스 1,367.630 ms, 보드 446.606 ms.
- 12 voices에서 코스 비용은 voice-sample당 2.37436 μs, 공용 보드 비용은 출력 샘플당 9.30430 μs였다. 이 분리 측정에서는 코스가 더 큰 병목이다.
- 프로파일은 코스들을 독립적으로 실행한 뒤 힘 이력을 보드에 재생하는 방식이다. 실제 폐루프 피드백을 재현하는 end-to-end 수치가 아니며, 악기 음질의 검증도 아니다.

### 정밀도를 보존한 최적화

- source/physics/CoupledPianoCourse.cpp: 각 스트링의 모달-브리지 힘 합산을 네 개의 독립 FP64 누산 경로로 분할하고 고정된 쌍별 합산으로 결합했다. 모든 모드는 오름차순으로 한 번씩 계산하며 모달 힘, 감쇠, 가속도 및 브리지 결합 항은 유지했다.
- source/physics/ModalPiano.cpp: zone-major 브리지 포트 투영을 유지하면서 변위와 속도 합산을 각각 네 개의 독립 FP64 누산 경로로 분할했다. 모든 요청 포트와 1,083개 모드를 유지했다.
- 변경 커밋: 4cc1959a0293c71a26adce2884ce574f992e02f0, c247b227475123a25b65e6e92a8342e746790722.
- FP32 경로로 내부 계산을 이동하지 않았고, 모드 수·서브스텝·샘플레이트·폴리포니를 낮추지 않았다. 누산 순서만 변경되므로 결과의 회귀 및 오차 허용도는 Windows CTest와 프로파일 비교로 확인해야 한다.

### 검증 상태

- 최종 최적화 커밋 c247b227475123a25b65e6e92a8342e746790722의 Windows Actions #418 (49875643957)은 Configure 진행 중으로, 아직 빌드·CTest·새 프로파일 결과를 확인하지 못했다. 선행 코스 변경 #416 (49875627698)도 진행 중이다.
- 따라서 최적화 효과, 실시간 성능 개선, 음향 개선은 아직 입증되지 않았다. 사용자의 청음 승인도 없다. 다음 단계는 #418의 전체 로그와 새 1/6/12 voice 프로파일을 확인하고 기준치와 직접 비교하는 것이다.

## Windows Actions #420/#421 및 자유진동 FP64 경로 — 2026-12-17

- 이전 문단의 #418 진행 중 표시는 이후 #420/#421 결과로 대체한다. #420 (49878037788)은 MSVC Standalone/VST3 빌드는 성공했으나 CTest 8/9였고, 12음 processBlock이 1,100.37 ms(실시간 계수 1.10037)로 실패했다. 같은 소스 SHA의 PR 검사 #421 (49878047861)은 빌드 성공, CTest 9/9, 아티팩트 업로드 및 후보 릴리스 생성에 성공했다. 12음 processBlock은 880.95 ms(0.88095)였다. 이 차이는 실행 환경/부하에 따른 편차 가능성을 보여주므로 한 번의 통과만으로 성능 여유를 확정하지 않는다.
- #421 독립 프로파일(48 kHz, 48,000 samples): 1 voice course 86.286 ms / board 232.647 ms; 6 voices course 519.298 ms / board 361.319 ms; 12 voices course 1,039.46 ms / board 539.083 ms. #414 기준과 비교하면 코스 계산은 개선된 반면 보드 측정은 더 높게 나왔다. 이 프로파일은 분리 측정이며 폐루프 end-to-end 동작을 대체하지 않는다.
- #420의 별도 프로파일은 코스 1,364.6 ms / 보드 625.907 ms(12 voices)였으며, processBlock은 1,100.37 ms였다. 같은 커밋에서도 측정 변동이 커서 결과를 단정하지 않는다.
- source/physics/CoupledPianoCourse.cpp 커밋 a2dd6f82d9629f29a985aecf446771c27f5faff3에서 hammer contact와 damper contact가 모두 없는 자유진동 구간을 별도 FP64 모달 경로로 분리했다. 이 경로는 각 모드의 강성·기본 감쇠·역모달질량·브리지 결합을 모두 계산하고 4-lane 고정 합산을 유지한다. 비활성 해머 felt 형상 및 댐퍼 분기만 모드 루프 밖으로 제거했으며 모드 수, 물리 항, 서브스텝, 샘플레이트, 정밀도를 낮추지 않았다. 접촉이 활성화되면 기존 contact-aware 계산을 그대로 사용한다.
- 새 Windows Actions #422 (49880046849)는 위 커밋을 대상으로 실행 중이며, 빌드·CTest·프로파일 결과는 아직 확인되지 않았다. 문서 정책 실행 #144 (49880046918)는 성공했다.
- #421은 엔지니어링 후보일 뿐 음향 승인 빌드가 아니다. 후보 릴리스도 청음 승인/음악적 사용 승인을 명시적으로 보류한다. 실제 피아노 음색의 물리적 타당성과 사용자의 청음 평가는 여전히 미완료다.

## Candidate #424 verification and next measured bottleneck — 2026-12-17

Windows Actions #424 (run 49880263535, source `3419874c01aec07acd1ba64e2dea9215bd57619d`) completed on Windows x64/MSVC: Standalone/VST3 build passed, CTest 9/9 passed, artifact upload and candidate prerelease publication succeeded. Actual JUCE A4 diagnostic: 441.887 Hz estimated, periodicity 0.998831, peak 0.280905, RMS 0.030139. Six-note RTF 0.58561; twelve-note RTF 0.827338 (repeat diagnostic 0.828843). This is a useful improvement over the preceding failed twelve-note runs, but only one PR runner pass; retain a margin and repeat measurements.

The independent component profile at 48 kHz for 48,000 samples measured:
- 1 voice: course 75.3338 ms, board 228.928 ms.
- 6 voices: course 451.833 ms, board 359.661 ms.
- 12 voices: course 903.222 ms, board 532.922 ms.
- Normalized 12-voice costs: 1.56809 microseconds per course voice-sample and 11.1025 microseconds per board output sample.

Compared with #414, isolated 12-voice course time decreased about 34.0% (1,367.630 to 903.222 ms), while board time increased about 19.3% (446.606 to 532.922 ms). The course remains the larger isolated component at 12 voices; the soundboard is still a material cost. Since the isolated replay does not reproduce closed-loop feedback and the #420/#421 measurements varied, the next optimization must first repeat/profile the actual callback and identify hot subregions rather than changing the physics by intuition.

The #424 temporal-convergence check reported relative errors 0.00100766425 (1x) and 0.000201733197 (2x). Mechanical-only reciprocity and non-negative interface dissipation checks passed. Coupled acoustic validation remains open. All internal physical states, modal order, integration substeps, sample-rate options and polyphony capacity remain unchanged; no float32 narrowing was introduced into the physical state.

Artifact ZIP SHA-256: `88e0a10d8ca2e9d9a1633968363aacbf972052168ebcfc09a0e5c0811c83570e`. [Actions #424](https://github.com/udjd2772/Gameand/actions/runs/49880263535) · [candidate-build-424](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-424).

**Acceptance status: CI PASS / NOT APPROVED FOR LISTENING.** The soundboard geometry/radiation and bridge mobility remain uncalibrated against a specified piano. The measured pressure estimate is not calibrated SPL, and passing CTest does not establish realistic piano timbre.

## Windows #425 measurements and reciprocal-port profiling plan — 2026-12-17

Actions #425 (run 49883827665, source `f246ee20ee41e9870bb053eeef9818216d37f4d0`) completed Windows x64/MSVC Standalone/VST3 compilation, CTest 9/9, diagnostics and candidate prerelease. Actual JUCE processor diagnostics: six-note 456.720 ms (RTF 0.456720), twelve-note 637.818 ms (RTF 0.637818); A4 estimated 441.887 Hz, periodicity 0.998831, peak 0.280905, RMS 0.030139.

At 48 kHz / 48,000 samples the isolated component profile measured 1 voice course 59.175 ms / board 179.553 ms; 6 voices 382.567 / 257.388 ms; 12 voices 722.806 / 359.935 ms. Compared with #424, 12-voice course time decreased about 20.0%, board time 32.5%, and actual JUCE 12-note render 22.9%. The board's reciprocal-port projection is a plausible material sub-cost: `Soundboard::render()` first advances 1,083 modal recurrences and pressure radiation, then performs one 1,083-mode displacement/velocity reduction for every requested bridge zone. The benchmark currently requests all ports for each voice, but the mask deduplicates zones. The existing profile does not isolate this pass.

A diagnostic-only benchmark extension (`46149c349aca7886475ff0b3245b03b54403f52b`) runs the same 12-voice forcing through 0/1/4/8 requested reciprocal bridge-port zones. It retains all 1,083 modes, FP64 state, identical force input and 48 kHz / 48,000 samples. This isolates the projection overhead without changing the engine. Windows Actions results are pending. Only if measurements confirm a material projection cost should the implementation be changed; preserve all connected ports and exact reciprocal state.


## Windows #428 regression and measured bottleneck — 2026-12-17

Actions #428 (run 49887116260), source `8cba34f0df52d43a9523d65d740e73a2be6b4fb8`, completed Windows x64/MSVC configuration and Standalone/VST3 compilation. The first CTest invocation passed 9/9, but the workflow then runs additional standalone diagnostic executables; the repeated actual JUCE processor-render gate failed. This is an overall **CI FAILURE**, and artifact collection/release were skipped. Do not describe this run as a passing build.

The failing executable measured the 12-note render at 1,008.63 ms per approximately one second of audio (RTF 1.00863), just beyond its strict real-time threshold. Six-note render was 704.961 ms (RTF 0.704961). The earlier in-CTest render measured 998.765 ms (RTF 0.998765), showing that the test is close to the threshold and sensitive to run-to-run timing; the final dedicated gate is authoritative and failed. This does not justify relaxing the threshold or reducing model fidelity.

The same run's isolated 48 kHz / 48,000-sample component profile was: one course 93.2977 ms and board 274.465 ms; six courses 562.12 ms and board 446.208 ms; twelve courses 1,146.95 ms and board 645.176 ms. At twelve voices, the isolated course plus board profile totals 1,792.12 ms, so this synthetic component profile is not directly equivalent to the optimized production processor timing. It does show scaling pressure in both the course integration and shared-board update. The separate bridge-port projection profile costs 4.87325, 5.84706, 8.89154 and 12.9412 microseconds/output-sample for 0, 1, 4 and 8 requested zones respectively. Eight-zone projection therefore adds a measurable cost, but the profile alone does not establish that it is the sole production bottleneck.

The run also confirms that all nine CTest targets pass before the additional standalone gate, and that the MIDI integration diagnostic produces finite nonzero output (peak pressure 0.0322735 Pa, RMS 0.0025969 Pa at 1.5 m under provisional radiation parameters). These are software/mechanical diagnostics only: pressure is not calibrated SPL and there is no acoustic acceptance. The external bridge-port sign/symmetry check passed, but global discrete-time energy conservation remains unproven.

### Next profiling action

Do not change the modal count, physical constants, FP64 state, substep accuracy ceiling, sample-rate choices, or polyphony options. Profile the production processBlock by separately timing (a) each course's internal substeps, (b) per-voice board-port projection, (c) shared-board modal recurrence/radiation, and (d) output accumulation. Repeat each case enough times to report median and spread on the same runner. Only then optimize the measured hot path with bit-identical physical state evolution where feasible, and rerun the strict twelve-note gate. The energy-consistent simultaneous port redesign remains a separate physics correctness task, not a performance shortcut.

**Verdict: FAILED real-time gate / NOT APPROVED FOR LISTENING.** No artifact or release exists for Actions #428.


## Windows #430 profile instrumentation and result — 2026-12-17

Actions #430 (run 49894186319), source `afda0d055f6f71a471dece457e0f1b1dfc142f59`, completed Windows x64/MSVC configuration, Standalone/VST3 compilation, CTest 9/9, all subsequent diagnostic executables, and Windows artifact upload. Overall workflow conclusion: **SUCCESS**. This is a CI/build result, not acoustic approval.

The diagnostic-only change to `PhysicsComponentProfileTests.cpp` exposes the course integrator workload alongside timings. At 48 kHz / 48,000 samples, all tested voices used 3 internal substeps and 32 active modes per string:
- 1 voice: course 78.3605 ms; board 228.808 ms.
- 6 voices: course 472.437 ms; board 360.463 ms.
- 12 voices: course 945.799 ms; board 533.372 ms.
- Normalized 12-voice course cost: 1.64201 microseconds per voice-sample; board: 11.1119 microseconds per output sample.

The independent port projection profile measured 3.95160, 4.84602, 7.52858 and 11.0598 microseconds/output-sample for 0/1/4/8 requested zones. Compared with #428's 12.9412 microseconds at eight zones, the projection measurement is lower in #430, but the runner and source differ; do not attribute the change to a code optimization. It confirms that the projection scales materially with the number of requested zones. The 8-zone port projection accounts for roughly 7.1 microseconds/sample above the zero-zone benchmark in this isolated harness.

Actual JUCE processor diagnostics in #430:
- Single-note A4: 290.962 ms, RTF 0.290961; estimated pitch 441.887 Hz, periodicity 0.998831, peak 0.280905, RMS 0.030139.
- Six-note render: 587.098 ms, RTF 0.587098.
- Twelve-note render: 829.174 ms, RTF 0.829174.
The strict twelve-note real-time gate passed on this run, unlike #428. A single successful timing run does not erase #428's regression or establish stable headroom; repeatable same-runner measurements are still required. The processor's 44.1/48/96/192/384 kHz smoke diagnostics were emitted, but short smoke renders do not establish sustained real-time performance at every rate.

The MIDI-to-soundboard integration diagnostic reported peak pressure 0.0322735 Pa and RMS 0.0025969 Pa at 1.5 m under provisional baffled-front-face Rayleigh radiation and provisional board geometry. This is not calibrated SPL. Course/board diagnostic output still labels the lossless/coupled validation as pending soundboard/radiation calibration; the mechanical-only reciprocity sign/symmetry and non-negative interface-dissipation checks passed, but global discrete-time energy conservation is not established.

Windows artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49894187378/artifacts/17045301218), 71,560,397 bytes; SHA-256 `d86cc939ef520fb151d4d866f13948a41a456e3768ca9cc0ef311c2f50995ee0`; 14-day artifact retention. The workflow did not publish a versioned release for this push-triggered run.

**Verdict: CI PASS / 12-note timing gate PASS in this run / NOT APPROVED FOR LISTENING.** Continue with repeated callback profiling and a dedicated breakdown of course integration, board modal recurrence/radiation, and per-zone projection. Keep FP64 state, 32 modes/string, 3 substeps, all physics terms, and strict real-time gate unchanged.


## Felt-contact potential audit and correction — 2026-12-17

A review of the mechanical energy ledger found that `CoupledPianoCourse::storedEnergyJoules()` guarded the entire felt-contact free-energy expression behind `feltHysteresisRatio > 0`. This omitted the elastic felt compression potential in the default `epsilon=0` case even though the production contact law still applies the nonlinear elastic force `F=F_0 u^p`.

For each string, the recoverable potential corresponding to the elastic-plus-hereditary force law is

\[
V_f=F_0\delta_0\left[\frac{u^{p+1}}{p+1}-\epsilon u z+\epsilon\frac{p}{p+1}z^{(p+1)/p}\right],
\]

where `u` is normalized compression, `z` is the hereditary state, `p` is the felt exponent and `delta0` is the compression scale. In the non-hereditary limit, this correctly reduces to `F0*delta0*u^(p+1)/(p+1)`; it must not disappear.

Commit `e1b9041bd3c2f83ab5c02cc87fbdcf15e68b5efd` removes the incorrect guard and includes the complete expression unconditionally. No force, integration, physical state, modal resolution, sample rate, or audio-rendering operation was changed. This is a correction to the energy diagnostic, not an acoustic-model improvement.

The existing lossless-course energy-range regression now measures the corrected ledger for the default `epsilon=0` configuration. Windows Actions #433 (run 49896982534) is in progress for this source commit; CTest and the corrected energy range are pending. Actions #432 (run 49896352640) was cancelled by the newer run after configuration, before compilation or tests; it is not a pass or failure of the source. No coupled production-port energy conservation, soundboard calibration, or listening approval is claimed.

## 2026-12-17: bridge-port reduction profiling and FP64 unroll experiment

Windows run #437 (`49897972501`) compiled Standalone/VST3 but failed CTest 8/9 because the 12-note processor render took 1,005.87 ms for 1 second (RTF 1.00587). Six-note RTF was 0.70805. A PR validation run #439 (`49898021933`) built the same engine source at a docs-only commit and passed 9/9; 12-note RTF was 0.826915, repeated at 0.826639. The observed spread shows that the GitHub-hosted runner is variable and the hard real-time gate is sensitive near the threshold. It does not justify changing or relaxing the gate.

The isolated profile at #437 measured, for 48,000 samples at 48 kHz, 12-course integration 1,177.55 ms and board processing 625.303 ms. The independent projection harness measured 4.80060 microseconds/output-sample with no requested ports and 12.9665 microseconds with eight requested zones. The same-source #439 profile measured 953.766 ms course, 533.058 ms board, and 11.2128 microseconds for eight-zone projection. The projection's added cost is measurable, but total isolated component timings are not equivalent to production callback time and are not to be summed as a real-time verdict.

Source commit `4b58a9b5c5f2090539b49753d7ea1d7a900f3086` introduces four independent FP64 accumulators in each requested-zone displacement/velocity reduction. All 1,083 modal terms are still included. Only summation grouping changes; no state precision, modal resolution, force law, or time step is reduced. This is an experiment, not yet a demonstrated optimization. Actions #440/#441 must establish compile/test correctness and compare projection/processor timing. Revert if numerical tolerances regress or performance is not repeatably better.

The current coupled board remains a staggered sample-held interface with provisional parameters. Reciprocity/sign and local dissipation diagnostics do not establish a global discrete-time energy balance. The generic board modal/radiation model is not fitted to a named instrument. No acoustic calibration or user listening acceptance is claimed.


## 2026-12-17 — Four-lane FP64 bridge-port reduction: Windows validation

The implementation at `4b58a9b5c5f2090539b49753d7ea1d7a900f3086` splits the full-mode displacement and velocity dot products into four independent FP64 accumulators, followed by a scalar tail. It retains all 1,083 modes and does not change physical coefficients, state precision, integration substeps, or the port force law. Since the reduction order differs, the numerical effect must be assessed explicitly.

Windows x64/MSVC Standalone/VST3 and CTest 9/9 passed in Actions #440 and #443. At 12 voices and 48 kHz, the isolated 8-zone projection measured 8.87518 µs/output sample (#440) and 9.40485 µs/output sample (#443), compared with 11.2128 µs in #439 before the experiment. This is encouraging but not yet a controlled repeated same-source A/B: hosted-runner noise and adjacent profile values vary. #440's 12-note JUCE RTF was 0.7644 (repeat 0.7613); #443's was 0.8409. Both beat the prior #439 reading of 0.8269, but the spread shows why one-run claims are unsafe.

The profile is component-isolated and does not measure the full production callback or prove that projection dominates end-to-end cost. A follow-up must compare repeated runs of the same binary, preserve all zone-count conditions, and test numerical error against a reference summation. Keep this experiment only if repeatable performance improvement and bounded numerical residual are both demonstrated.

Artifacts: #440 [ZIP](https://github.com/udjd2772/Gameand/actions/runs/49899996599/artifacts/17046263970), SHA-256 `60d639df7ace40d5b3d73db5e6b1d49bcb29da956aefaa03e795703776c8acf0`; #443 [ZIP](https://github.com/udjd2772/Gameand/actions/runs/49900281716/artifacts/17045109469), SHA-256 `0944aefcfcad8290e545de85fdcca569e4b0c99ab686ea49f5281d69564e2389`. Neither is listening-approved. The coupled energy and acoustic validation warnings remain open.


## Numerical reference regression under Windows validation — 2026-12-17

Test commit `4be9af587c9b7e70ddb20a7bac867c9c1425aa68` upgrades the complete 1,083-mode impulse-response reference in `ModalPianoTests.cpp` from serial double accumulation to a long-double reference sum. The production path remains four-lane FP64; no engine behavior is changed by this test. Windows Actions #447 has configured and is compiling Standalone/VST3; CTest and numerical tolerance result are pending. Do not infer a pass from compilation.


## Validation scheduling note — 2026-12-17

PR Actions #447 was cancelled during compilation after newer commits arrived; no tests ran. Push Actions #446 targets the same test commit and remains in progress during Standalone/VST3 build. The numerical reference test result is pending.


## MSVC precision portability correction — 2026-12-17

MSVC long double does not provide precision beyond double. The numerical reference test was therefore corrected to use Neumaier-compensated FP64 accumulation instead of relying on long double. Test commit `eb4b7296af523a33e593da2d92e34d7eb5b7447a` contains this correction; a fresh Windows validation is required.


The test now checks both full-modal port displacement and velocity projections against independently compensated reference values (test commit `cc33c7c4a58e3bb1cb979376888b103f622ab556`). Windows/MSVC validation is pending.


## Windows/MSVC compensated port regression — runs #455 and #457

The Neumaier-compensated FP64 reference test (including separate displacement and velocity checks) passed on Windows x64/MSVC in [#455](https://github.com/udjd2772/Gameand/actions/runs/49903723915): Standalone/VST3 build succeeded, CTest 9/9. The actual JUCE renderer produced 12-note RTF 0.607107 and six-note RTF 0.441025; A4 estimate 441.887 Hz and periodicity 0.998831. The artifact is [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49903723915/artifacts/17050255318), 71,562,387 bytes, SHA-256 `1da69e404826d5afebf05292f3e4540b1829bc748025a1153d554a8588788c17`.

The identical engine/test source was repeated in [#457](https://github.com/udjd2772/Gameand/actions/runs/49903781658) (docs-only PR head); it also passed CTest 9/9. Its 12-note RTF was 0.921759 (repeat 0.925025), versus #455's 0.607107. Isolated 8-zone projection was 7.42383 µs/output sample in #455 and 10.5041 in #457. The 0-zone baselines were 3.28036 and 4.85174 µs. These large shifts on the same source show runner noise is material; a speedup percentage cannot be claimed from these comparisons. A controlled same-runner A/B or repeated interleaved baseline/experiment is required.

Both logs continue to label acoustic/coupled physical validation as pending or failed pending final acceptance. The processor's diagnostic label also says failed pending final acceptance. Passing CTest validates the implemented assertions, not piano realism, SPL calibration, or global discrete energy balance. The provisional pressure diagnostic (0.0322735 Pa peak / 0.0025969 Pa RMS at 1.5 m) is not calibrated SPL. No user listening approval exists.


## Controlled projection benchmark follow-up

The large run-to-run variation on identical source in #455/#457 makes the earlier single-shot zone timing unsuitable for a percentage speedup claim. The benchmark harness is now being revised to warm the board/code path, repeat each zone count three times, rotate the order between rounds, and report median/min/max. This should expose the distribution rather than hide it behind one wall-clock sample. It remains an isolated microbenchmark, not a production callback timing. Test-only commits `5ada1d374ba1e469c0d1d4c85af0f1f355a76daf` and correction `e57a74b548fa06be9598c2aef7cdecdeb506bae0`; corrected Windows validation #462 is pending.


## Production course–soundboard coupling audit — 2026-12-17

A fresh source trace at the benchmark branch head found that the production port is reciprocal in force routing but remains a staggered sample-held interconnection. `GameandAudioProcessor::renderVoiceMix()` reads the shared board port once per voice, holds that state through `CoupledPianoCourse::renderOneSample()` and all of its internal substeps, queues each course reaction, and advances the shared board only after all voices. `Soundboard::render()` then projects the next port state from the updated full active modal bank. This is not a simultaneous coupled update.

`CoupledPianoCourse::storedEnergyJoules()` includes the local interface spring potential against the held external displacement, but does not include shared soundboard modal energy or a complete discrete interface-work term. A local course energy trace is therefore not a global production energy proof. The detailed source trace, sign conventions, and required tests are in [PRODUCTION_COUPLING_AUDIT_2026-12-17.md](PRODUCTION_COUPLING_AUDIT_2026-12-17.md).

Next physical gate: instrument the production interface to record course/board energy, power-conjugate force and velocity, discrete interface work, modeled damping, and the residual of the complete energy balance. Repeat impulse and strike tests over substep and sample-rate refinements, then extend from one course to distinct bridge zones and chords. Select a passive discrete-time mobility coupling or monolithic solve only after the measured residual and conditioning justify the design. Preserve FP64 and every active board mode. No user listening approval or calibrated acoustic model is available.

At this report update, Windows Actions #462 was still compiling; the new audit commit's Windows run #465 had started, and documentation-policy check #243 passed. Neither Windows run has a final build/test result yet.


## Completed Windows verification — #462 and #467

The corrected repeated benchmark commit `e57a74b548fa06be9598c2aef7cdecdeb506bae0` passed Windows x64/MSVC Actions [#462](https://github.com/udjd2772/Gameand/actions/runs/49906577111), including Standalone/VST3 and CTest 9/9. Warmed three-trial medians for 0/1/4/8 zones were 4.15371/4.85305/6.92258/9.69051 µs per output sample; 8-zone min/max 9.68954/9.72360. The audit commit `72b5baad26b83143b1712a78dddbb0873170a734` passed Windows Actions [#467](https://github.com/udjd2772/Gameand/actions/runs/49907531473), CTest 9/9. Its 12-note JUCE RTF was 0.763513 (repeat 0.762220), six-note 0.5464. Repeated 0/1/4/8-zone medians were 3.95258/4.58412/6.57468/8.90733 µs/sample; 8-zone min/max 8.884/8.969. The two runs are not a controlled A/B; the four-lane projection speedup remains unproven.

#467 artifact: [Windows ZIP](https://github.com/udjd2772/Gameand/actions/runs/49907531473/artifacts/17050627806), SHA-256 `c95c1b2b02bcfac19e7584b928a84de0b53c83e5a9613795877117d36a1343d7`; [candidate-build-467](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-467). Both #462 and #467 retain all 1,083 board modes and FP64 state. The physical diagnostic messages still flag full coupled-course/bridge/acoustic acceptance as failed or pending. Passing CTest is not a listening approval.

#464 and #465 were cancelled by subsequent branch updates; neither is a source/test failure. #466 was likewise cancelled. The latest relevant Windows run is #467 and is a completed PASS.


## Full soundboard modal-energy diagnostic added — 2026-12-17

Source/test commits `efa0bc21c34098f869dac0c7ec67f719e57df431`, `3f1cf2ebdd3a08b6ed4ed2262ed4f54e673a73cb`, and `23c7719ffdccfb2394b64939fd7ad3b02e320588` add `Soundboard::modalEnergyDiagnosticJoules()`. It traverses the complete active modal bank in FP64 and reports the mechanical proxy Σ[0.5 m v² + 0.5 m ω² q²], with velocity estimated from the recurrence's backward difference. Tests verify zero energy after prepare/reset, positive finite energy after force excitation, and zero after reset.

This is deliberately named and documented as a diagnostic proxy, not an exact invariant of the damped second-order recurrence. It does not yet include a discrete recurrence-consistent energy correction, radiation/damping work, or the course/board interface work. It is an enabling measurement API, not a claim that the coupled system now conserves energy. It does not modify audio rendering, recurrence coefficients, FP64 precision, or the 1,083-mode bank. Windows x64/MSVC validation is pending.


## Substep-integrated production bridge reaction — 2026-12-17

The production course-to-board load was previously the final internal-substep value of the spring/dashpot reaction, even though the shared soundboard advances only once per output sample. This discarded the within-sample force history. The course now trapezoidally integrates the reaction at each internal substep boundary and exports the average over the complete output-sample interval. The processor applies this average force to the shared board. The original instantaneous reaction getter remains for local diagnostics.

The correction preserves the substep-integrated force impulse by construction:
`F_sample = (Σ 0.5 (F_j + F_{j+1}) Δt_sub) / Δt_output`.
A regression checks the external-port reaction remains finite and positive under a defined board displacement. It does not yet compare total interface work or prove energy conservation.

The board port is still sample-held during course integration, and all courses still update before the board advances. Consequently, this change is only a more faithful force-time reduction, not a passive simultaneous coupling. Required next measurement: record course and board port velocities, force impulse/work on both sides, course stored energy, board modal-energy proxy, damping/radiation work, and a scale-aware residual; repeat at increasing internal substep factors and sample rates before selecting a new coupling solver.

Final source/test head: `d8f91984d315633fbbf2fb3df41b62b575373cf4`. Windows Actions #477 (run `49911307246`) is pending. The previous #473 Windows candidate passed CTest 9/9 but predates this code change and is not a listening-approved build. FP64 is retained and the soundboard still uses all 1,083 active modes.


## Regression fixture lifecycle correction — 2026-12-17

Windows run [#477](https://github.com/udjd2772/Gameand/actions/runs/49911307246) compiled the sample-average interface-force change, but CTest reported 8/9: the new external-port regression failed because the fixture called `setExternalBoardPortState()` before `strike()`. The latter invokes `reset()` and clears the external port activation. The fixture now follows the actual lifecycle order: prepare, strike/reset, then set the external port state, then render. Correction commit: `6f21169cc20266bfe673a0250bb05fe98e78c456`.

No threshold was loosened and no production force code was changed in this correction. The corrected fixture must pass Windows CTest before the sample-averaged reaction can be considered verified. #477 also reported a 12-note processor RTF of 0.94029 and board processing profile of 10.57 µs/output sample at twelve voices; these measurements are recorded as runner diagnostics only, without claiming a performance regression or improvement absent a controlled same-runner baseline.


## Windows verification — Actions #483 — 2026-12-17

The corrected source/test head `d0113906613b08fa12c049e88b70cefeede930b9` passed Windows x64/MSVC [Actions #483](https://github.com/udjd2772/Gameand/actions/runs/49913050134). Step-level status confirms Standalone/VST3 compilation, physics unit tests, shared-hammer coupled-course diagnostics, isolated moving-bridge diagnostics, deterministic A4 contact/bridge diagnostics, actual JUCE processor MIDI-render diagnostics, artifact collection/upload, and PR diagnostic release publication all succeeded. Documentation policy [#280](https://github.com/udjd2772/Gameand/actions/runs/49913050514) passed. Artifact ID `17051739004`, digest `sha256:d5ab03a50dd2e1cb33e916aba822968e36fd2aec71a72b095a8b0372e8f08941`; release [candidate-build-483](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-483), ZIP digest `sha256:2c77d7383295c0dad4f2fb8b0758c9efde2275059fc7f9f6b5d7a38e86ece3f3`.

This validates the corrected sample-averaged external bridge reaction on Windows but does not prove a global course/soundboard energy balance, passive simultaneous coupling, calibrated acoustic radiation, or listening acceptance. The current sample-held port remains the main coupling limitation. Next: add a recurrence-consistent discrete-time global energy/work ledger with explicit port sign conventions, interface work on both sides, course/board energy changes, modeled damping/radiation losses, and substep/sample-rate convergence. Test one course, two spatially separated courses, then multi-note cases. Use the measured residual to choose a synchronized monolithic or passive discrete-time mobility/admittance interconnection. Preserve FP64, all 1,083 board modes, temporal accuracy, and the requested user configuration options.

**Verdict: CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.** See [WINDOWS_VALIDATION_2026-12-17_483.md](WINDOWS_VALIDATION_2026-12-17_483.md) for artifact and full run identity.


## Shared-board discrete-time energy ledger design audit — 2026-12-17

A line-by-line source audit of the course integrator and shared soundboard confirms a staggered sample-held port, not a common substep state: course internal substeps use fixed external board displacement/velocity; the course exports a trapezoidal sample-average contact force; the soundboard then advances one recurrence step. The course energy function treats an external board as imposed, while the board energy diagnostic estimates velocity by backward difference. These quantities do not form a global invariant when simply added. The interface dashpot power `c(v_c-v_b)^2` is locally non-negative but is not the complete port-work ledger.

The new [shared-board energy ledger design](SHARED_BOARD_PORT_ENERGY_LEDGER_DESIGN_2026-12-17.md) specifies reciprocal port signs, separate subsystem storage, spring energy counted once, source work, damping/radiation dissipation, interface work on both sides, scale-aware residual, solver candidates, and regression matrix. It explicitly requires exact discrete energy accounting for the recurrence and integrator actually used; a continuous-time formula or the current modal proxy is not sufficient.

This step changes documentation only. No code has yet implemented the ledger or synchronized board/course solve. Actions #486 passed on docs head `0d937360e08467c4f9c4abdc55810be4d5a012c1`, which contains the same engine source validated in #483; it is not evidence of new physics behavior. Documentation policy #288 passed.

**Current verdict: documentation/design audit complete; energy-ledger implementation and acoustic validation remain open. No physical or listening success claim.**


## Recurrence-consistent soundboard storage diagnostic — 2026-12-17

Implemented a second soundboard energy diagnostic derived from the discrete recurrence itself, rather than the prior backward-difference velocity proxy. For a free damped modal recurrence with roots (r e^{\pm i\phi}), the quadratic form (q_n^2+r^2q_{n-1}^2-2r\cos(\phi)q_nq_{n-1}) is positive definite for the retained non-degenerate modes and contracts by (r^2) per unforced step. It is scaled by the modal continuous stiffness factor to report a joule-scaled state-storage diagnostic. The implementation derives (r) and (cos\phi) from the actual stored recurrence coefficients and traverses every active mode in FP64.

This is an exact homogeneous-recurrence storage identity, not a complete forced-system energy/work balance. Input force work and damping/radiation work are not accumulated; no course/board interface passivity claim follows. The previous backward-difference diagnostic remains unchanged. A test now checks positive finite storage after excitation, strict reduction during 128 unforced recurrence steps, and reset-to-zero. All 1,083 modes and the audio recurrence are unchanged.

Commits: `42939f1` API, `911f6e2` implementation, `b5df756` regression. Final Windows build/test is queued in [Actions #494](https://github.com/udjd2772/Gameand/actions/runs/49919250405); earlier intermediate runs #491–#493 do not supersede the final test run.

**Verdict: new diagnostic and regression committed; Windows validation pending; global energy ledger, synchronized coupling, acoustic calibration and listening acceptance remain incomplete.**

## Opt-in energy ledger: performance regression and verified recovery — 2026-12-17

The first forced-work ledger implementation performed additional per-mode state-storage and work calculations inside every soundboard render sample. Windows testing exposed a six-note real-time failure (1.032 s render time for 1.000 s audio at 48 kHz). That overhead was not retained on the production path. The ledger is now explicitly opt-in and disabled by default; its dedicated regression enables it. This preserves the full FP64 modal bank and unchanged recurrence while keeping diagnostic arithmetic out of ordinary rendering.

Windows Actions #507 on `ba969afa450aaf6bde2c1897bf033aa329638257` passed Standalone/VST3 compilation and CTest 9/9. JUCE MIDI diagnostic: A4 estimate 441.785 Hz, periodicity 0.998846, peak 0.280964, RMS 0.0296588; six-note/twelve-note RTF 0.442788/0.607959. The 12-voice isolated course+board profile summed to 1,092.72 ms for 48,000 output samples; 8-zone soundboard projection median was 7.79696 µs/sample. These numbers are hosted-runner diagnostics, not device guarantees.

Importantly, several diagnostic programs still print explicit **FAILED pending physical/final acceptance** labels for lossless/damped coupling, moving bridge and final JUCE MIDI acceptance. The workflow's 9/9 result means the diagnostic programs executed and their coded regression assertions passed; it does not convert their physical validation labels into success. No measured-piano fit, complete global energy/work identity, listening approval, or acoustic realism is established.

Artifact: [Windows x64 CI artifact](https://github.com/udjd2772/Gameand/actions/runs/49923255200/artifacts/17056007777), SHA-256 `916325a6a01e0f974238b76dddd6727018e4704092b6c46dd0b9fefadfe11761`.

**Verdict: CI PASS; physical/acoustic validation and user listening approval remain NOT APPROVED.**


## Sparse bridge-force zone optimization and Actions #519 — 2026-12-17

The board's modal force accumulation previously visited every bridge zone for every active mode, although most zones had zero force. The implementation now records submitted force zones in a bit mask and iterates only those active zones while still updating every retained board mode. Bridge-port projection continues to include every active mode. This is an exact sparse-input optimization, not a reduced-order approximation: all 1,083 modes, FP64 state, and recurrence coefficients are preserved.

A two-zone linear superposition regression was added: the simultaneous two-zone response is compared with the sum of independently excited boards for radiated pressure and both bridge-port displacement and velocity. Its tolerance uses the sum of individual response magnitudes so cancellation does not cause a false failure. Windows Actions #519 passed the build and all nine CTest targets.

The #519 processor diagnostic measured 12-note RTF 0.976561 (repeat 0.980302), six-note RTF 0.665066 (repeat 0.657916). The 12-voice isolated course+board component profile still totals 1,806.59 ms per 48,000-sample second; eight-zone port projection costs a median 13.1565 µs/sample. These measurements are not contradictory: the component profile isolates a path and has different call/measurement boundaries than the complete JUCE processor render. The 12-note render is only narrowly under real time on this hosted runner and requires more headroom and repeated-run stability.

The run's MIDI diagnostics estimate A4 at 441.785 Hz with periodicity 0.998846 and report peak 0.280964 / RMS 0.0296588. The test still explicitly labels final JUCE MIDI acceptance pending. Coupled-course energy conservation, damped calibration, two-way board coupling calibration and moving-bridge full-piano validation also remain open. The 9/9 CTest result confirms coded regression execution, not physical validity or acoustic acceptance.

Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49932688346/artifacts/17060608349), 71,565,402 bytes, SHA-256 `a44539fb7e6e4dc48466182a5c14f54d7e10f7237d069ec3de44245f0929b3b4`.

**Verdict: sparse input optimization and superposition regression pass; real-time performance has insufficient margin; physical/acoustic acceptance remains open.**


## Explicit bridge-mask conversion and Actions #535 — 2026-12-17

The bridge-port cache mask assignment now explicitly casts the requested-zone bitset to `std::uint8_t`. The mask represents only the fixed eight bridge zones, so the conversion is bounded by the existing mask width. This clears MSVC C4244 at the assignment without altering port activation, recurrence, FP64 calculations, or the 1,083-mode soundboard.

Windows Actions #535 passed Standalone/VST3 build and all nine CTest targets. The prior C4244 warning is absent. Actual JUCE processBlock MIDI diagnostics measured 6-note RTF 0.494330 (repeat 0.493934) and 12-note RTF 0.714926 (repeat 0.718395). Eight-zone port projection median was 8.13379 µs/output sample. Hosted-runner timing is variable and not a guarantee for target PCs.

Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49936976186/artifacts/17064140764), 71,565,089 bytes, SHA-256 `4be62cb388d5701a94fce6756e7423894d13223191812bd2f037c58b5a32124b`.

Physical acceptance is still open: lossless coupled-course energy conservation, damped physical calibration, measured two-way bridge/soundboard calibration, moving-bridge full-piano validation, and final JUCE MIDI listening acceptance are not passed. A4 frequency/periodicity diagnostics alone do not establish piano realism.

**Verdict: compiler warning cleanup and Windows coded regressions pass; acoustic and physical validation remain NOT ACCEPTED.**
