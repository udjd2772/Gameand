# Development status

> **Current source snapshot (2026-12-17):** `7425db9e73675a4f45c3675378e564d565b72a06` on `physics/soundboard-modal-redesign`. Windows x64/MSVC Actions [49942020431](https://github.com/udjd2772/Gameand/actions/runs/49942020431) passed Standalone/VST3 build and CTest 9/9. Versioned diagnostic release: [candidate-build-543](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-543); [artifact](https://github.com/udjd2772/Gameand/actions/runs/49942020431/artifacts/17065702209), SHA-256 `43b9ea75baf0e86893178a3b723edb852eab88bc5d5fe5f37ce404c96a4ec0d0`. **NOT APPROVED FOR LISTENING OR MUSICAL USE.** The preceding source head failed its physics test; the current commit fixes hammer-separation detection from the contact-force transition. See [candidate #543 report](WINDOWS_CANDIDATE_543_AND_COUPLING_GATE_2026-12-17.md).

## Current source architecture

- Production processor: 12 voices, one shared-hammer `CoupledPianoCourse` per played key, 1/2/3 stiff-string modal banks, one course bridge coordinate.
- Shared body: 1,083-mode orthotropic clamped-Ritz soundboard approximation, eight spatial bridge-force zones, complex baffled-front-face Rayleigh transfer to a reference receiver.
- Mechanical state and DSP calculations remain FP64; all 1,083 soundboard modes remain active.
- The production route is a staggered, sample-held two-way port, not a synchronized energy-conserving solve. The board state is held during each course's internal substeps and the board advances once after course updates.
- Latest actual JUCE diagnostics: A4 estimate 441.785 Hz, periodicity 0.998846; 6-note RTF 0.601545 and 12-note RTF 0.818438 on the hosted runner. These are not acoustic calibration or device guarantees.
- Global course/board energy balance, measured modal/acoustic calibration, moving-bridge full-piano validation and explicit listening approval remain open.

## Latest Windows gate

- Candidate #543 / run [49942020431](https://github.com/udjd2772/Gameand/actions/runs/49942020431): Windows build and CTest 9/9 PASS; diagnostic artifact uploaded; not listening-approved.
- Previous intermediate source `a358078474e3952d1d00dcda20bbdc3eee544162`: physics test failed in runs [49940529247](https://github.com/udjd2772/Gameand/actions/runs/49940529247) and [49940521507](https://github.com/udjd2772/Gameand/actions/runs/49940521507). The later `7425db9` commit fixes hammer separation detection from the contact-force transition.
- Keep failed intermediate results visible; do not retroactively label them as passes.

## Next implementation gate

Implement allocation-free production-interface energy snapshots, then a synchronized single-course/soundboard reference step with a shared substep grid. Measure force impulse, power-conjugate port work, separate subsystem storage, modeled dissipation and scale-aware residual. Validate single-course, two-zone and multi-note cases at multiple substep counts and sample rates before selecting a production solver. Do not alter precision, remove modes, or hide residuals with gain/damping changes.

---

## Current source architecture (supersedes older snapshots below)

- Production processor: 12 voices, one shared-hammer `CoupledPianoCourse` per played key, 1/2/3 stiff-string modal banks, one course bridge coordinate.
- Shared body: 1,083-mode orthotropic clamped-Ritz soundboard approximation, eight spatial bridge-force zones, complex baffled-front-face Rayleigh transfer to a reference receiver.
- Latest source: `0b5fc60445307aa8ece7701d81290b4533d15a7c`; active PR #4.
- The production route now has a staggered two-way port: board displacement/velocity is fed to each active course, and course reaction force is fed back to the shared board on the next sample. The port includes all 1,083 retained board modes at active spatial zones, but its sample-held delay is not an energy-conserving simultaneous coupling scheme. Bridge/felt values, board geometry/modal residues and radiation pressure are not calibrated to a named piano.
- No measured unison detuning, full damper/pedal mechanism, sympathetic inter-note coupling, case/lid/rear radiation or room model.

## Recent Windows gate history

| Run | 6-note factor | 12-note factor | Result |
|---|---:|---:|---|
| #264 / 49697772857 | 0.827 | 1.142 | Failed 12-note real-time gate |
| #269 / 49700045956 | 0.738 | 1.073 | Failed 12-note real-time gate |
| #270 / 49701832585 | — | — | Cancelled intermediate commit |
| #271 / 49701838913 | 0.612 | 0.876 | Windows build/tests passed; acoustic status still rejected |

Run #271 artifact: [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49701838913/artifacts/16955173724). No Release was published. Do not equate the successful runner result with user acceptance.

---

# Development status

## Current verdict

**All current listening builds are rejected.** The user reports that the latest build has reverted to electronic noise rather than a recognizable piano tone. Windows CI run [49546025733](https://github.com/udjd2772/Gameand/actions/runs/49546025733) completed its runner steps, but this is diagnostic metadata only and has no project acceptance value. It does not validate acoustic quality. The associated modal-engine build [49543144055](https://github.com/udjd2772/Gameand/actions/runs/49543144055) is withdrawn as an instrument build and must not be recommended for listening use.

## Reset decision — 2026-12-15

The existing 48-mode analytic string plus 12-mode rectangular-plate prototype is no longer the accepted engine architecture. Do not attempt to fix its sound by raising gain, applying EQ, adding artificial harmonics, or increasing the number of arbitrary resonators.

Rebuild in physically testable layers:

1. **Single speaking string:** derive modal frequencies and damping from physical tension, linear density, bending stiffness, and length. Validate the actual string displacement/velocity waveform, frequency spectrum, inharmonicity, decay, and numerical energy behavior across bass, middle, and treble registers.
2. **Hammer/felt contact:** use a measured or literature-grounded nonlinear viscoelastic contact law, including contact separation and energy dissipation. Check momentum and energy exchange, not merely contact duration.
3. **Bridge coupling:** connect string termination to a dynamic bridge mobility/impedance. The bridge must feed motion/force back into the string; a one-way force injection into an unrelated resonator bank is insufficient.
4. **Soundboard:** use an orthotropic, spatially distributed model or a reduced model derived from measured/validated plate dynamics. Do not assign arbitrary plate constants and call them piano parameters.
5. **Radiation:** calculate or approximate radiated acoustic pressure from the soundboard velocity field with physically defensible frequency and spatial behavior. Output gain is calibration only, never a tone-generation mechanism.
6. **Piano structure:** only after the single-string path is credible, add unison string courses, detuning, longitudinal coupling, dampers, sustain/una-corda pedals, and sympathetic resonance.

## Known defects and reasons for rejecting the current modal prototype

- The current string frequencies are imposed from the requested MIDI pitch and only indirectly related to provisional physical parameters; this is not yet a complete per-key calibrated scale model.
- The hammer is a simplified compression-power/dashpot contact, without measured felt hysteresis, shank flexibility, or an energy audit.
- The string drives the soundboard one-way. There is no dynamic bridge mobility feedback, so the coupled decay and impedance interaction are absent.
- The soundboard is represented by only 12 simply-supported isotropic plate modes with provisional dimensions, material values, damping, and radiation weights. It omits rib/bridge heterogeneity, orthotropy, crown, residual stress, and measured modal shapes.
- The returned soundboard quantity is a radiation proxy multiplied by a provisional scalar. It is not a calibrated acoustic pressure at a microphone position.
- Existing tests mostly check finite values, nonzero response, approximate periodicity, and that different key positions produce different outputs. Those assertions can pass while the instrument sounds like electronic noise.
- The six-voice limit and lack of proper piano string courses are not acceptable for a final 88-key instrument.

## Research basis to follow

- Chaigne and Askenfelt (1994), *Numerical simulations of piano strings I & II*: derive the struck-string model and compare simulations with measured piano tones.
- Chabassier, Chaigne and Joly (2013/2014), *Modeling and simulation of a grand piano* / *Time domain simulation of a piano*: coupled nonlinear hammer/string, bridge, orthotropic Reissner–Mindlin soundboard, and acoustic field with energy-aware numerical schemes.
- Boutillon (1988) and Stulov (1995): experimental nonlinear and hysteretic hammer-felt models.
- Miranda Valiente et al. (2024): soundboard dynamics affect string vibration, bridge force, and decay; even reduced soundboard models must preserve coupling behavior.
- Chaigne, Cotté and Viggiano (2013): soundboard mode localization, bridge spatial filtering, and radiation directivity are strongly geometry-dependent.

References and links are maintained in [RESEARCH.md](RESEARCH.md). They are design evidence, not proof that this implementation already matches a piano.

## CI and release policy

- Windows x64 Standalone and VST3 only; build, tests, and packaging run on GitHub-hosted Windows Actions.
- Preserve all previous build records. Mark rejected artifacts WITHDRAWN; do not erase history or silently replace releases.
- Every new engine layer must have deterministic offline-render tests, frequency/spectrum/decay checks, stability and energy checks, and a Windows Actions build.
- A runner-reported completionful compile or generic unit-test pass is never sufficient to label a build a piano listening release.
- No recorded piano audio, multisamples, SoundFonts, prerecorded wavetables, or convolution impulse responses may be used as musical tone sources.


## Additional audit — 2026-12-15 (post-listening failure)

A source-level audit of commit `7ac0da0840485ef4d90c37933d5e26e09f340f23` found that the current audio path still cannot be treated as a calibrated piano model:

- `PluginProcessor.cpp` fixes string tension at 700 N, invents speaking length from a MIDI-note exponential, then solves linear density backward from the equal-tempered MIDI frequency. This makes pitch the input constraint and the supposed physical scale parameters dependent outputs; it is not a measured piano scale design.
- The current note path outputs a bridge-proximal transverse string-velocity proxy directly. There is no coupled bridge mobility, soundboard, or acoustic-radiation subsystem in the active processor path.
- The felt contact uses a memoryless compression power law plus a one-sided damping term. It has no hysteresis state, measured force/compression fit, or complete hammer/string energy ledger.
- The unit tests validate periodicity against the same model's analytical target and validate finite/nonzero output. They do not compare spectral envelopes, decay curves, hammer contact data, or radiated pressure against an independent acoustic reference. A passing test therefore cannot approve the sound.

The Windows Actions run `49546025733` on this commit completed its runner steps (configure, MSVC build, physics tests, artifact collection and upload). This is an engineering build only. Its success is not evidence of piano timbre; the listening failure remains the controlling acceptance result.

### Next implementation gate — calibrated single-string scale

Do not derive linear density from the requested MIDI frequency. Introduce a documented per-register/per-key scale parameter source containing speaking length, tension, linear density, and bending stiffness (including wound/unwound string transitions and the appropriate one/two/three-string courses). Derive modal frequencies from those parameters and report the resulting tuning error and inharmonicity against a declared reference scale. Missing values must remain explicitly uncalibrated rather than being silently synthesized from MIDI pitch. Add independent regression tests for the parameter table, modal frequency, inharmonicity, and frequency-dependent decay before reconnecting the hammer or soundboard.

No new listening release is approved by this audit.

## Hammer-contact implementation update — 2026-12-15

The active `StiffString` audio path no longer uses a compression-only damping term. It now evaluates the signed rate-dependent contact law

`F = k(δ^p + α d(δ^p)/dt)`

with unilateral contact clamping, so the felt resists both loading and unloading instead of adding damping only while the hammer moves inward. The processor supplies a provisional `alpha = 0.25 ms`. This follows Stulov's experimentally motivated model-II approximation (A. Stulov, *Two Nonlinear Hysteretic Models of Piano Hammer*, ISNA 2016, pp. 1–3; https://www.ioc.ee/~stulov/ISNA16.pdf). The cited work reports that model parameters are fitted against measured hammer force/compression histories; our current alpha and stiffness are not yet fitted to a specific piano hammer.

This is a meaningful correction to the active contact force law, but it is **not** the full hereditary convolution model and does not yet establish a calibrated piano tone. The single-string scale, bridge feedback, soundboard and radiation remain separate acceptance gates. The existing unit tests were updated to validate the renamed relaxation-time parameter, but no Windows Actions run has yet been returned for commit `80f5adf11900fee18fb28aa80da491b80cc5e3cb`; do not claim CI success until a run is visible.


## Independent scale-to-pitch audit — 2026-12-15

An independent calculation across all 88 Estonia-Minion scale rows used only speaking length, per-string tension, published linear density, and the steel-core bending-stiffness approximation (`E = 200 GPa`). Fundamental frequency was derived from the stiff-string dispersion relation; MIDI pitch was not used to back-solve physical parameters.

- All 88 notes produce a finite positive predicted fundamental.
- RMS relative error against the published frequency column: **0.554%**.
- Worst absolute error: **1.318%** (MIDI 103).
- A4 predicts 442.94 Hz against 440 Hz; C8 predicts 4229.90 Hz against 4186 Hz.

The residual includes table rounding and the limitation that wound-string composite bending stiffness is represented by steel-core EI only. The all-note regression now enforces a 1.6% per-note tolerance. This is a scale-consistency test, not proof of a finished acoustic piano tone.


## Listening failure — build-107 (2026-12-15)

The user rejected the build: the output is extremely quiet and subjectively resembles an old FM synthesizer rather than an acoustic piano. This is a valid acoustic rejection despite successful CI. Source audit of the exact active processor path confirms:

- `PluginProcessor::noteOn` prepares `StiffString` instances from the 88-key scale and triggers their nonlinear hammer contact. It does not call `ModalString`, `Soundboard`, an FM oscillator, or an FM operator bank. The FM-like impression is therefore not evidence that FM synthesis is active; it indicates that the current physical-string output lacks the coupled body/radiation behavior and has an incorrect/unfinished output transfer.
- `renderVoiceMix()` was multiplying the sum of string velocity outputs by `0.01` (an arbitrary -40 dB attenuation). This has been removed in commit `9a6ac156a51172124d650661794fff6b5a251e02`. Unity mapping is only a temporary electrical reference; it is not claimed as calibrated acoustic loudness and must be measured for clipping/peak/RMS before a listening build is approved.
- `ModalPiano.cpp` is compiled into the project but is not used by the active processor. The editor had misleadingly claimed the 48-mode string/shared soundboard path was connected; the UI has been corrected to describe the actual active finite-difference string path and explicitly state that bridge feedback, soundboard and radiation are missing.

Build-107 is rejected for listening. Do not describe it as a piano-quality release. Next gate: deterministic offline renders measuring peak/RMS, spectral partials, decay and hammer-contact duration for low/middle/high notes; then implement a passive bridge-admittance feedback path and a validated soundboard/radiation transfer. Do not add FM synthesis, artificial harmonic oscillators, or simply raise gain again as a substitute for those physical subsystems.


## Physical redesign — passive bridge-coupling foundation (2026-12-16)

The prior listening engine remains rejected. A new isolated mechanics primitive, `PassiveStringBridge`, has been added. It couples a string modal coordinate and a bridge modal coordinate through one shared spring/damper force with equal-and-opposite signs. Its stored-energy function includes both modal energies and the coupling spring energy. The new test checks bounded energy drift in the lossless case, dissipation with non-negative losses, finite bridge velocity, and rejection of negative damping.

This is a foundation for a reduced coupled model, **not yet a calibrated piano bridge, not connected to the active MIDI output, and not an approved listening build**. Its provisional test parameters exist only to test the numerical coupling and energy bookkeeping. No acoustic tone or loudness claim is made. Next work must replace these test-only values with sourced/calibrated bridge mobility data, generalize coupling across the string's spatial modes and multiple strings, then connect a physically defensible soundboard/radiation model. A successful CI run will establish compilation and the new mechanical invariants only.


## MIDI-path bridge-coupling integration — 2026-12-16

The passive bridge primitive has now been refactored into a bridge modal subsystem that accepts the active FDTD string's pickup displacement and velocity. Each active MIDI string course owns a bridge mode. At each audio sample, the processor:

1. Reads the string displacement and velocity near the bridge coordinate.
2. Computes the spring/damper interaction force from relative string/bridge motion.
3. Applies the equal-and-opposite reaction force back into the distributed string solver through a normalized spatial force footprint.
4. Uses bridge modal velocity as the current mechanical diagnostic output.

This is a genuine two-way mechanical connection in the active MIDI path, rather than mixing independent oscillators. However, the modal mass, frequency, coupling stiffness and losses are provisional stability/test values, not fitted measurements from a piano. The output is bridge-mode velocity, not soundboard surface velocity or calibrated acoustic pressure. The soundboard, ribs, spatial bridge mobility, radiation, unison detuning, damper and pedal models remain absent. Do not advertise this as a piano-quality listening release. The next gate is Windows CI plus deterministic MIDI renders measuring stability, peak/RMS, spectra, decay, and CPU load; listening acceptance remains separate.


## MIDI output-path correction — 2026-12-16

The listening rejection exposed a structural output error: the previous processor sent the velocity of a single provisional bridge oscillator directly to the audio output. That signal is a mechanical coordinate, not soundboard radiation, and its arbitrary modal frequency could dominate the perceived pitch. This path is withdrawn.

The active processor has now been changed so that all active MIDI string courses:
1. compute the string/bridge coupling force,
2. apply the equal-and-opposite force back into the FDTD string,
3. transfer the string-on-bridge load to one shared spatial soundboard modal model, and
4. render the shared soundboard once per output sample.

A new MidiSoundboardIntegrationTests target exercises the string → bridge → soundboard path and records bridge-force peak, output peak, and RMS. It is an integration/connectivity regression, not a timbre or loudness acceptance test.

Important limitations remain:
- the current bridge is still only one provisional mode per string, and the soundboard model still uses 12 provisional rectangular-plate modes;
- soundboard mobility is not yet fed back into the bridge, so the complete string/bridge/soundboard system is not bidirectionally coupled;
- the radiation weighting is a relative modal proxy, not calibrated acoustic pressure/SPL at a defined microphone position;
- no measured piano bridge/soundboard mobility dataset has yet been fitted.

The new Windows build must pass before this source change is considered build-verified. Even after CI passes, do not issue a listening-quality release until the output spectrum, register balance, decay, velocity response and energy transfer are independently validated against a reference piano recording/measurement set. No gain multiplier is to be used as a substitute for missing physical radiation calibration.


## Continuous engineering log — 2026-12-16

A cumulative project ledger has been added at [docs/DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md). It records the project constraints, staged physical-model acceptance gates, core research references, implementation decisions, rejected approaches, known numerical risks, and the Windows Actions/listening history through build #144.

### Listening-build verdict

- Builds #138 and #141 are explicitly rejected by the user: only very quiet bouncing/ticking sound; intermittent noise also reported.
- Build #142 reported as passed by CI (not a project success) Windows CI but changed only a test-code declaration and did not change the audio engine. It is not a listening-quality build and must not be recommended for acoustic evaluation.
- Build #143 passed its Windows build and five physics tests, but its passing-test stdout suppressed the numerical diagnostics. It is not a listening-quality build.
- Build #144 adds a workflow step to print A4 hammer/bridge diagnostics. At the latest recorded check, Configure had completed and Standalone/VST3 build was in progress; no final conclusion is recorded yet. The run must be checked again before reporting its outcome.

The log distinguishes test/compile success from acoustic acceptance and preserves failures rather than overwriting them. Every future implementation or research step must append its evidence, run ID, measurements, and unresolved issues to the ledger.


## Absolute failure classification policy — 2026-12-16

**Until the final version is complete and accepted by the user, every build, implementation attempt, test case, prototype, and intermediate engineering result is classified as FAILED. There are no successful intermediate cases.**

GitHub Actions may report a job or test as completed/passed; that wording describes only the automation runner's local result and must never be used as the project's verdict. Record it as diagnostic telemetry under a failed build entry. A compile, test, package, artifact upload, or release publication has no standalone user value and does not earn a success label.

Only the final Windows Standalone/VST3 product, after physical-model validation and explicit listening acceptance, may ever be marked successful. Until then, use FAILED / NOT ACCEPTED / DIAGNOSTIC ONLY labels consistently.


## 실제 MIDI 프로세서 경로 시험 — 2026-12-16

기존 A4 통합 시험은 물리 객체를 직접 호출했으며, 실제 JUCE `GameandAudioProcessor::processBlock()`에 MIDI note-on/off를 넣지 않았다. 따라서 현재까지 실제 플러그인 MIDI 렌더 경로는 직접 검증되지 않았다.

`tests/processor/ProcessorRenderTests.cpp`와 CMake 타깃 `gameand_processor_render_tests` 추가를 시도했다. 이 시험은 MIDI 이벤트 오프셋, note-on 이전 무음, 스테레오 채널 출력, 비정상 부동소수 값, peak/RMS 및 샘플 간 변화량을 계측한다. 20 µPa는 단순 진단 하한일 뿐 피아노 음질 기준이 아니다.

상태: **FAILED / 검증 대기**. Windows Actions 결과와 계측치는 아직 없다. 이 테스트가 실행되더라도 최종 음질 승인으로 해석하지 않는다.


## Bridge/string time-integration audit — 2026-12-16

**Verified source fact:** the string may run multiple internal substeps per output sample, while PassiveStringBridge::reactionForce() is called once per output sample and its returned force is held over all string substeps. This is a coupling update-rate mismatch whenever the string's selected substep count exceeds one.

**Not established:** that this mismatch alone caused the user's ticking/noise. It remains a testable hypothesis, not a diagnosis.

The current bridge oscillator parameters and the 12-mode plate parameters are provisional and not fitted to measured bridge admittance or soundboard modal data. Newly added references in docs/RESEARCH.md identify measured-admittance extraction (Girard et al., 2026), measured mobility coupling (Chaigne, 2010), energy-preserving piano-string discretization (Chabassier & Joly, 2010), and reduced soundboard comparisons (Miranda Valiente et al., 2024).

Next engineering gate: implement an offline coupled-string/bridge energy and convergence sweep across sample rates and internal substep counts; then replace the provisional bridge oscillator with a passive mobility fit derived from measured or published admittance. Do not change gain or add artificial tone sources.


## 현-브리지 서브스텝 동기화 수정 시도 — 2026-12-16

현재 소스에서 A4 / 48 kHz / 129 node 조건은 CFL 기준상 6개 내부 서브스텝을 사용한다(5단계는 0.90 기준 초과, 6단계는 0.8953). 기존 구현은 현을 6회 진행하면서 브리지를 한 번만 갱신했다.

수정 시도에서는 StiffString이 PassiveStringBridge를 직접 받아 매 내부 서브스텝마다 동일한 dt로 반작용력과 브리지 상태를 갱신하도록 바꿨다. 향판에는 서브스텝 평균 브리지 힘을 전달한다. 활성 프로세서와 A4 직접 통합 시험이 이 경로를 사용한다.

상태: **FAILED / Windows 검증 대기**. 이 변경이 에너지 안정성이나 청취 음질을 확보했다는 근거는 없다.

미해결 구조 문제: 현의 양 끝은 여전히 고정 경계이고 브리지 힘은 0.92L 내부에 가해진다. 실제 브리지 이동 종단 경계가 아니므로 다음 단계에서 브리지 어드미턴스 경계조건으로 재설계해야 한다. 결합 에너지 수지와 샘플레이트/서브스텝 수렴 검증 전에는 음질 관련 주장을 하지 않는다.


## 현재 Windows Actions 실행

[Run 49603835618](https://github.com/udjd2772/Gameand/actions/runs/49603835618) — head commit 3bcdb1ea6968560a050f3894bba28dd61e3edec8. 최신 확인에서 Checkout은 끝났고 Configure 단계가 진행 중이며, 빌드/테스트/진단 출력은 아직 시작하지 않았다. 프로젝트 판정은 **FAILED / 검증 대기**다. 실제 MIDI 프로세서 경로 시험과 서브스텝 동기화 변경의 Windows 컴파일 및 실행 결과가 확보되면 이 문서에 수치를 추가한다.


## Windows compile/link failure — 2026-12-16

[Run 49603835618](https://github.com/udjd2772/Gameand/actions/runs/49603835618) is **FAILED**. MSVC built the plugin sources but the aggregate build failed linking `gameand_stiff_string_tests` and `gameand_piano_scale_tests`: both compiled `StiffString.cpp` without linking its new dependency `PassiveStringBridge.cpp` (LNK2019/LNK1120). CTest and processor render execution were skipped.

CMakeLists.txt was corrected to add `PassiveStringBridge.cpp` to both test targets. A new run is pending for `f4ea75ceb9a1b359600fd51bf5927c8d2a10e2a2`. The A4 diagnostic now feeds the averaged substep bridge load to the soundboard, matching production, and checks finite bridge energy; this remains a failed intermediate test.


## Actual MIDI processor test / CI output capture — 2026-12-16

Confirmed `gameand_processor_render_tests` exists in CMake and calls the real JUCE `GameandAudioProcessor::processBlock()` with scheduled note-on/note-off events. It reports peak, RMS and max adjacent-sample delta, but only checks a minimal 20 µPa floor and cannot judge timbre.

Windows workflow now runs the processor test executable directly after CTest to expose its measurements in the job log.

Latest run state:
- [49605101341](https://github.com/udjd2772/Gameand/actions/runs/49605101341), commit `f4ea75ceb9a1b359600fd51bf5927c8d2a10e2a2`: in progress at Configure; no build/test result.
- [49605351842](https://github.com/udjd2772/Gameand/actions/runs/49605351842), commit `8bf02daa81d40d78835e21daa6812c18d1de859e`: pending; adds direct processor-render diagnostic output.


## Actions queue handoff — 2026-12-16 02:42 KST

Run 49605101341 was cancelled during Configure before compilation/tests; FAILED. The newer [run 49605351842](https://github.com/udjd2772/Gameand/actions/runs/49605351842) has completed Checkout and is currently at Configure. Build, CTest, A4 diagnostics and actual JUCE processBlock MIDI metrics have not run yet. All intermediate attempts remain FAILED.


## Latest Windows test build — 169 — 2026-12-16

[Actions run 49605351842](https://github.com/udjd2772/Gameand/actions/runs/49605351842), commit `8bf02daa81d40d78835e21daa6812c18d1de859e`: the runner reported Windows x64 Configure/build, six CTest targets, direct A4 diagnostics, actual JUCE processor MIDI render, artifact upload and Release publication as technically completed. **Project verdict: FAILED / NOT ACCEPTED.** CI completion and generic tests do not establish a piano instrument.

Measured diagnostics from the runner:
- A4 integration: bridge-force peak 0.715946 N; internal string substeps 1; bridge-energy peak 7.97337e-05 J; hammer-force peak 29.8144 N; pressure peak 0.0211509 Pa and RMS 0.00175845 Pa from the provisional radiation model.
- Actual `processBlock()` MIDI render: peak 0.0613265, RMS 0.00511013, max adjacent-sample delta 0.00527895 at 48 kHz.
- The current processor test still validates only finite/nonzero output, event consumption and channel equality. It has no spectral, pitch, decay-envelope or listening-identity acceptance criteria.

The diagnostic artifact is [build-169](https://github.com/udjd2772/Gameand/releases/tag/build-169) (70,414,747-byte ZIP). It is not an approved listening build and must not be recommended as a finished instrument.

Correction: an earlier engineering estimate said A4 required six internal substeps assuming 129 spatial nodes. Actual run 49605351842 reports one substep because the solver dynamically reduces the spatial grid to meet its CFL criterion. Future logs must include both active node count and substep count; the previous estimate must not be used as a runtime fact.

Next gate: correct the string/bridge boundary formulation, add spectral and decay diagnostics with independent physical expectations, and verify energy behavior. The current fixed-end string plus interior 0.92L coupling and provisional plate/radiation model remain rejected.


## Latest engineering audit — 2026-12-16

**Project verdict: FAILED / NOT ACCEPTED.** The latest built diagnostic is build 169; its runner metadata and measured output do not establish a piano tone.

A source audit corrected an earlier grid assumption. `StiffString::prepare()` searches for the finest spatial grid satisfying its CFL bound and may reduce the active node count. Thus the six-substep estimate based on a full 129-node grid was not the actual A4 runtime setting; run 49605351842 reported one substep. The A4 diagnostic test was changed to print both active spatial nodes and internal substeps so future results identify the actual grid.

The active boundary model remains physically incomplete:
- fixed displacement at both ends;
- bridge force distributed around 0.92 of speaking length instead of a moving bridge-side termination;
- provisional explicit bridge oscillator without measured input-admittance fit;
- no demonstrated discrete energy balance for the active coupled string/bridge update.

The next implementation must derive the bridge-side boundary and bridge mobility as one coupled system, including discrete energy/work exchange, before changing the solver. Ege & Chaigne (2012) and Chabassier et al. (2014, 2016) are the principal references; see [RESEARCH.md](RESEARCH.md). The node-count diagnostic change is **FAILED / diagnostic-only / Windows Actions validation pending**. No intermediate binary is approved for listening.


## Full acoustic rejection and engine redesign — 2026-12-16

The user again rejected the audible result: an extremely weak bouncing/ticking sound, almost inaudible. **The active engine is a complete failure and is not an acceptable starting point for further gain/EQ adjustment.** Build 170 is only diagnostic instrumentation; it repeats the build-169 output measurements.

The source/research audit found the structural defects listed in RESEARCH.md:
- fixed-fixed string with a distributed interior spring near 0.92L instead of a moving bridge endpoint;
- unmeasured provisional bridge oscillator and one-way board loading;
- arbitrary 12-mode isotropic plate and uncalibrated monopole radiation;
- cloned hammer state per string rather than one shared hammer for a string course;
- no complete discrete energy balance or acoustic spectral/decay acceptance tests.

A replacement mechanics prototype has been created in MovingBridgeString.h and MovingBridgeString.cpp. It uses a sine modal basis plus a moving bridge endpoint coordinate, with the string/bridge inertial cross terms derived from the reduced Lagrangian. It includes a hammer coordinate and a structured Schur mass solve. It is isolated from the active processor until energy regression and Windows compilation are examined. Its one-mode bridge impedance and felt stiffness remain provisional test values, so it is not yet a piano sound generator.

Research basis:
- Chabassier, Chaigne & Joly 2014 full coupled PDE model, including moving endpoint and string/soundboard kinematic continuity.
- Chabassier, Duruflé & Joly 2016 energy-aware numerical scheme and complete system discrete energy identity.
- Boutillon & Ege 2013 measured/reduced soundboard point mobility and frequency-dependent radiation regimes.
- Chaigne, Cotté & Viggiano 2013 measured board localization and bridge spatial filtering.
- Stulov 1995 history-dependent hammer felt model.

Current project verdict: **FAILED / NOT ACCEPTED**. The replacement prototype's energy and Windows build results are pending. No intermediate artifact is approved for listening.


## Windows build-181 mechanics prototype result — 2026-12-15

Run [49620606801](https://github.com/udjd2772/Gameand/actions/runs/49620606801), commit `1186dc74a62cdd9d9da86ebcd16cf4501915d84f`, produced a Windows x64 Standalone/VST3 artifact and published [build-181](https://github.com/udjd2772/Gameand/releases/tag/build-181). MSVC compilation completed and all 7 CTest targets, including `gameand_moving_bridge_string_tests`, returned runner-level pass results. This remains an engineering prototype and is **FAILED / NOT ACCEPTED** as a piano instrument.

The actual active JUCE MIDI render diagnostic remains peak 0.0613265, RMS 0.00511013, maximum adjacent-sample delta 0.00527895 at 48 kHz. The existing integration diagnostic still reports pressure peak 0.0211509 Pa and RMS 0.00175845 Pa at 1 m using the provisional reduced far-field monopole model. These values do not demonstrate a realistic acoustic piano output and are consistent with the user's continued report of nearly inaudible sound. The new `MovingBridgeString` model is compiled and its CTest target passes, but it is **not connected to the active processor**. No listening release is approved.

The previous workflow only ran this mechanics test through CTest, which suppresses its stdout when passing. Add an explicit Windows step to execute `gameand_moving_bridge_string_tests.exe` so the next run records the modal count, integration substeps, lossless energy range, hammer contact peak, bridge velocity and damped final energy in the Actions log. This is diagnostic visibility only; it does not upgrade the acceptance verdict.


## Build-182 diagnostic and redesign reset — 2026-12-15

Run [49622335382](https://github.com/udjd2772/Gameand/actions/runs/49622335382), commit `82ac516908084bfc2440c06c8d41f14da36df1a2`, produced [build-182](https://github.com/udjd2772/Gameand/releases/tag/build-182) and Windows x64 artifact [16919233051](https://github.com/udjd2772/Gameand/actions/runs/49622335382/artifacts/16919233051), SHA-256 `f7f876b417de81a75e024ec717aa3c8c8f76e291853a6cdb8d32eaf55c3f6920`, 70,529,014 bytes. MSVC Standalone/VST3 compilation and 7 CTest targets completed at runner level. This build still uses the rejected legacy processor path and is **FAILED / NOT ACCEPTED**.

The explicit diagnostics prove why it must not be treated as a new instrument:
- Isolated one-string moving-boundary mechanics: f1=442.783 Hz, 34 modes, 5 substeps, lossless energy range (3.75775\times10^{-6}), peak hammer force 15.0286 N, peak bridge velocity 0.0342323 m/s, damped final energy 0.01591 J. This only validates a small isolated numerical fixture.
- Existing active MIDI-to-board diagnostic remains bridge force peak 0.715946 N, pressure peak 0.0211509 Pa, pressure RMS 0.00175845 Pa at the provisional 1 m monopole reference.
- Actual JUCE processor MIDI output remains peak 0.0613265, RMS 0.00511013, maximum adjacent-sample delta 0.00527895 at 48 kHz.

The crucial mistake is confirmed in source: `PluginProcessor.cpp` still constructs `StiffString` and `PassiveStringBridge`, then drives the legacy 12-mode `Soundboard`. `MovingBridgeString` is only compiled and tested; it is not used by the audio processor. Therefore build 182 repeats the same active audio engine as build 181. No more build will be represented as a redesigned engine until the new course model is actually connected to the active processor and the processor-level tests exercise that exact path.

### New course-level foundation — 2026-12-15

Added `CoupledPianoCourse` as a new independent mechanics implementation:
- One hammer coordinate is shared by the whole one/two/three-string course.
- Each string has its own physical length, tension, linear density, bending stiffness, damping and detuning ratio.
- All strings share a moving bridge coordinate with a coupled generalized mass matrix and Schur-complement acceleration solve.
- Hammer contact force is distributed to each string and the common bridge; string/bridge inertial cross terms are included.
- A stored-energy diagnostic includes hammer kinetic energy, string modal kinetic/potential energy, cross kinetic energy, bridge energy and conservative felt compression energy.

This is not yet a complete piano engine: the hammer contact is currently conservative power-law felt (no calibrated hysteresis), bridge is still a single provisional coordinate, and no soundboard/radiation is present. It must pass Windows energy, pitch/inharmonicity and convergence tests before processor integration. The previous isolated `MovingBridgeString` is not a production engine and must not be wired directly into the processor as a shortcut.

The next required architectural layers are a shared measured/validated bridge/soundboard mobility state-space, physically spatial radiation transfer, then processor integration and deterministic A0/C4/A4/C8 MIDI tests. The active processor must never fall back to the retired StiffString/PassiveStringBridge/12-mode-plate chain.


## Coupled-course regression failure and test correction — 2026-12-16

Windows Actions run [49624113404](https://github.com/udjd2772/Gameand/actions/runs/49624113404) compiled Standalone and VST3, but CTest failed in `gameand_coupled_piano_course_tests`. The reported course energy range was 4.465% against a 2% threshold; peak hammer force was 23.5232 N and peak bridge velocity was 0.067218 m/s. The other seven CTest targets passed, but later diagnostics and artifact publication were skipped. This run is **FAILED / NOT ACCEPTED** and produced no distributable artifact.

Audit found that the test incorrectly applied a lossless energy-range threshold while the model parameters included positive string damping (`sigma0=0.2 s^-1`) and bridge damping (`0.5 s^-1`). A damped system is expected to lose stored energy, so its min/max range cannot be used as a conservative-energy drift metric. The regression was corrected to run two separate cases: (1) zero string and bridge damping with a 2% bounded-energy-range criterion, and (2) positive damping with finite/nonnegative energy, bounded transient growth, and lower final than initial energy. This changes the test's physical meaning rather than merely relaxing its threshold.

The corrected regression is committed in `51284bdd4524144234e0355f83dbd6145aab13b2`. It has **not yet been validated by a subsequent Windows Actions run**. Even if the corrected test passes, it will only validate this reduced course model's numerical energy bookkeeping; the prototype still has a provisional single bridge oscillator, conservative uncalibrated felt contact, no soundboard/radiation, and is not connected to the active MIDI processor. All project builds remain failed until the complete Windows piano instrument passes physical, acoustic, and user listening acceptance.


## Independent modal-frequency regression — 2026-12-16

The course mechanics API now exposes read-only modal frequencies for diagnostics. The Windows physics test independently recomputes the stiff-string dispersion relation from each string's length, tension, linear density, bending stiffness, and detuning ratio, then compares the first eight modes of all three strings at a tight numerical tolerance. Invalid string/mode indices must return zero. This prevents the model from silently returning MIDI-tuned or incorrectly indexed modal frequencies while the mechanics test only checks finite output.

Source commits: `00908d162ac2ff6088f55a928a2d4d181755ae5e` (header), `7e36f4213a0a63ec3efa4319c0130d584495eb31` (implementation), `4d2a6e0544ef257fd427f9fcce6a76cd81d0d6c2` and `537153e2e5103a09e29f1ec0c6dabee819fe94ee` (test). The GitHub connector currently reports no Actions run or status check for these commits, so no Windows compile/test result is claimed. The new checks remain unverified until Windows Actions actually executes them.


## Windows course regression and independent source audit — 2026-12-16

Run [49628295290](https://github.com/udjd2772/Gameand/actions/runs/49628295290) built Windows x64 Standalone/VST3 and executed all eight CTest targets, including the corrected coupled-course energy test, modal-frequency regression, and one/two/three-string topology checks. The Actions job and tests returned runner-level success; this remains **FAILED / NOT ACCEPTED** as a project build. The diagnostic explicitly reports the new course as mechanics-only and the active JUCE MIDI render still uses the legacy FDTD string → provisional bridge → 12-mode soundboard path. The processor diagnostic remains peak 0.0613265, RMS 0.00511013, max adjacent-sample delta 0.00527895 at 48 kHz; the pressure diagnostic remains 0.0211509 Pa peak and 0.00175845 Pa RMS at a provisional 1 m reference. No acoustic improvement or listening readiness is established.

The test log confirms:
- lossless coupled-course energy range: 3.57998005e-06 relative to initial stored energy;
- damped coupled-course final energy: 0.0152855208 J from 0.016 J initial;
- isolated moving-bridge diagnostic: f1=442.783 Hz, 34 modes, 5 substeps, energy range 3.75775e-06;
- active MIDI output metrics remain unchanged from the previously rejected engine.

A new temporal-refinement control and trajectory-convergence regression were added on branch `physics/course-time-convergence`. It compares bridge-velocity trajectories at 1x and 2x internal integration rates against a 4x reference. The latest PR run is still pending/in progress and has not produced a Windows test result. This regression is intended to catch time-discretization error; it does not validate the physical parameters or timbre.

A separate measured-soundboard audit was added in `docs/SOUNDBOARD_MEASUREMENT_AUDIT.md`. Suzuki (1986) reports low-order resonances at 49.7, 76.5, 85.3, 116.1, 135.6, and 161.1 Hz, and strongly frequency-/position-dependent radiation efficiency. The current provisional rectangular-plate formula yields approximately 46.2, 86.2, 144.9, 152.8, 184.9, and 309.5 Hz for its first six retained mode shapes. This is not a direct apples-to-apples validation because geometry and boundary conditions differ, but it demonstrates that the generic 12-mode plate is not a fitted representation of the measured board. Its highest retained mode is only about 540 Hz, leaving almost all upper piano partials without explicit board modes. The current monopole radiation proxy is therefore not suitable for acoustic acceptance.

A Pianolib licensing/research note was added in `docs/RESEARCH_AUDIT_2026-12-16.md`. The cited Pianolib paper states GPLv3 for its C++ toolbox; no source code has been copied or linked into Gameand. The bridge redesign must be fitted to measured mobility/admittance data, not the current arbitrary mass/frequency/damping values. Girard and Chatziioannou (2026) describe extracting passive bridge modal parameters from measured impulse responses and using them as moving boundaries.

Current verdict remains **FAILED / NOT ACCEPTED**. No listening binary is approved. The new mechanics prototype remains disconnected from the active processor until bridge passivity, felt hysteresis/energy balance, soundboard modes and radiation are independently validated.


## 2026-12-16 — soundboard basis consistency and pitch-constrained active string scale

The active development PR now includes two corrective changes:

1. **Soundboard basis consistency**
   - The previous implementation mixed half-integer frequency estimates with integer sine mode shapes. That meant the frequency, modal mass, bridge drive, mobility, and radiation did not describe the same spatial modes.
   - The redesign uses numerically solved clamped-clamped beam roots and the corresponding clamped beam eigenfunctions as a separable Ritz basis for the orthotropic plate.
   - The same shape functions now drive bridge-zone forcing, integrated modal mass, driving-point mobility, and Rayleigh radiation.
   - Modal mass is computed from the squared shape integral. Regressions check edge displacement, edge slope, centre normalization, and passive modal mobility.

2. **Pitch-constrained effective string tension**
   - The published 88-note scale has small discrepancies between its nominal tension/linear-density/length values and its declared equal-tempered note frequencies. The A4 row predicted approximately 442.78 Hz when the nominal tension was used directly.
   - The active FDTD processor now derives an effective model tension from the declared note frequency and the same stiff-string bending term used by the engine.
   - The original table tension is retained as source provenance. The effective value remains within 3% of the nominal tension for all 88 keys.
   - The Windows integration regression measures A4 bridge-force periodicity and requires it to remain within 0.5% of 440 Hz.

The UI no longer claims that soundboard/radiation are missing; it correctly identifies the reduced-order soundboard, one-way bridge loading, and incomplete measured calibration. The microphone reference is corrected to 1.5 m.

**Acceptance status: pending Windows MSVC build and all tests.** Even if CI passes, this only establishes compile/regression status. The current soundboard remains a separable reduced Ritz model, bridge-to-soundboard loading is still one-way, and there is no measured instrument calibration or user listening approval. No release is approved.


## Pending processor-output and radiation quadrature validation — 2026-12-16

A separate follow-on branch adds:
- an adaptive Rayleigh-integral grid with at least eight integration intervals per modal half-wave, rather than reusing the fixed 114 × 87 grid for every high-order mode;
- a processor-level A4 periodicity diagnostic that captures the real JUCE `processBlock()` output and estimates its fundamental after the attack transient.

These changes are not yet on the active PR head and have not been Windows-compiled. The processor pitch gate is intentionally not treated as a timbre or loudness test. The adaptive quadrature is a numerical accuracy improvement only; it does not replace measured soundboard mode shapes, bridge mobility, or acoustic calibration.


## Processor-level pitch gate and adaptive radiation quadrature — 2026-12-16

The active PR now also contains:
- mode-adaptive Rayleigh quadrature, using at least eight spatial integration intervals per half-wave for each soundboard mode instead of applying the fixed 114 × 87 grid to every high-order mode;
- a new processor-level A4 regression that captures the real JUCE `processBlock()` output, estimates its steady-state periodicity and pitch, and requires a measurable A4 fundamental within 1% of 440 Hz.

The adaptive integration runs only during `Soundboard::prepare`; vectors are reused per mode and no allocation is added to the audio callback. The total midpoint integration work is estimated at approximately 23.4 million surface points across the 1,083 retained modes, compared with about 10.7 million for the previous fixed grid. Windows preparation-time profiling is still required.

These are numerical and regression improvements, not evidence of realistic timbre or loudness. The processor pitch test is a minimal fundamental-frequency gate. The board remains a reduced separable Ritz approximation with one-way bridge loading and no measured instrument-specific calibration.

**Acceptance remains pending Windows MSVC build, all physics tests, processor pitch regression, and subsequent listening validation.**


## Latest Windows build status — 2026-12-16

- Run 49640781848 (PR #4, build sequence 171): **FAILED** at MSVC compilation. The first actionable error was missing `<vector>` in `source/physics/ModalPiano.cpp`; all tests and artifact/release steps were skipped.
- Corrective commit: `459c8059841171ce5177902c7530299008c24aa6` adds the missing include. Its Windows verification is pending; do not infer that it compiles until a subsequent Actions result is observed.
- No artifact from run 49640781848 exists. No release is approved by this run.
- Product verdict remains **FAILED / not approved for listening**. The user's listening approval remains mandatory regardless of future CI status.



## Active engine audit and candidate build #227 — 2026-12-16

- Production `PluginProcessor.cpp` still uses `StiffString + PassiveStringBridge + Soundboard`. It does **not** use the new `CoupledPianoCourse` prototype. The latter is isolated for mechanics testing only; no claim that the new course engine is already in the plugin is valid.
- Production path remains one-way at the bridge/soundboard boundary, with provisional bridge parameters and an uncalibrated reduced soundboard/radiation model. It is not approved as a piano-quality instrument.
- `CoupledPianoCourse` adds a shared hammer, 1/2/3 string course, and moving bridge generalized coordinate. Its contact law, physical parameters, independent energy validation, and soundboard/radiation interface remain incomplete. Do not integrate until its mechanics and convergence gates are satisfied.
- Latest observed candidate workflow: [run #227](https://github.com/udjd2772/Gameand/actions/runs/49643824250), commit `d1b3d5bc0229063aa6e34e4bf591cf5a758a9abf`. Configure completed; Windows Standalone/VST3 build was in progress at last observation. Tests and artifact/release steps had not started. No artifact verified.
- Previous run #222 failed MSVC compilation due to a missing `<vector>`; corrective include was added in commit `459c8059841171ce5177902c7530299008c24aa6`. Superseded concurrent runs were cancelled. Do not treat the compile correction as acoustic improvement.
- Workflow versioning now provides uniquely numbered candidate prereleases after all runner stages complete. Candidate releases are explicitly marked FAILED / NOT APPROVED. User listening approval is still required before any product-success verdict.

**Current verdict: NOT APPROVED.** No Windows build or sound quality claim has been accepted by the user.



## Windows candidate #228 runner results and next verification — 2026-12-16

- Actions run #228 (https://github.com/udjd2772/Gameand/actions/runs/49644829742), commit 330a0f93760286db3b0e7549b6b2c31128b7360c, completed on Windows 2022 / MSVC. Standalone/VST3 build and all eight CTest suites completed; direct diagnostics also completed. CI status only, not acoustic acceptance.
- Actual JUCE A4 render measured peak 0.110356, RMS 0.00836665, estimated pitch 440.367 Hz, periodicity 0.884274, and 356.539 ms per nominal second of single-note rendering. No polyphonic real-time benchmark was present in this run.
- Coupled-course and moving-bridge diagnostics remain mechanics-only. Production still does not use CoupledPianoCourse; its current path is one-way string/bridge-to-soundboard, with provisional and uncalibrated parameters.
- Candidate release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-228 ; Windows ZIP SHA-256 51150887db077feec06b5fc99be758a797aeaf596bfc8f4dfe1b48923766dd67. Not approved for listening.
- Corrected the A4 integration test EI/tension initialization order. Added a six-simultaneous-note processor render check requiring finite, non-clipping, non-silent output and real-time factor below 1.0. Awaiting next Windows run.
- Added literature references and design implications for the Chabassier–Chaigne–Joly whole-piano model (2013/2014), numerical aspects (2016), and the ISMA 2014 real-time physical model. Two-way passive bridge/soundboard coupling and hysteretic felt are not yet implemented.
- Future workflow release title wording is corrected; no existing release is silently rewritten.

Current product status: NOT APPROVED FOR LISTENING. User listening approval remains mandatory.


## Windows candidate #230 — verified diagnostics and remaining failure gates — 2026-12-16

- [Actions #230](https://github.com/udjd2772/Gameand/actions/runs/49646751279) completed on Windows 2022 / MSVC at commit `e6ba81e71165a01119b3701a309412598cd16e52`. Standalone/VST3 compilation, all 8 CTest suites, direct physics diagnostics, actual JUCE processBlock renders, artifact upload and PR candidate release completed.
- Actual A4 render: 440.367 Hz estimate, 0.884274 periodicity, 244.602 ms per nominal second. Six-note chord: peak 0.601709, RMS 0.0962997, 867.375 ms per nominal second. The six-note render is below real time but only has 13.3% nominal headroom in this runner and one test pattern; it is not a polyphony guarantee.
- Candidate [#230 release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-230), asset `Gameand-230-Windows-x64.zip`, artifact SHA-256 `01949856da05f4e6315465a8dbcc12bc67dd60048270dd75eb4075b7f79d2284`. The published release is explicitly marked NOT APPROVED FOR LISTENING OR MUSICAL USE.
- Active engine audit remains unchanged: production uses fixed-endpoint FDTD `StiffString`, independently advanced provisional `PassiveStringBridge`, and one-way-loaded 1083-mode approximate board. No measured soundboard calibration, two-way board mobility feedback, fitted felt hysteresis, or acoustic reference comparison exists. The course mechanics prototype is not connected to production.
- Immediate engineering action: reduce needless per-sample modal work without altering the physical force sum. The renderer previously multiplied all eight bridge-zone force slots for every active mode even when only a few zones were nonzero. A set-bit iteration optimization is committed separately and must pass Windows regression/performance comparison before being retained.
- **Current product verdict: NOT APPROVED.** CI completion and performance diagnostics do not prove an audible or realistic piano.


## Candidates #233–#234 — physics tests pass; six-note render gate remains failed — 2026-12-16

- #233 Windows build compiled, but CTest failed at the actual six-note processor render gate: A4 312.173 ms per simulated second; six-note chord 1393.37 ms (real-time factor 1.39337). Seven physics suites passed.
- #234 Windows build compiled; all seven physics suites passed, including reciprocal bridge/soundboard contact-energy tests. The actual JUCE render gate still failed: A4 279.025 ms; six-note 1207.77 ms (real-time factor 1.20777). No candidate ZIP or Release was published for either failed run.
- The active-zone-index-list optimization improved #234 versus #233 by about 10.6% for A4 and 13.3% for the six-note chord, but did not meet the six-note real-time threshold.
- A further hot-path change precomputes each soundboard mode's force-to-displacement scale to eliminate a per-mode division on every sample. Its Windows result is pending.
- The reciprocal bridge/board modal-port prototype passes its physics suite, but modal masses and spatial point residues are synthetic. It is not integrated into the production processor and does not establish realistic piano tone.
- Product verdict remains NOT APPROVED. Production string/bridge/soundboard remains one-way and acoustically uncalibrated.


## Candidates #236–#237 — physics prototype passes; six-note performance still fails — 2026-12-16

- #236: Windows compile passed; seven physics suites passed; six-note processBlock timing failed at 1193.01 ms per simulated second. A4 was 264.826 ms. No release/artifact.
- #237: Windows compile passed; seven physics suites passed. The reciprocal modal-port energy test reported relative energy range 3.58454072e-6, peak board-point velocity 0.0550538261 m/s and peak contact force 3.33299657 N; damped energy fell from 0.016 to 0.0157326542 J. Actual JUCE A4 was 245.496 ms and six-note was 1106.18 ms per simulated second. No release/artifact.
- Zone-major soundboard drive accumulation improved six-note wall time by about 7.3%, but it remains 10.6% slower than real time. The production string solver is now the main optimization target.
- Product verdict remains NOT APPROVED. Reciprocal board-port tests are synthetic and not integrated; the production acoustic model is not calibrated.


## Candidate #240 — build passes, six-note timing narrowly fails — 2026-12-16

- Windows standalone/VST3 compilation passed; seven physics/regression suites passed. Actual JUCE A4: 222.981 ms per nominal second; six-note chord: 1023.38 ms (real-time factor 1.02338). No candidate artifact/release.
- Precomputed tridiagonal factors, pointer buffer rotation and prepared interpolation taps improved six-note time about 7.5% versus #237, but remain 2.3% over the hard gate. The next change specializes boundary stencils and fuses RHS generation with forward substitution.
- Product verdict remains NOT APPROVED pending a repeatable real-time margin and user listening.


## Candidate #241 — first six-note real-time candidate — 2026-12-16

- Windows standalone/VST3 build and all 8 CTest suites passed. Six-note chord processBlock time: 675.443 ms per simulated second (real-time factor 0.675443); A4: 168.249 ms, estimated 440.367 Hz and periodicity 0.884274.
- Candidate release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-241. Windows ZIP SHA-256: f77230c1d373a36996465381bf22b09e7140d34bd33a6e06394581667f6557b4. Release is NOT APPROVED FOR LISTENING OR MUSICAL USE.
- This is a promising engineering candidate, not a finished piano. The next test adds a 12-note real-time gate. Physical modal parameters remain uncalibrated and explicit user listening approval is still required.


## Candidate #242 — test harness failure, no product build — 2026-12-16

- Windows plugin compilation passed and seven physics suites passed. Processor render test segfaulted before reaching the 12-note diagnostic because three large processor objects were alive in one Windows test stack frame. No artifact/release was published.
- The test now reuses the six-note processor object for the 12-note case after reinitialization. This fixes test stack usage; #243 must validate it.


## Candidate #244 — Windows real-time engineering gate

- Latest candidate: [#244 Windows x64 release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-244) (Gameand-244-Windows-x64.zip). SHA-256: 45690f4c8f39d2bb8a89fa905df4d572e5ecb35494a563847f361be8b1244f80.
- Windows standalone/VST3 build: passed. CTest: 8/8 passed.
- Actual JUCE render diagnostics: A4 128.221 ms per simulated second (factor 0.128221); six-note chord 520.113 ms (factor 0.520113); twelve-note chord 383.825 ms (factor 0.383825). All three are below real time in this runner's short render harness.
- The new #244 hot-loop specialization retains the finite-difference equations while separating boundary stencils from the branch-free interior pass. The default hammer exponent path also avoids general pow calls.
- PRODUCT STATUS: NOT APPROVED. These measurements prove only compilation, regression-test completion and short-horizon rendering speed. They do not establish realistic piano timbre, calibrated SPL, sustained polyphony, physical parameter calibration, or listening acceptance. Production soundboard mobility feedback remains absent.


## Candidate #246 — soundboard radiation boundary correction

- The previous rear-face antiphase subtraction used an arbitrary rear depth and amplitude in the front-side Rayleigh integral. This has been removed. The receiver is in the front half-space, so the mode-to-microphone calculation now uses the baffled-front-face Rayleigh integral only.
- An independent complex-transfer regression reconstructs the first-mode Rayleigh quadrature and checks it against the prepared coefficient at 1e-9 relative tolerance.
- This is a boundary-condition correction, not a gain boost. Rear-hemisphere radiation, piano case diffraction, room acoustics and measured grand-piano calibration remain unmodeled. Candidate #246 is not approved pending Windows validation and listening.


## Candidate #246 validation result

- Windows Standalone/VST3 compilation passed. CTest: 7/8 passed; the modal-piano suite failed because the new independent Rayleigh-integral test oracle had the wrong sign for the real component under the existing outgoing-wave convention. The production source compiled. No artifact or Release was published.
- Candidate #247 corrects the test oracle and the stale diagnostic label. The radiation correction remains unapproved pending a full Windows rerun and listening validation.


## Latest candidate #247 — 2026-12-16

**Engineering CI: PASS. Product/acoustic acceptance: FAIL / NOT APPROVED.**

- Actions run #247 (run ID 49677145339): https://github.com/udjd2772/Gameand/actions/runs/49677145339
- Tested source commit: `3fdf3d785d87bcdd7ae093beb0dddd0d149ba5dc`, branch `physics/soundboard-modal-redesign`.
- Versioned candidate release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-247
- Package: [Gameand-247-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-247/Gameand-247-Windows-x64.zip)
- SHA-256: `d9e8b3960da4066d75395e1ec252d83f3b30885f26b11f39e59352d45e39a692`.
- Windows 2022 / MSVC Standalone and VST3 compile succeeded; CTest 8/8 passed; four diagnostic executables completed; package upload and versioned release succeeded.
- Actual JUCE 48 kHz A4 render: peak 0.101517, RMS 0.00807025, estimated pitch 440.367 Hz, periodicity 0.927252, render factor approximately 0.192.
- Six-note render factor approximately 0.749; twelve-note render factor approximately 0.567.
- MIDI→soundboard diagnostic pressure at 1.5 m: peak 0.0336644 Pa, RMS 0.00267748 Pa. These are model estimates with provisional geometry, not calibrated SPL or microphone measurements.

**Important interpretation:** the successful CI result verifies the current compiler/build and test harness only. Several diagnostic executables explicitly label their mechanics/render measurements as pending full piano validation. The soundboard's modal/radiation parameters are not fitted to a named piano, pressure is not calibrated, and the model has not passed user listening review. No claim of realistic piano tone or acceptable loudness is made.

### Correction carried by #247

Candidate #246 failed 1/8 tests because the independent Rayleigh-integral test oracle had the wrong sign for its real component. #247 corrects the expected sign under the outgoing-wave convention and passes the regression. This fixes the test oracle; it does not certify the entire soundboard model.

### Next required work

1. Check the Rayleigh quadrature by grid refinement and against an independent reference implementation.
2. Fit or validate modal frequencies, damping and spatial residues against a provenance-tracked soundboard dataset with matched boundary conditions.
3. Obtain measured bridge admittance and validate the complete string/bridge/soundboard transfer.
4. Calibrate radiated pressure against independent microphone/sound-power data and measure bass/mid/treble spectrum and decay.
5. Run sustained polyphony and audio-thread safety tests.
6. Keep the candidate rejected until physical validation and user listening acceptance.

Full immutable measurements and source provenance: [DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md), [RESEARCH.md](RESEARCH.md), [SOUNDBOARD_MEASUREMENT_AUDIT.md](SOUNDBOARD_MEASUREMENT_AUDIT.md), [RESEARCH_AUDIT_2026-12-16.md](RESEARCH_AUDIT_2026-12-16.md), [RECORDING_AND_BUILD_POLICY.md](RECORDING_AND_BUILD_POLICY.md).


## Candidate #248–#252 — cancelled PR builds

Runs #248–#252 (IDs 49678530672, 49678589347, 49678628679, 49678650597, 49678681731) were cancelled in sequence because each documentation commit superseded the previous PR head before Windows build/test completion. No artifacts/releases were produced. Future documentation changes are batched to prevent this waste.

## Candidate #253 — documentation-only Windows rebuild

- Actions #253: https://github.com/udjd2772/Gameand/actions/runs/49678695241 ; source SHA 7f01147979424fae230e88b2b52dc7215bc73891.
- Windows Standalone/VST3 passed; CTest 8/8 passed. The source commit changed README.md only, so the engine was unchanged from #247.
- Release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-253 ; ZIP SHA-256 68fffe7f696a17bda5ace85e7783ef609b442cd87ea541208792c60fe9aa9b1b.
- Repeated render factors: A4 0.218744; six-note 0.732146; twelve-note 0.566781. No acoustic improvement. Verdict remains FAILED / NOT APPROVED.


## Unbuilt production MIDI course integration — 2026-12-16

- Source SHA: `9472d9dc0233f07b8715110e5e199fc4bc26ece5`; full audit: [PRODUCTION_COURSE_INTEGRATION_AUDIT.md](PRODUCTION_COURSE_INTEGRATION_AUDIT.md).
- Production MIDI path now uses a 1/2/3-string shared-hammer course model per note, one course-level bridge coordinate, 12 voice slots, a rate-dependent felt term, and a note-off damping proxy.
- Course bridge drive is routed to the shared soundboard, but coupling remains one-way. The bridge parameters, felt values, unison tuning, soundboard modal residues and radiation remain uncalibrated.
- Regression tests were added for bridge-force transfer, note-off damping, felt dissipation, and invalid relaxation parameters.
- **NOT COMPILED / NOT TESTED:** no Actions run is associated with this SHA. No candidate build number has been assigned. Do not call it candidate-build-254.
- Latest compiled package is still candidate-build-253; its engine source was unchanged from #247. Product/acoustic acceptance remains FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE.


## Documentation standard going forward

Every implementation stage must update the source-to-code research ledger, active architecture, chronological development log and build/validation record. Every substantive change must state prior behavior, new behavior, reason, source files, equations/parameters affected, test evidence, measured outcome and unresolved limitations. Literature entries must include traceable bibliographic details and links; unverified sources or parameter fits must be labelled as such. See [RESEARCH_TRACEABILITY.md](RESEARCH_TRACEABILITY.md) and [ARCHITECTURE.md](ARCHITECTURE.md).


## 2026-12-16 — Real-time event-path correction

The latest source commit moves the per-key coupled-course tension/eigenfrequency solve from `noteOn()` into `prepareToPlay()`, caching all 88 values for the current sample rate. This removes a 56-iteration bisection with repeated modal-compliance evaluation from the real-time MIDI callback. The physical tension model is unchanged. Remaining course preparation still occurs in `noteOn()`; this is not yet a fully real-time-safe voice-start path. The exact commit must pass Windows Actions before its build status is marked verified. Acoustic acceptance remains failed/unapproved.


## Latest validation state — 2026-12-16

Windows Actions run #273: [run](https://github.com/udjd2772/Gameand/actions/runs/49704438603), tested source SHA `5f384dd6b3fbcd1e238ef76095c62bebf6caecde`, final conclusion success. Standalone + VST3 compile passed; CTest 8/8 passed; all four explicit diagnostic executables passed; 71,079,821-byte Windows artifact uploaded as artifact `16957545039` (expires 2026-12-30). Since this was a push event, the PR-specific release step was skipped.

Actual processor render: A4 440.311 Hz, periodicity 0.998856, peak 0.204131, RMS 0.0481633; six-note real-time factor 0.611; twelve-note factor 0.905. The latter passes the current <1.0 gate but leaves limited margin. Run #271's twelve-note factor was 0.876; this single comparison does not demonstrate improvement and timing variance remains possible. The model-generated 1.5 m pressure estimate (0.0322735 Pa peak / 0.0025969 Pa RMS) uses provisional geometry and is not calibrated SPL. No listening acceptance has been granted; the build remains a failed/unapproved instrument candidate.

**Unbuilt follow-up:** source commit `6c82dce9967bf727f32e845d5e663589a0cecd8f` moves full per-key course preparation to host preparation and caches the prepared states. Await its separate Windows build and diagnostic results before calling it verified.


## 2026-12-16 — Candidate #275 validated; #276 pending

Latest completed source build: candidate #275, Actions run [49705369389](https://github.com/udjd2772/Gameand/actions/runs/49705369389), source SHA `6c82dce9967bf727f32e845d5e663589a0cecd8f`. Windows Standalone/VST3 build and CTest 8/8 passed; all diagnostic executables and artifact upload succeeded. Artifact ID `16957108252`, 71,087,799 bytes, SHA-256 `89dbda7eb8e2d6ff0c04c187f7ea66e62c10e3bff70130d557952994f1ca5bae`.

Twelve-note actual processor render factor was 0.865826 (explicit run), compared with 0.905382 in #273. Six-note factor was 0.605327. A4 estimate remained 440.311 Hz with periodicity 0.998856. This is a limited measured real-time improvement, not acoustic approval. Model pressure estimate remains provisional and uncalibrated.

**Current validation:** commit `6a27ffc8db7eafcbd5d1e67656f0af38b62d6833` adds top-register processor checks for MIDI notes 105–108. Actions [#276](https://github.com/udjd2772/Gameand/actions/runs/49706394428) is in progress. The latest source branch includes this test commit, so #275 is not the build of the exact current HEAD. No listening build is approved.

## Current physical-modeling priority — 2026-12-16

The next source revision prioritizes physical excitation calibration over callback micro-optimization. The latest code introduces an instrument-specific measured MIDI-to-hammer-speed profile, preserves the nonlinear felt law, and no longer rejects high-register strings solely because fewer than four partials survive the anti-alias cutoff. Actions #276 is a failed test candidate: Windows compilation succeeded and seven physics suites passed, but `gameand_processor_render_tests` crashed with a segmentation fault. Subsequent heap-allocation and pointer-access fixes plus hammer-velocity calibration are awaiting a fresh Windows build. The project remains NOT ACOUSTICALLY ACCEPTED. CI signal/pitch diagnostics do not establish recognizable piano timbre.

## Current model calibration — pending Windows verification

The physical strike input now uses an empirical Disklavier MIDI-to-hammer-speed curve instead of the prior arbitrary affine mapping. The string loss coefficients are now note-dependent and partial-frequency-dependent using the Bensa et al. measured fit, checked against C2/C4/C7 Table I values. The high-register course now accepts any positive number of retained partials under the unchanged anti-alias cutoff. These changes improve excitation and decay modeling at the equation/parameter level; they do not prove the instrument sounds like a piano. Latest source SHA `738710a5b56fcacf083ea032a9c56029755a9fca` is awaiting Windows build and all eight tests.

## 2026-12-16 — Stulov felt-memory implementation

A new production state-space model replaces the compression-rate felt proxy. Each course string has a local exponential memory state, advanced with an exact first-order-hold update. The key-dependent epsilon/tau values interpolate the Stulov (1995) medium-hammer anchors at A0/A3/A6. The existing force scale and exponent are not copied from the paper because its compression/force normalization differs. Added calibration-anchor and hereditary-course tests. Windows Actions run #300 (49713812859) is in progress; the implementation is not accepted until build/tests complete. Even if CI passes, no acoustic acceptance is claimed.


Verification correction: run #300 (49713812859) was cancelled after a final compile-signature correction. Current Windows run #302 (49714148490) targets source SHA 86dbf52294b96d37cc6582ee49a6602a9380db0c and is still pending completion. No build success is claimed yet.

## Next priority: felt force-scale normalization

The hereditary state-space memory is implemented, but its production force scale and exponent still come from the earlier model. Stulov (1995) provides a dimensionless compression definition y=U/d plus A0/A3/A6 medium-hammer F0, p and string-diameter anchors. The next physics task is to transfer these with correct units and compare published force/contact-time responses. The current felt implementation is therefore an intermediate model milestone, not a finished hammer model.

## 2026-12-16 — Current model state and failed candidate #302

The first production application of Stulov epsilon/tau with the previous unnormalized force coefficient compiled on Windows but failed CTest 1/8. The only failure was the twelve-note real-time gate (factor 1.17174); A4 RMS fell to 0.00696107 and periodicity to 0.98306. This candidate is rejected. The following source revision applies Stulov's full dimensional mapping using y=U/d, F0 converted to newtons, and key-dependent p/d/epsilon/tau. It also precomputes memory integration coefficients and avoids duplicate contact-mode traversal. Current source SHA fe518732f090936443d81d24bd46e3745376e6bc is being verified by Actions #314 (49715538807). Acoustic acceptance remains unapproved.


Verification correction: run #314 failed during test-source compilation because escaped newline literals were broken in PianoScaleTests.cpp. The test source is repaired; run #315 (49716244353), source SHA 9ee4d67decbd72ab083d9a030387ee1c22863a62, is pending. Do not treat #314 as a model test result.

## Windows candidate #315 — dimensional felt model

CI status: passed.

Source SHA 9ee4d67decbd72ab083d9a030387ee1c22863a62; Actions run 49716244353. Windows x64/MSVC Standalone/VST3 build passed and CTest passed 8/8. Actual JUCE processor diagnostics report A4 440.414 Hz, periodicity 0.996829, peak 0.326358, RMS 0.0585484. Six-note realtime factor 0.489872; twelve-note factor 0.727274. Top notes 105–108 all rendered nonzero peaks. Artifact Gameand-Windows-x64 (ID 16961527303), SHA-256 294125000f0fe6e987593461e1ffc1f513a15fc8d1318b8e77354dce4e01dd85.

The dimensional Stulov transfer resolved the under-excitation seen in the prior epsilon/tau-only candidate. CI success does not establish piano timbre; the artifact remains a test candidate pending listening approval and instrument-specific calibration.

## 2026-12-16 — Unison detuning model

The engine no longer forces every string in a unison course to the exact same frequency. A literature-derived symmetric tuning spread is now applied per string while preserving the geometric-mean course pitch. The spread envelope is 1 cent through MIDI 50, 2 cents at F6, and 5 cents at C8. The source test verifies all 88 notes, two-/three-string symmetry and single-string bass behavior. This is a tuning prior only; individual per-key string offsets and shared-bridge feedback still need measurement and calibration. Windows Actions #320 (49717274532) is pending.

## Windows candidate #320 — unison detuning integrated

CI status: passed. Source SHA aa95683e5011e6426bdfac0b9b87e3b73961f946; Actions 49717274532. Windows Standalone/VST3 build and all eight tests passed. Actual JUCE A4 diagnostic: 439.584 Hz, periodicity 0.999127, peak 0.326241, RMS 0.0579981. Six-note and twelve-note realtime factors: 0.677941 and 0.896937. Top-register notes 105–108 all rendered. Artifact ID 16961738577, SHA-256 8c12e20ea94aa799f6c6395d0525a3756c51605fc3eff673a5fbea1717e27079.

The production course now has symmetric per-string tuning offsets; its mean pitch remains unchanged. The spread is an evidence-based prior, not per-key measurement of this specific piano. Acoustic approval remains pending.

## 2026-12-16 — Shared bridge/soundboard feedback

The production architecture has been changed from one-way course-to-board force injection to a reciprocal shared bridge port. Each course reads board displacement/velocity from the 8-zone, 64-low-mode reduced port, applies a spring/damper contact reaction, and returns the equal/opposite force to the shared 1083-mode board. All notes share the same board state, enabling cross-note coupling. Tests for port state and reciprocal course force have been added. Windows validation for source commit 555a1bfc28f3d2f1a0f86fdca21a9c90d846a4f7 is pending. This is a staggered explicit coupling and is not yet claimed passive or acoustically calibrated.


Verification correction: run #321 (49718891705) failed 2/8 tests. The new Soundboard test object exhausted the stack, and six-note output clipped with the initial 4.8e6 N/m delayed feedback spring. Both were corrected: heap allocation for the test object and a 4.8e5 N/m / 2.5 Ns/m provisional port. Current Windows run #322 (49720121400) is pending.

## Remaining string physics gap: false beats

Current production strings have one transverse polarization. The unison tuning profile produces between-string beating, but Capleton's false-beat mechanism requires two orthogonal polarizations and anisotropic bridge admittance. The scalar bridge feedback port does not yet model this. Next high-priority physics work is a dual-polarization string model with a 2x2 bridge-admittance matrix, using fitted/measured values rather than arbitrary frequency splits.

## Windows candidate #322 — reciprocal bridge feedback

CI status: passed. Source SHA 4610989c150a516f4d0f53f19087ff77e074d5fe; Actions run 49720121400. Windows Standalone/VST3 build and all eight tests passed. A4 diagnostic: 441.976 Hz, periodicity 0.998727, peak 0.286449, RMS 0.0298388. Six-note and twelve-note realtime factors: 0.635494 and 0.917009. Artifact ID 16963561786, SHA-256 55cc91b5ace21770bd18ef121b26310c11c25e87eca769814d292357c7244e44.

The shared-board feedback now passes CI at the reduced provisional port impedance. The earlier 4.8e6 N/m setting clipped six-note output; 4.8e5 N/m avoids clipping but shifts A4 sharp and lowers RMS. The board coupling is not calibrated or acoustically accepted.

## Current physics correction — per-string hammer contact

Stulov's 1995 A3 example is explicitly one string of a three-string set. Its fitted F0 is a per-string contact coefficient. Production previously divided F0 by the course string count, weakening the local force law and preventing the shared hammer reaction from scaling with the number of struck strings. The current source removes that division in both force and stored-energy calculations and adds a one-vs-three-string force-ratio regression. Windows run #333 (49795818102), source SHA 02ad32e58c4c97ed0b088d15b99dba47eea7104f, is pending. The correction is not acoustically accepted until rendered results are reviewed and user listening approval is obtained.

## Current physical-modeling update — finite hammer width

Production excitation now uses a dynamic finite-width hammer contact window derived from key-specific hammer crown radius and instantaneous felt compression. The prior point strike shape is multiplied by sinc(k*a), where a=sqrt(2Ru-u²), to represent the average of a uniform spatial force window. Crown radius anchors A0/A3/A6 (17/11/5 mm) are from Stulov (1995), DOI 10.3176/eng.1995.2.05. The finite spatial excitation method is supported by Chaigne & Askenfelt (1994), DOI 10.1121/1.408459. The uniform window is an approximation and remains uncalibrated against real hammer pressure profiles.

Windows run #343 (49797419206), source SHA 262ecdded23c86b5570ccb760135ce4e26b022ae, is pending. Previous #333 passed CTest 8/8 and produced a 2.899:1 initial force ratio for three-string versus one-string courses after correcting per-string Stulov F0 normalization. Acoustic acceptance remains pending user listening approval.


## Damper model milestone

MIDI note-off now activates a finite-width, mode-dependent damper dashpot instead of the former uniform instantaneous 18 s⁻¹ damping. The modal loss is calculated from the average sin² motion over the pad and a characteristic-impedance matching factor. Contact settles exponentially over 15 ms. At note-on the damper is assumed lifted before hammer impact; key/action timing is still abstracted.

The transferred profile (position 0.14L, 20 mm width, impedance ratio 0.1, damperless above MIDI 86) is provisional and must be fitted to actual piano release recordings. The Windows validation run for this source change is pending. This is a physical-model improvement, not acoustic acceptance.


## Sustain-pedal status

MIDI CC64 now maps continuously to released-note damper contact, including half-pedal. Voice key-down state prevents pedal-up from damping notes whose keys remain held. Lift/fall time constants are 5 ms/15 ms. The latest source commit is bfb952d45da23137be55eea41711f5ec3cf751b2; Windows Actions run 49802565243 is pending. This is a physical-model feature under validation, not user-approved acoustic quality.


## Sustain lifetime and free-decay CPU correction — 2026-12-16

Source audit found that MIDI CC64 lifted the damper but the processor still retired released voices after five seconds. A pedal held longer than that could therefore become silent despite the damper remaining lifted. Full CC64 now suspends the retirement countdown; releasing the pedal starts the normal release-tail countdown. Half-pedal retains its finite release behavior and partial damper contact.

The coupled-course modal evaluator also computed the hammer contact-patch sinc for every partial on every integration substep after the corresponding string's contact force had become zero. The evaluator now skips the contact-patch square-root/sine work when there is no positive hammer force; the free-decay modal force equation is unchanged.

A processor-level regression now holds CC64 beyond five seconds and measures the final 250 ms before pedal release. Windows Actions validation is required. No CPU improvement or acoustic acceptance is claimed until the 12-note real-time gate and listening/physical validation are complete.

 
## Validation correction — Actions #49802565243

Windows configuration succeeded but the build stopped in PluginProcessor.cpp because JUCE 8 does not expose MidiMessage::controllerSustain as a class member. The MIDI controller number is the standardized literal 64. Replaced the unavailable symbol with the explicit CC64 number in commit 9f5fb77f9c2536a0fb415c3f245449e8465eca9a. No test was reached in run #49802565243; the corrected Windows run #49803364390 is pending. 


## Next high-impact model gap

The next major string-physics milestone is longitudinal/transverse geometric coupling. Current production models only transverse string modes. Literature shows the missing longitudinal wave field contributes phantom partials and precursors. A proper implementation needs longitudinal modal states, energy-consistent coupling and a longitudinal bridge-force/radiation channel. A scalar transverse tension correction is not a substitute. This remains planned; no code or acoustic result is claimed.


## Windows Actions #356 failure analysis and half-pedal test correction — 2026-12-16

Run #356 (49803364390), source `9f5fb77f9c2536a0fb415c3f245449e8465eca9a`: Windows configure and Standalone/VST3 compilation passed. CTest passed 6/8. The sustain-pedal processor regression passed after holding CC64 beyond five seconds; top-register notes 105–108 were non-silent. The half-pedal mechanics test failed because its setup struck the course (damper contact=0) and then raised the target to 0.5, which is a damper fall, while the assertion incorrectly expected the lift time constant. The test now starts from the prepared fully seated damper (contact=1), lowers the contact target to 0.5, and checks the exact lift exponential; it then checks return to contact=1 against the separate fall exponential. The production model equations are unchanged by this test correction.

The actual twelve-note processor test measured 1123.19 ms per simulated second (real-time factor 1.12319), above the hard 1.0 gate. Six-note factor was 0.772401. The single-note MIDI render factor was 0.258451, A4 estimate 441.799 Hz, periodicity 0.998741, peak 0.292087 and RMS 0.0304987. These are signal-path diagnostics only; they do not establish timbre quality. The twelve-note gate remains failed. Next engineering step is to isolate the shared 1083-mode soundboard cost from the twelve active course solvers before making any stability or physical-parameter compromise. No release or listening candidate is approved from #356.


## Windows Actions #357 — 2026-12-16 — test correction confirmed, realtime gate still fails

Run #357 (49808404145), source `9edc0d8e83d4050f07d487847ed7820ab0fafd6f`: Windows 2022/MSVC configuration and Standalone/VST3 compilation passed. CTest passed 7/8. The corrected half-pedal lift/re-engagement regression passed, confirming that the prior failure was the test's reversed initial condition rather than a production time-constant defect. The sole remaining failure is the twelve-note processor realtime gate: measured render factor 1.11897 (1118.97 ms per simulated second), still above 1.0. Six-note factor was 0.770556; single-note factor was 0.264567. The processor render diagnostic measured A4 441.799 Hz and periodicity 0.998741; these do not establish piano timbre or acoustic realism. Since CTest failed, later diagnostics, packaging, artifact upload and release publication were skipped. No build artifact was produced or approved.

### Source optimization after #357

The hot modal loop previously recalculated `2 * modalMass * damperDecayRate` for every active string mode at every integration evaluation, although both factors are invariant after `prepare()`. The coefficient is now precomputed once per mode as `damperDampingCoefficient = 2 * modalMass * damperDecayRate`. The evaluator checks damper contact once and uses the original baseline damping directly when contact is zero; when contact is nonzero it applies the same coefficient multiplied by the current contact amount. This preserves the physical damping law and all modal counts, sample rates, and integration substeps; only invariant arithmetic is moved out of the sample loop. This is a performance hypothesis, not a measured improvement until the next Windows run. Next validation must compare the 12-note realtime factor and all mechanics/energy/convergence tests. No acoustic claim is made.


## Windows candidate #359 — 2026-12-16 — CI PASS / NOT LISTENING-APPROVED

- Actions: https://github.com/udjd2772/Gameand/actions/runs/49810140301
- Source commit: `fb9c59504c857926a01a88e1a290f12ef6ba2a6e`
- Windows 2022 / MSVC: Standalone and VST3 compiled; all **8/8 CTest suites passed**.
- Twelve-note processor gate: **0.76859×** realtime (768.59 ms per simulated second); separate post-test diagnostic: 0.773374×. Six-note gate: 0.54890×; separate diagnostic: 0.548668×.
- Single A4 processor diagnostic: estimated 441.799 Hz, periodicity 0.998741, peak 0.292087, RMS 0.0304987. These are signal-path measurements only, not timbre or acoustic validation.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49810140301/artifacts/17007576015), 71,512,672 bytes; SHA-256 `6011023283f419d1d3f64fe221b35821448b88cd7bedbedc148189bcc15d6851`.
- The PR-release step was skipped for this push-triggered run. This is an Actions artifact, not a published GitHub Release.
- **Verdict: engineering candidate only.** No acoustic validation or user listening approval. The diagnostic labels “FAILED pending … validation” in the test output denote unresolved product-validation gates, not failed CTest assertions.


## Soundboard/bridge regime and production-port audit — 2026-12-16

Source reviewed: `source/physics/ModalPiano.cpp`, `ModalPiano.h`, `CoupledPianoCourse.cpp`, and `PluginProcessor.cpp` at the current branch snapshot.

1. The radiation renderer advances all 1,083 global clamped-Ritz modes (up to 20 kHz), but the bridge displacement/velocity feedback port is accumulated from only the first 64 frequency-sorted modes. Re-evaluating the source's own generic plate constants gives mode 64 at 1,433.6067 Hz and mode 65 at 1,439.9779 Hz. This is a model cutoff, not a measured piano frequency.
2. Boutillon & Ege (2013), *Journal of Sound and Vibration* 332, 4261–4279, DOI [10.1016/j.jsv.2013.03.015](https://doi.org/10.1016/j.jsv.2013.03.015), describe an approximately 1.1 kHz transition from global/sub-plate behavior to localized inter-rib waveguides, with a 1–1.5 kHz transition zone. Their high-frequency local point impedance uses the three adjacent waveguides (Z_{i-1}+Z_i+Z_{i+1}), not an indefinitely extended homogeneous global-plate modal basis. The current 64-mode port cutoff sits inside that transition, while the global modal radiation bank continues to 20 kHz. This is a structural-model limitation; merely increasing the 64-mode count would not fix it.
3. In the production route, each note still has its own reduced bridge coordinate. It is coupled to the shared board through provisional constants (k_c=4.8\times10^5\,\mathrm{N/m}) and (c_c=2.5\,\mathrm{N\,s/m}). The course samples the shared board port once per output sample; its internal substeps hold that port state, and the reaction is applied to the board's next sample. This is a delayed, sample-held reciprocal approximation, not a simultaneous shared bridge/board solve.
4. `Soundboard::mobilityAt()` is a separate frequency-domain sum over the active modal bank; the production audio path does not use it to generate the time-domain bridge-port state. Its positive-conductance test therefore does not prove passivity or energy consistency of the production sample-held coupling.
5. No measured bridge transfer mobility, bridge attachment residues, actual rib spacing/guide lengths, named-board modal fit, or full production course+board energy ledger is present. The present spring/dashpot values and generic board constants remain provisional.

### Required next engineering gate

Do not tune these constants by ear or by output gain. First add a production-route regression that records course energy, board modal energy, interface spring energy and interface work over a lossless isolated strike; then quantify the energy residual and time-step dependence of the current sample-held port. In parallel, separate the soundboard into (a) a measured/validated low-frequency sub-plate model, (b) an explicit 1–1.5 kHz transition, and (c) a point-specific three-adjacent-waveguide high-frequency mobility model. The high-frequency radiation field must be derived from localized structural motion rather than reusing global plate modes by assumption. Preserve this as an unvalidated research branch until the passivity, convergence, mobility and pressure comparisons pass.

Additional evidence:
- Boutillon & Ege (2013) full paper: https://ppi-lms.polytechnique.fr/xavier.boutillon/Annexes/Boutillon2013.pdf
- Chaigne, Cotté & Viggiano (2013), JASA 133, 2456–2466, DOI [10.1121/1.4794387](https://doi.org/10.1121/1.4794387), report rib-spacing-driven localization and bridge spatial filtering: https://pubmed.ncbi.nlm.nih.gov/23556610/
- Miranda Valiente, Squicciarini & Thompson (2024), JASA 155, 3213–3232, DOI [10.1121/10.0025925](https://doi.org/10.1121/10.0025925), compare soundboard models and their influence on string vibration: https://pubmed.ncbi.nlm.nih.gov/38742965/


## External production-port energy-ledger correction — Windows candidate #362 pending

Source commits:
- `da30de867630692ee4258a27cf3d1c9b42310a66`: `CoupledPianoCourse::storedEnergyJoules()` now includes the recoverable interface-spring potential when the course uses the production external shared-board port and has no private board modal bank.
- `0792e131ee9a18a08d5cbd53293071378ea2f851`: corrected the class-level architecture comment to describe the sample-held external board port accurately; the production coupling is reciprocal in force routing but is not a measured simultaneous mobility solve.
- `d423b59063af05bc2d849607912dc088e91da3dc`: added a regression that holds the external board port at 1 mm displacement with the course otherwise at rest and checks the exact spring energy (E=\frac12 k_c\Delta x^2). With the current provisional (k_c=480,000\,\mathrm{N/m}), the expected stored energy is 0.24 J.

This fixes an energy-accounting omission in the diagnostic API; it does not change the audio render equations or establish production-port passivity. The external board's own modal energy is still outside the course-only energy function. A full coupled energy residual and substep-convergence test remain required.

**Windows Actions #362:** https://github.com/udjd2772/Gameand/actions/runs/49812807150 — pending on source head `d423b59063af05bc2d849607912dc088e91da3dc`. Do not claim the regression or build passes until CTest completes. The previous #359 remains the latest completed Windows candidate.


### Additional soundboard mobility audit finding — 2026-12-16

The source audit found a mismatch: the time-domain soundboard bank uses per-mode loss factors (0.064 for its first mode and 0.025 for higher modes), while `Soundboard::mobilityAt()` currently hard-codes 0.02 for every mode. Consequently, its positive-conductance/mean-mobility test is not a frequency-domain evaluation of the exact time-domain modal bank. The current 0.00075–0.00120 s/kg mean-conductance window is only a generic scalar sanity envelope, not a measured complex-FRF fit. This is documented in `docs/BRIDGE_PORT_AUDIT_2026-12-16.md`.

Next source task after Windows #362 completes: use each prepared `mode.lossFactor` in `mobilityAt()` and add a regression proving the frequency-domain response uses the same damping parameters as the time-domain bank. Do not alter the runtime renderer's damping until independent measurements justify it.


## Windows candidate #362 — 2026-12-16 — CI PASS / NOT LISTENING-APPROVED

- Actions: https://github.com/udjd2772/Gameand/actions/runs/49812807150
- Source: `d423b59063af05bc2d849607912dc088e91da3dc`
- Windows 2022 / MSVC: Standalone and VST3 compilation passed; **8/8 CTest suites passed**.
- The new production external-port energy regression passed: 1 mm held board displacement with the course at rest produced the expected interface spring energy **0.24 J** for the provisional 480,000 N/m spring.
- Twelve-note processor gate: **0.785525×** realtime (separate post-test diagnostic 0.790021×). Six-note gate: **0.533465×** (separate diagnostic 0.535635×). Single-note A4 processor render: 0.172415×.
- A4 estimate 441.799 Hz, periodicity 0.998741, peak 0.292087, RMS 0.0304987. These remain signal-path diagnostics, not acoustic/timbre evidence.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49812807150/artifacts/17006739947), 71,512,944 bytes; SHA-256 `6e453aac4e248b257a4ba5b4743353aaaac1304bfee8c8134ec63bc41bd9e21e`.
- Release publication steps were skipped for this push-triggered run. This is an Actions artifact, not a published GitHub Release.
- **Verdict: engineering candidate only.** No acoustic validation or user listening approval. “FAILED pending … validation” diagnostic labels are explicit product-validation gates, not failed CTest assertions.

## Source changes under Windows candidate #366 — PENDING

- `8791430e5ac53de32826073b68576f34fc668cc5` exposes the prepared soundboard modal mass for independent frequency-response diagnostics.
- `52434876ca913f5bd3712b36309c6dd40e8a2fdf` fixes `Soundboard::mobilityAt()` to use each mode's prepared loss factor instead of a second hard-coded 0.02 damping value. The time-domain renderer is unchanged.
- `c05a7691060008f2654f083f06242ec49996ae31` adds an independent full-complex mobility reconstruction using each prepared mode's frequency, modal mass, shape and loss factor. It detects future divergence between the frequency-domain diagnostic and the time-domain modal bank.
- `dd696a1243dca4317bfa455ce2163e8f0cf6417f` corrects diagnostic line endings in the external-port energy regression.
- Windows Actions #366: https://github.com/udjd2772/Gameand/actions/runs/49814096214 — pending. Do not claim these source changes pass until this run completes.


## Documentation system — 2026-12-16

Canonical index: [INDEX.md](INDEX.md). Historical reconciliation: [REPOSITORY_HISTORY.md](REPOSITORY_HISTORY.md). Mandatory agent/contributor rules: [../AGENTS.md](../AGENTS.md). Automatic enforcement: [../.github/workflows/documentation-policy.yml](../.github/workflows/documentation-policy.yml) and [../scripts/check_docs_policy.py](../scripts/check_docs_policy.py). Canonical release archive: [RELEASES.md](RELEASES.md); root RELEASES.md remains a compatibility pointer. GitHub Wiki is enabled in metadata but Gameand.wiki/Home.md returned 404; no pages were accessible. Actions #366 run 49814096214 was pending at its last inspection; do not infer a result. Source/test/build/automation changes must update this file and DEVELOPMENT_LOG. CI remains separate from acoustic listening acceptance.


## Latest Windows build — candidate #366 (2026-12-16)

**CI PASS / NOT LISTENING-APPROVED.** Windows 2022/MSVC Standalone and VST3 compiled; CTest 8/8 passed. Actual JUCE A4 render: 441.799 Hz estimated, periodicity 0.998741, peak 0.292087, RMS 0.0304987. Six-note realtime factor 0.632402; twelve-note 0.902294. Artifact [ZIP](https://github.com/udjd2772/Gameand/actions/runs/49814096214/artifacts/17008126896), SHA-256 `55e746cb65c0801cdf939269d52073bf4d000fc567033b011325fc67ef8a002b`. Release steps skipped. The 0.24 J external interface-spring regression checks one energy-ledger term only. No acoustic acceptance; pressure, bridge coupling and board model remain provisional. See [DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md) for full evidence.


## Documentation branch synchronization — 2026-12-16

PR #7 merged the consolidated documentation and policy into `main`. This branch now mirrors the canonical #366 build result and docs inventory. PR #4 source work is documented in the cumulative log, architecture, research traceability and subsystem audits; this synchronization entry makes that fact explicit in the PR diff for the active documentation gate. No DSP code changed here. PR #4 is still unmerged and acoustically unapproved.


## Reciprocal soundboard port coverage correction — 2026-12-16

- Source commits: `6dcd4fc` (port interest mask), `f1e22bc` (complete modal reduction), `3b4b18a` (regression test).
- The previous bridge feedback port summed only the first 64 modes even though the radiated pressure used all 1,083. This imposed an arbitrary low-frequency truncation on the force/velocity feedback seen by active strings.
- The port now records which of the eight spatial bridge zones active courses query. On the following board render it reduces every retained mode at those requested zones, rather than computing all eight zones unconditionally. This removes the 64-mode approximation without multiplying the port work by eight when only a few zones are active.
- The regression independently evaluates the initial impulse displacement as F/Fs² times the sum of phi_i(x_b,y_b)²/m_i across the complete active modal bank and compares it with the port output. The previous 64-mode implementation would fail this comparison.
- This corrects modal coverage, not the coupling integrator. The external port is still sample-held and staggered; the one-sample delay can alter energy exchange and requires a separate coupled passivity/convergence audit. No claim of measured piano behavior or acoustic success.
- Windows validation: run [49818282803](https://github.com/udjd2772/Gameand/actions/runs/49818282803), source `3b4b18aaabefd1d5395d90afe6414d8a074863c8`; pending when this entry was written.

## Bridge–soundboard interface dissipation diagnostic — 2026-12-16

- The course now exposes the relative velocity at the same evaluation state as its bridge-contact force and reports interface dashpot loss as P_d = c(v_bridge-v_board)^2, non-negative for either direction of slip.
- The regression checks the production-style external shared-board port against this constitutive identity and retains the separate interface-spring stored-energy check.
- This is a local constitutive/passivity invariant only. It does not close the shared system's sample-held energy balance or validate the physical board/bridge calibration.
- Source/test commits: d908ecd, ceaab56, 0067d39, 0b5fc60.
- Windows Actions for the latest source are pending; no build or test result is claimed yet.
## CI coordination note — 2026-12-16

- Intermediate documentation-policy failures occurred because source commits reached the branch before their cumulative documentation updates. The gate passed once the required log/status/specialist records were committed; latest confirmed policy run: 49820056923.
- Intermediate Windows runs were cancelled by same-branch concurrency while the staged source commits were landing. Consolidated validation is run 49819836128 for source/test head 0b5fc60445307aa8ece7701d81290b4533d15a7c; CMake Configure is still in progress at this snapshot. No build/test result is claimed.

## Windows polyphony regression — 2026-12-16

- Run [49819836128](https://github.com/udjd2772/Gameand/actions/runs/49819836128), source `0b5fc60445307aa8ece7701d81290b4533d15a7c`: CMake configure and Standalone/VST3 compilation passed; CTest failed 7/8.
- Failure: `gameand_processor_render_tests` 12-note realtime factor 1.13433 (1,134.33 ms per ~1 s audio). Six-note factor 0.744786. The processor render and diagnostics after the failing gate were not packaged; no artifact exists from this run.
- A bounded integration-step experiment was committed as `c054d6444c1eef4f7c3f5f501b5511133f027bdb`: maximum substep cycles 0.10 -> 0.125. This is pending Windows numerical and realtime validation; do not treat as accepted.
- A4 diagnostic was 441.887 Hz with periodicity 0.998831; these checks do not constitute listening approval or realistic piano timbre validation.


## Rejected integration-step experiment — 2026-12-16

- Run [49821985539](https://github.com/udjd2772/Gameand/actions/runs/49821985539): Windows Standalone/VST3 compile succeeded; CTest 7/8 failed on the 12-note real-time gate.
- 12-note render: 1,395.75 ms / ~1 s audio (1.39575x); six-note: 916.886 ms (0.916886x). This was worse than the previous 0.10-cycle run, so the 0.125-cycle setting is rejected.
- Source commit `2eb3d136daf46b77b5a6ea70fbaf151235742b4b` restores the 0.10 cycles/sample integration ceiling.
- Code-path audit: the shared 1,083-mode board advances once per sample; each active note independently evaluates its three-string modal course twice per internal substep. This identifies the main optimization candidate by operation count, not measured profiler attribution.
- No artifact was uploaded; no performance or acoustic approval is claimed. Next: instrument and optimize the per-course modal hot path without lowering retained mode count or loosening integration accuracy.


## Updated product ceiling — 2026-12-16

Target: Windows x64, 32-bit floating-point host audio, up to 384 kHz, and 256 simultaneous voices. maximumPolyphony is now 256 and the renderer iterates a compact active-voice list. A Windows processor regression now exercises one A4 note at 384 kHz through the float32 processBlock path. These are implementation and smoke-test additions only; the 256-voice / 384 kHz real-time target is not certified. The last measured 12-note run was over the real-time budget, so 256-note throughput is a major unresolved engineering gate. See DEVELOPMENT_LOG.md for scope and acceptance requirements. No listening approval.


### Documentation gate sequencing — 2026-12-16

The 384 kHz smoke-test ordering correction is recorded in DEVELOPMENT_LOG.md. A policy run on the test-only follow-up initially failed because the required log/status updates were outside that push range; both cumulative records are now changed together in one follow-up commit for the gate.


## Output format selection — requirement added 2026-12-16

Required user-selectable output settings: **44.1 / 48 / 96 / 192 / 384 kHz** and **16 / 24 / 32 bit**. This is a requirement only; it is not yet implemented. The standalone application must negotiate actual supported Windows device formats and visibly report the active format. The VST3 plugin cannot set the DAW's hardware sample rate or physical output bit depth; it follows the host sample rate and currently processes float32 buffers. Internal physical states remain double precision. No integer output or device-format support is claimed until tested at the actual Windows output boundary.

The former 384 kHz target is removed from the selectable product-rate list. Candidate #385's 384 kHz smoke test failed with silent output; no artifact was produced. See DEVELOPMENT_LOG.md and RELEASES.md.


### Selectable-rate regression scope — 2026-12-16

The processor test now exercises non-silent float32 output at 44.1/48/96/192/384 kHz. This is a smoke regression only, not an in-app selector or device-format negotiation. 16/24/32-bit PCM output selection remains unimplemented; no bit-depth support is claimed. Physical-time equivalence and real-time limits remain separate validation gates.


### Windows candidate #386 — pending

Actions [#386 / 49830855233](https://github.com/udjd2772/Gameand/actions/runs/49830855233), source `325c3d4bb27e8641f070897c2f30ce39244ac9f6). Tests now cover the four requested sample rates. Windows build and CTest are still in progress; no result or artifact is claimed. Documentation policy run 49830855220 passed.


### Expanded output encoding options — 2026-12-16

The output requirements now include both integer and floating-point encodings. Sample rates: **44.1 / 48 / 96 / 192 / 384 kHz**. Integer PCM: **16 / 24 / 32 bit**. Floating-point: **32-bit float / 64-bit float**. The 32-bit integer and 32-bit float choices must be clearly distinguished in the UI. Internal physics and mix accumulation remain float64; a no-narrowing float64 output is available only when the actual host/device path accepts float64. VST3 follows host negotiation; standalone must query the Windows endpoint and show the actual negotiated format. These output selectors and the complete conversion/negotiation path are not yet implemented or verified.


### JUCE double-precision host path — implementation added

The processor now advertises and implements AudioBuffer<double> processing in addition to float32. Both paths use one shared renderer, so the double callback does not narrow samples through float32 before writing the host buffer. Regression coverage exercises float64 output at 44.1/48/96/192/384 kHz. Host negotiation is still controlled by the DAW; actual host negotiation must be tested separately. The Windows standalone device's accepted format is independent and may still require a final-boundary conversion. Integer PCM 16/24/32 and device-format negotiation are not yet implemented.


### Float64 regression fixture correction

The float64 test now declares its own sample-rate list so it is independent of the subsequent float32 smoke-test block. Windows build/test result is pending; no capability certification is implied until CI passes.


### Sample-rate matrix correction

The selectable rates are **44.1 / 48 / 96 / 192 / 384 kHz**. 384 kHz is explicitly included in both float32 and float64 processor regression loops. This verifies only that the processor can be prepared and produce finite non-silent test output at that rate; it does not certify real-time performance or Windows endpoint support. Integer PCM and device negotiation are still pending.


### Audio reliability priority — requirement accepted 2026-12-16

Priority is uninterrupted playback under a declared safe workload, not forcing 384 kHz / float64 / 256 voices onto every CPU. The user accepts capability-dependent limits, but does not accept internal stalls/dropouts when CPU headroom and device buffering are adequate.

**Not implemented / not certified:** callback deadline telemetry; callback lock/allocation/I/O audit gate; dense MIDI burst bounds; bounded cross-thread command/worker design; safe overload/voice-capacity policy; Windows real-device loopback/dropout stress. Current processBlockImpl() computes the full active voice and soundboard render synchronously. noteOn() copies a prepared course state on the callback; full-pool voice stealing scans 256 slots. Existing aggregate realtime-factor tests do not establish glitch-free callback behavior.

Acceptance requires bounded callback work, no callback-side blocking or allocation, measured callback duration against blockSize / sampleRate with tail latency and zero internal deadline misses throughout the supported workload, and real Windows loopback stress across buffer sizes, sample rates, MIDI bursts, pedal/release and device restart. Do not automatically select a lower workload profile. The user chooses sample rate, precision, and polyphony. Report measured capability limits without changing the user's selections. External OS/driver/hardware failures remain outside an absolute guarantee.


### Output option policy clarified — 2026-12-16

Automatic CPU-based quality/sample-rate/precision/polyphony reduction is **not wanted**. The user will select lower output options when necessary. Preserve user-selected settings; never silently change them at runtime. Capability measurements and warnings are allowed, but any downgrade is user-initiated. This does not permit callback deadline overruns: internal blocking, allocation, synchronization and unbounded work must be fixed rather than hidden by auto-degradation.


## User-selectable polyphony ceiling — 2026-12-16

- Production voice-bank capacity is **384** simultaneous voice slots.
- UI choices are exactly **32 / 64 / 128 / 256 / 384**; the default is **128**.
- The selected ceiling is stored atomically and read at MIDI note-on. New voices are allocated/voice-stolen only within the selected index range. There is no automatic reduction or quality fallback.
- Lowering the ceiling does not abruptly cut already sounding voices outside the new range; their existing release tails are allowed to finish, while new note allocation obeys the selected ceiling. Thus a brief tail-overlap above the newly selected count is possible.
- Tests verify the 384-slot capacity declaration and exact selection API values. They do **not** prove 384 simultaneous voices can render in real time. Dedicated 384-note stress and per-callback deadline/Windows loopback gates remain required.


## Default polyphony changed to 128 — 2026-12-16

The default selected polyphony is now **128 voices**. The available user choices remain 32, 64, 128, 256, and 384. This changes only the initial selection; the maximum preallocated capacity remains 384 and no runtime auto-reduction is introduced. The processor default and regression assertion were updated together.

### 384 kHz engine preparation guard corrected — 2026-12-16

A source audit found that three lower-level preparation guards still capped the coupled piano course, modal string, and soundboard at 192 kHz, despite the advertised 384 kHz option and processor smoke tests. At 384 kHz, the active course/soundboard could remain unprepared, causing a silent or incomplete render. The guards now accept up to 384,000 Hz, matching the documented user-selectable range. Windows CI must verify non-silent float32 and float64 output at 384 kHz. This is not a claim of device support or real-time capability; no automatic downgrade is permitted.


## Current engineering state — 2026-12-17

**Classification: FAILED / NOT ACCEPTED.** The active source has a 1–3-string coupled course per note, nonlinear felt contact with reduced hereditary state, a reciprocal sample-held external bridge/soundboard port, and a shared 1,083-mode soundboard. The port uses eight spatial zones and is force-reciprocal, but a synchronized global energy-preserving bridge/board solve is not yet established. Earlier status text describing a one-way string-to-board path and a 12-mode isotropic board is historical and no longer describes the current branch head.

Latest Windows evidence is Actions #392: Standalone/VST3 compilation succeeded, but CTest was 7/8 because the 12-note render exceeded real time (1,132.55 ms per ~1 s, RTF 1.13255). No artifact was uploaded. Do not mark this candidate successful or listening-approved. The current modeling priority is a power-consistent shared bridge/board coupling and calibration of board mobility/residues; do not weaken the 0.10 cycles/sample accuracy ceiling or reduce model order to conceal failures.

Current user settings remain 44.1/48/96/192/384 kHz, 16/24/32-bit integer plus float32/float64 output targets, and polyphony 32/64/128/256/384 with default 128. No automatic reduction is allowed. Actual Windows endpoint format negotiation, integer PCM conversion, maximum-polyphony real-time validation and acoustic acceptance remain open. See [Engineering report 2026-12-17](ENGINEERING_REPORT_2026-12-17.md).


## Documentation policy correction — 2026-12-17

The external bridge-port force-sign regression and its cumulative engineering records are now committed together in one Git tree update. Earlier split commits caused the repository's range-based documentation gate to report missing `docs/DEVELOPMENT_LOG.md` and `docs/STATUS.md`; this combined update corrects the sequencing error without changing or weakening the policy. The Windows source/test validation remains a separate gate.


## Real-time profiling follow-up — 2026-12-17

The Windows run #49839609492 compiled the VST3 and Standalone targets and passed 7/8 CTest cases. The new external bridge-port sign/symmetry regression passed. The remaining failure is the 12-note processor render: 1,359.98 ms for approximately 1 second of audio (real-time factor 1.35998); the six-note render was 875.997 ms (factor 0.875997). The 1-note processor diagnostic was 336.377 ms for the test's approximately one-second render. The failure is therefore specifically the higher-polyphony production path, not a missing note or silent output.

A semantics-preserving soundboard hot-loop optimization was committed: decode the requested bridge-port zone bitmask once per sample rather than re-running the bit scan for each of the 1,083 retained board modes. Every requested port still accumulates every retained mode; no mode count, physical coefficient, integration substep, sample rate, or output level was reduced. This is a targeted CPU optimization hypothesis and remains unverified until the next Windows timing run. See the engineering report for full context.


## Non-degrading numerical precision policy — 2026-12-17

**Hard engineering invariant:** internal physical-model precision may be increased, but must never be reduced to improve throughput or make a benchmark pass. FP64 is the minimum internal numerical precision for all physical state, constitutive/contact calculations, modal integration, bridge/course coupling, acoustic accumulation, and intermediate physical quantities. Any FP32 conversion is permitted only at an explicitly selected external output boundary; it must not feed back into the physical simulation. A future higher-precision implementation (for example, extended or quad precision) may be evaluated where it demonstrably improves numerical stability, convergence, or physical fidelity, with its own reference tests and performance characterization.

Performance work must instead target algorithmic complexity, cache/data layout, allocation behavior, vectorization that preserves FP64 semantics, safe parallel execution, and removal of mathematically redundant work. No precision downgrade, reduced physical model order, relaxed integration accuracy, silent quality fallback, or automatic setting reduction may be used to conceal a performance failure. If a selected configuration exceeds a machine's real-time capacity, report that honestly and let the user select a lower output rate or polyphony; do not silently change internal physics precision. Every optimization must retain or strengthen convergence, passivity/energy-work, finite-state, and acoustic-reference tests.


### Processor FP64 audio-path trace — 2026-12-17

Verified in `PluginProcessor.cpp`: `renderVoiceMix()` returns double; per-sample acoustic pressure and calibration remain double in the shared templated float/double JUCE callback; conversion to the host's `Sample` type occurs only at the final output-buffer write. The output buffer is never read back into the physical solver. Therefore the traced processor path satisfies FP64 internal audio generation/mixing with FP32 only as the selected final host-output format. This is a focused source-path verification, not an exhaustive repository-wide DSP audit or acoustic acceptance. Windows validation remains pending; this session could inspect the workflow's `workflow_dispatch` declaration but had no dispatch action available to start a run.


### Production physics source FP32 sweep — 2026-12-17

A sweep of all current production files under `source/physics/` found no float declarations, float complex types, float state containers, or explicit float casts. The reviewed physical APIs, parameters, state and arithmetic use double (complex board quantities use `std::complex<double>`). In the processor/editor entry files, float appears only in the JUCE host float-buffer callback and normalized MIDI velocity ingress; the former converts only at final output write, and the latter is converted to double before physical use. This is a source-level type audit, not numerical/acoustic validation. Windows build, convergence/energy validation, performance and listening acceptance remain open.


### 384 kHz compatibility correction — pending Windows test

Found and corrected a stale 192 kHz upper bound in the standalone `StiffString` solver: its preparation limit now matches the project's 384 kHz maximum, and a high-register 384 kHz finite-output regression was added. The active plugin path uses the coupled-course/modal engine, but all compiled physics solvers should honor the same selectable rate range. Source/test commits are present; Windows build and test execution are still pending. Not a verified pass.


### Windows Actions #399 — failed performance gate

Windows x64 / MSVC configured and compiled Standalone + VST3 successfully. CTest result: 7/8 passed. The new high-register 384 kHz `StiffString` regression passed. The sole failure was the production JUCE processor render benchmark: six-note RTF 0.890016; twelve-note RTF 1.36873 (1.36873 s to render 1 s of audio), exceeding the real-time gate. The earlier single-note diagnostic was 0.324056 RTF; this does not compensate for the 12-note failure. The run skipped diagnostic artifact collection and release publication after CTest failed. No build artifact or approved listening build resulted. Treat #399 as FAILED / NOT ACCEPTED.


### Performance optimization candidate — Windows run #400 pending

Removed the duplicate per-mode accumulation into the bridge RHS: modal and hammer bridge loads are accumulated once as the course's string-drive total, then added to the bridge RHS once after the modal loop. This is an algebraically equivalent force balance with changed FP64 summation grouping, not a reduction in model order or integration accuracy. Windows Actions #400 is running against this source change. Its complete physics suite and 6-/12-note real-time factors are required before judging the optimization.

### Windows Actions #400 — duplicate-accumulation optimization did not clear real-time gate

Actions run [#400](https://github.com/udjd2772/Gameand/actions/runs/49855544076), source head `b7d64cd341b1344ff6c37c44ba7b0704ed8effe7`, completed with **failure**. Windows x64/MSVC configuration and Standalone/VST3 builds passed; seven of eight CTest cases passed, including the coupled-course, bridge, MIDI/soundboard and 384 kHz string regressions. The sole failure remained `gameand_processor_render_tests`: one-note 330.675 ms / RTF 0.330675, six-note 921.277 ms / RTF 0.921277, twelve-note 1,399.55 ms / RTF 1.39955. The twelve-note gate requires RTF below 1.0. Artifact collection and release publication were skipped. No installable test build resulted.

The duplicate bridge-load accumulation change therefore has **not demonstrated a performance improvement**. Its twelve-note timing (1.39955) is effectively the same as run #399 (1.36873), while all three timing points are about 1.4–1.5 times slower than the earlier Windows run that measured 0.902294 at twelve notes. The consistent shift across 1/6/12 notes suggests substantial hosted-runner timing variability; it is not evidence that the latest code regressed by that full amount. Preserve both the hard real-time gate and the raw results. Next work must isolate course-modal cost from the shared 1,083-mode board cost before changing solver algorithms. Do not lower FP64 precision, mode count, integration substeps or default polyphony.

### Shared soundboard FP64 structure-of-arrays optimization — Windows run pending

The shared 1,083-mode soundboard hot path has been reorganized from an array-of-structures recurrence into contiguous FP64 structure-of-arrays state and coefficient buffers. Bridge-zone transfer shapes are now stored zone-major, and each requested port is projected as a contiguous reduction across modes. The modal force projection is expressed as an explicit ordered eight-zone sum. The governing recurrence, all 1,083 modes, eight bridge zones, complex Rayleigh radiation coefficients, sample rate, and FP64 state are retained. No model order, physical coefficient, or integration accuracy was reduced. The intended benefit is improved cache locality and MSVC auto-vectorization of the long modal and port-projection loops; this is a hypothesis, not a measured gain. Windows Actions must compile and run the full physics suite, compare the same 1/6/12-note timings, and preserve pressure/port regression results before this change can be accepted.

### Windows Actions #401 — SoA candidate failed integration checks

Actions run [#401](https://github.com/udjd2772/Gameand/actions/runs/49860870959) completed with failure. Windows x64/MSVC build passed, but CTest passed only 5/8. `gameand_modal_piano_tests` and `gameand_midi_soundboard_integration_tests` crashed; the processor render gate also failed at 12-note RTF 1.11562 (1,115.62 ms). One- and six-note timings were 330.405 ms and 781.364 ms. No artifact or release was produced. The crashes motivated moving the large 1,083-mode soundboard state from inline object storage to heap-owned storage allocated only during `prepare()`.

### Windows Actions #402 — stack-footprint regression fixed; real-time gate remains

Actions run [#402](https://github.com/udjd2772/Gameand/actions/runs/49864424587), head `757126dc5a095bb3a16f0ea9972a7f49186f7f2c`, completed with failure. The Windows x64/MSVC Standalone and VST3 builds passed. The two previously crashing tests now pass, and the new compact-object/pre-prepare-reset regression passes. Overall CTest was 7/8: only `gameand_processor_render_tests` failed because six-note rendering took 1,002.87 ms / RTF 1.00287, narrowly over the 1.0 hard gate. Single-note rendering took 413.749 ms / RTF 0.413749. The 12-note case was not reached because the six-note gate failed first. Artifact collection and release publication were skipped. This confirms the stack-footprint failure is corrected in this run, but the build remains unaccepted.

### Shared soundboard fused modal/port traversal — Windows verification pending

The shared soundboard now accumulates the requested bridge-port displacement and velocity projections during the same 1,083-mode recurrence traversal that updates modal state and computes radiated pressure. The previous implementation performed an additional full modal-array traversal for every connected bridge zone. The fused pass retains the same recurrence, all 1,083 modes, all eight drive zones, FP64 coefficients/state, and the same bridge-port transfer functions; it changes only the traversal schedule and floating-point summation grouping. The intent is to reduce repeated reads of the modal state and reduce polyphony-dependent board projection cost. This is an unverified optimization until Windows Actions confirms numerical/integration tests and the 6-/12-note real-time gates. No precision, modal order, integration substeps, or user-selected polyphony were reduced.


### Windows Actions #410 — fused traversal not retained

Actions run [#410](https://github.com/udjd2772/Gameand/actions/runs/49866786606), head `121d7526a9cc6628dee8a896ca0a65615a756fda`, compiled Standalone and VST3 successfully. Seven of eight CTest tests passed; the only failure was the 12-note real-time gate. The actual processor render measured 358.498 ms at one note (RTF 0.358498), 896.007 ms at six notes (RTF 0.896007), and 1,307.12 ms at twelve notes (RTF 1.30712). The modal-piano and MIDI/soundboard integration tests both passed, confirming the heap-storage fix remains effective. No artifact or release was produced. The fused mode-major port accumulation did not meet the 12-note gate and was reverted in favor of the separate contiguous zone-major reductions, preserving the SoA layout and all FP64 state/modes. The benchmark variance across runs remains substantial; component-level profiling is required before another hot-path rewrite.

### Windows Actions #411 — restored zone-major source; performance gate still fails

Actions run [#411](https://github.com/udjd2772/Gameand/actions/runs/49869905610), source commit `8c5df24231e2d09c369f985049a45df49a1b5eee`, completed with failure. Windows x64/MSVC configuration and Standalone/VST3 compilation passed. Seven of eight CTest tests passed, including modal-piano and MIDI/soundboard integration. The only failure was the twelve-note real-time test: 1,270.26 ms / RTF 1.27026. One-note render was 395.001 ms / RTF 0.395001 and six-note render was 880.176 ms / RTF 0.880176. No artifact was uploaded and no release was published. The source revert restores the separate zone-major projection and preserves the integration fixes, but does not satisfy the twelve-note performance gate.

### Soundboard physical-model audit — redesign required before acoustic claims

Research reviewed on 2026-12-17 (Berthaut et al. 2003; Corradi et al. 2017) reinforces that a generic clamped orthotropic plate is not an instrument-specific grand-piano soundboard. The current source does not model explicit instrument-specific rib/bridge/rim geometry, crown, manufacturing residual stress or frame attachment. Do not hand-tune a few frequencies or add arbitrary modes. The next model milestone is a geometry-informed reduced FE/substructure basis or a measured modal basis for a specified piano/configuration, calibrated against complex bridge point mobility at multiple positions and validated on withheld positions/frequencies. The current board remains provisional; no listening approval is claimed.



## 2026-12-17 — profiling work in progress

The latest source change adds a test-only component profiling executable:
- 1/6/12 representative three-string courses measured independently for one second at 48 kHz.
- Their bridge-contact force traces are replayed into the shared soundboard in a separate timing pass.
- The soundboard pass exercises the retained 1,083-mode bank and active bridge-port projection.
- No production audio callback instrumentation or physics-quality reduction was introduced.

Windows Actions #414 (`49873387890`, commit `c6d415fe28470f9b1dbbef9b9589483e0064f7c4`) was still running when this status was written. No timing results, build result, artifact, or acoustic improvement are claimed yet. The preceding #413 was cancelled and is not a valid result.

PR #4 is still open and GitHub currently reports `mergeable_state=dirty`; its branch conflicts with the current `main` base and requires a separate reconciliation before merge. This is independent of the acoustic acceptance gate.

**Current project verdict: FAILED / not approved for listening.** Next decision depends on actual Windows compilation and isolated timing output. Optimize only the measured dominant component while retaining FP64 and the full physical model.



## Research addendum — soundboard prestress (2026-12-17)

Added Mamou-Mani, Frelat & Besnainou (2008), JASA 123(4), DOI 10.1121/1.2836787, to the research traceability. It shows why string downbearing, crown, ribs and bridges must be represented as a prestressed structural state rather than patched by individual modal-frequency offsets. The current generic board has no such prestress state; this remains a design limitation, not a validated model.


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

## Windows candidate #424 — 2026-12-17 — CI PASS / NOT LISTENING-APPROVED

- Actions PR validation: [#424 / run 49880263535](https://github.com/udjd2772/Gameand/actions/runs/49880263535); source SHA: `3419874c01aec07acd1ba64e2dea9215bd57619d` on `physics/soundboard-modal-redesign`.
- Windows x64 / MSVC: Standalone and VST3 compiled; **CTest 9/9 passed**; diagnostic artifact uploaded and versioned prerelease published.
- Actual JUCE processor: A4 estimate 441.887 Hz, periodicity 0.998831, peak 0.280905, RMS 0.030139. Six-note render 585.61 ms (RTF 0.58561; repeated diagnostic 0.58643). Twelve-note render 827.338 ms (RTF 0.827338; repeated diagnostic 0.828843). One-note render 296.623 ms (RTF 0.296623).
- Independent 48 kHz / 48,000-sample profile: 1 voice course 75.3338 ms / board 228.928 ms; 6 voices course 451.833 ms / board 359.661 ms; 12 voices course 903.222 ms / board 532.922 ms. At 12 voices this is 1.56809 microseconds per course-sample and 11.1025 microseconds per board output sample. This harness isolates the components and is not a closed-loop timing measurement.
- Relative to baseline #414, 12-voice isolated course time fell from 1,367.630 ms to 903.222 ms (about 34.0%); board time rose from 446.606 ms to 532.922 ms (about 19.3%). The current measured course path remains the larger isolated cost; board cost remains significant. Compare repeated runs because #420/#421 already showed material runner variation.
- The temporal-convergence regression reported relative errors 0.00100766425 at 1x and 0.000201733197 at 2x. Mechanical-only reciprocity/sign and non-negative interface dissipation diagnostics passed. The coupled course/board diagnostics still explicitly say FAILED pending measured residues/full piano validation; the 0.24 J interface-spring check validates only that stored-energy term.
- Output-rate smoke diagnostics covered 44.1/48/96/192/384 kHz in float32 and float64 processor paths. The 384 kHz float32 4,096-sample smoke render took 22.6397 ms; this is not proof of sustained 384 kHz real-time operation or Windows endpoint format negotiation.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49880263535/artifacts/17036884172), 71,560,399 bytes; SHA-256 `88e0a10d8ca2e9d9a1633968363aacbf972052168ebcfc09a0e5c0811c83570e`; expires 2026-12-30.
- Versioned diagnostic prerelease: [candidate-build-424](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-424).
- **Verdict: CI PASS / engineering candidate only.** No acoustic calibration, measured piano soundboard fit, listening approval, or musical-use approval. The benchmark is not a substitute for full physical validation.


Next action: repeat the Windows 1/6/12-note callback/profile runs on the same source, then profile the dominant per-course modal integration region with compiler/vectorization evidence. Preserve FP64 state, all physical terms, the 0.10 cycles/sample ceiling, all modal modes and user-selected polyphony. Do not use component-only benchmark time as a proxy for closed-loop sound quality.

## Latest verification — Windows candidate #425 (2026-12-17)

**CI PASS / NOT APPROVED FOR LISTENING.** Actions [#425](https://github.com/udjd2772/Gameand/actions/runs/49883827665), source `f246ee20ee41e9870bb053eeef9818216d37f4d0`: Windows x64/MSVC Standalone/VST3 build passed, CTest 9/9 passed, diagnostics and versioned prerelease succeeded. Actual JUCE 12-note render 637.818 ms (RTF 0.637818); six-note 456.720 ms (RTF 0.456720). A4 estimate 441.887 Hz, periodicity 0.998831, peak 0.280905, RMS 0.030139. Independent 12-voice 48 kHz profile: course 722.806 ms, board 359.935 ms; component-only timing is not closed-loop callback timing.

Artifact SHA-256: `313e009c5937154612058e636c41d5733f55086ddca4f9955cea25070d6bccb4`. [Windows ZIP](https://github.com/udjd2772/Gameand/actions/runs/49883827665/artifacts/17039669290) · [candidate-build-425](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-425).

Next diagnostic change `46149c349aca7886475ff0b3245b03b54403f52b` profiles the soundboard with 0/1/4/8 requested reciprocal bridge-port zones while retaining 1,083 modes and identical 12-voice forcing. Its Windows result is pending. The aim is to quantify port projection cost before changing its implementation.



## Latest verified run — 2026-12-17 (Actions #428)

- Source: `8cba34f0df52d43a9523d65d740e73a2be6b4fb8`; PR #4 remains open.
- Windows configure and Standalone/VST3 compilation succeeded; CTest invocation passed 9/9.
- The workflow's subsequent dedicated processor-render executable failed its strict 12-note real-time gate: 1,008.63 ms / approximately 1 s audio (RTF 1.00863). Six-note RTF: 0.704961.
- The earlier in-CTest twelve-note measurement was 998.765 ms (RTF 0.998765); the final dedicated gate is authoritative and failed. Treat this as timing variability near the threshold, not a reason to relax the gate.
- Isolated component profile at 48 kHz: 12-course compute 1,146.95 ms and shared board 645.176 ms per 48,000 samples; 8-zone projection 12.9412 microseconds/output sample. These profiles need production-path attribution before optimization.
- Artifact and release steps were skipped. **No build artifact exists for #428; this candidate is FAILED / NOT APPROVED FOR LISTENING.**
- Preserve FP64, modal counts, physical coefficients, temporal accuracy and all user-selectable rate/polyphony options. Next step: instrument production processBlock into course, port projection, board recurrence/radiation and output accumulation timings, then optimize only the measured bottleneck.


## Latest verified run — Windows Actions #430 (2026-12-17)

- Source: `afda0d055f6f71a471dece457e0f1b1dfc142f59` on `physics/soundboard-modal-redesign`; Windows x64/MSVC Standalone/VST3 build succeeded; CTest 9/9 and all standalone diagnostics succeeded.
- Actual JUCE processor: A4 render 290.962 ms (RTF 0.290961); six-note 587.098 ms (RTF 0.587098); twelve-note 829.174 ms (RTF 0.829174). The strict 12-note gate passed on this run; compare with #428 failure and retain repeatability checks.
- Isolated 48 kHz / 48,000-sample profile: 12 voices course 945.799 ms, board 533.372 ms; every tested course reported 3 internal substeps and 32 modes/string. Eight-zone port projection 11.0598 microseconds/output sample; zero-zone baseline 3.95160 microseconds.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49894187378/artifacts/17045301218), 71,560,397 bytes; SHA-256 `d86cc939ef520fb151d4d866f13948a41a456e3768ca9cc0ef311c2f50995ee0`.
- **Verdict: CI PASS / 12-note timing PASS in this run / NOT APPROVED FOR LISTENING.** Provisional radiation pressure is not calibrated SPL; global discrete-time energy conservation and measured piano-board calibration remain open.
- Next: repeat callback measurements and instrument the production path into course integration, board modal recurrence/radiation, port projection and output accumulation. Preserve FP64 and all physical resolution.


## Energy-ledger correction — 2026-12-17

Source commit `e1b9041bd3c2f83ab5c02cc87fbdcf15e68b5efd` corrects `CoupledPianoCourse::storedEnergyJoules()`: elastic hammer-felt compression potential is now counted when hereditary hysteresis is disabled (`feltHysteresisRatio=0`). The prior conditional omitted this recoverable energy despite the active nonlinear elastic contact force. This is an accounting/diagnostic correction only; it does not change rendered audio or the physical state evolution. The existing lossless energy-range regression now exercises the complete default felt potential. Windows Actions, CTest and the updated energy result are pending. Preserve the test threshold; a failure must be investigated, not waived. Full production course/soundboard energy conservation and listening approval remain open.


## Latest build failure and correction — 2026-12-17

Windows Actions [#433](https://github.com/udjd2772/Gameand/actions/runs/49896982534) failed during MSVC compilation: C2181 at `CoupledPianoCourse.cpp:596`, caused by the obsolete `else if` fallback left behind after making the felt potential unconditional. The branch duplicated the elastic term and was removed in source commit `ceb41fc41e6c4914c5f3ecca26949ec64cebdb46`. #433 ran no tests and produced no artifact. The corrected commit must pass a new Windows build and the energy regression before any physics claim is made.

## 2026-12-17 — latest verified validation and pending projection experiment

- Windows Actions #437 (`49897972501`), source `ceb41fc41e6c4914c5f3ecca26949ec64cebdb46`: Standalone/VST3 compilation passed; CTest 8/9. The only failure was the strict 12-note real-time gate at 1,005.87 ms / RTF 1.00587. No artifact or release was produced.
- Windows PR Actions #439 (`49898021933`), same engine source at docs-only head `9b8857e0314602670c09da176bdb2c33e816609b`: build passed, CTest 9/9, 12-note RTF 0.826915 (repeat 0.826639). This is a diagnostic build only, not listening-approved. [Artifact](https://github.com/udjd2772/Gameand/actions/runs/49898021933/artifacts/17046821471), 71,560,318 bytes, SHA-256 `0c5575880c6f6789b94582635dec09bb9eb32b84ff1803d38ae21bcfd80ecdd6`; [release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-439).
- The runner timing spread means one 12-note pass cannot be treated as a stable performance guarantee. No quality reduction or FP32 internal processing is allowed.
- Source experiment `4b58a9b5c5f2090539b49753d7ea1d7a900f3086` unrolls the all-mode bridge-port displacement/velocity reductions into four FP64 accumulators. All 1,083 modes remain active; coefficients and physical state evolution are unchanged apart from floating-point summation order. Windows Actions #440/#441 are pending; do not claim a performance improvement until results are measured.
- Continue to preserve 3 substeps, 32 modes/string, 1,083 board modes, FP64 internal state and all requested sample-rate/polyphony choices. No listening approval or acoustic calibration is claimed.


## Latest verified Windows runs — #440 / #443 — 2026-12-17

**CI PASS / NOT APPROVED FOR LISTENING.** The four-lane FP64 port-projection experiment at source `4b58a9b5c5f2090539b49753d7ea1d7a900f3086` built Standalone/VST3 on Windows x64/MSVC and passed CTest 9/9 in both [#440](https://github.com/udjd2772/Gameand/actions/runs/49899996599) and [#443](https://github.com/udjd2772/Gameand/actions/runs/49900281716). #441 was cancelled during configure.

At 12 voices / 48 kHz / 48,000 samples, #440 measured course 950.710 ms, board 430.505 ms, and 8-zone projection 8.87518 µs/output sample; #443 measured 998.071 ms, 444.802 ms, and 9.40485 µs/output sample. Against #439's 11.2128 µs, both later measurements are lower, but the difference between #440 and #443 shows runner variation. Treat the four-lane reduction as a promising experiment, not a fully isolated or repeatably proven 20.8% speedup. All 1,083 board modes and FP64 state remain intact.

#443 artifact: [Windows ZIP](https://github.com/udjd2772/Gameand/actions/runs/49900281716/artifacts/17045109469), SHA-256 `0944aefcfcad8290e545de85fdcca569e4b0c99ab686ea49f5281d69564e2389`; [candidate-build-443](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-443). #440 artifact: [Windows ZIP](https://github.com/udjd2772/Gameand/actions/runs/49899996599/artifacts/17046263970), SHA-256 `60d639df7ace40d5b3d73db5e6b1d49bcb29da956aefaa03e795703776c8acf0`.

Next: repeat same-source profile runs, compare zone-count slopes, validate numerical reduction error, and inspect generated code. Do not lower FP64, modal resolution, or physical accuracy. No acoustic calibration, global coupled energy proof, or user listening approval exists.


## Pending numerical regression — Windows Actions #447

Test-only commit `4be9af587c9b7e70ddb20a7bac867c9c1425aa68` upgrades the independent full-modal bridge-port displacement reference sum to Neumaier-compensated FP64. This checks the production four-lane FP64 reduction against a independently compensated reference without changing physical state or audio. [Actions #447](https://github.com/udjd2772/Gameand/actions/runs/49902875685) has completed configure and is building Standalone/VST3; tests and diagnostics are pending. Documentation-policy check #201 passed. No outcome is claimed yet.


### Windows test validation scheduling update

PR run #447 was cancelled during build by a newer branch update; it ran no tests. The push-triggered run [#446](https://github.com/udjd2772/Gameand/actions/runs/49902865314) checks the same test commit `4be9af587c9b7e70ddb20a7bac867c9c1425aa68` and remains in progress at Standalone/VST3 compilation. The long-double reference regression remains unverified until #446 completes.


### Reference summation correction — Windows/MSVC

MSVC long double has the same precision as double; the initial extended-precision reference assumption was incorrect for this Windows-only project. Test commit `eb4b7296af523a33e593da2d92e34d7eb5b7447a` now uses an independent Neumaier-compensated FP64 sum. The previous #446 run targets the superseded test version; the compensated-reference test still requires its own Windows build and CTest result.


The compensated full-bank impulse regression checks both bridge displacement and velocity against independent reference values (test commit `cc33c7c4a58e3bb1cb979376888b103f622ab556`). It passed Windows/MSVC CTest 9/9 in run #455.


## Latest Windows test evidence — #455 and #457

The Neumaier-compensated full-modal bridge displacement and velocity reference checks are now validated: [Windows Actions #455](https://github.com/udjd2772/Gameand/actions/runs/49903723915) built Standalone/VST3 and passed CTest 9/9 on source/test commit `cc33c7c4a58e3bb1cb979376888b103f622ab556`. Actual JUCE 12-note RTF was 0.6071, six-note 0.4410; A4 441.887 Hz, periodicity 0.998831. [Artifact](https://github.com/udjd2772/Gameand/actions/runs/49903723915/artifacts/17050255318), SHA-256 `1da69e404826d5afebf05292f3e4540b1829bc748025a1153d554a8588788c17`.

Identical source/test was repeated in PR [#457](https://github.com/udjd2772/Gameand/actions/runs/49903781658), which also passed CTest 9/9 and produced [candidate-build-457](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-457). Its 12-note RTF was 0.9218 (repeat 0.9250), while #455 was 0.6071. Isolated 8-zone projection was 7.42383 µs/sample in #455 and 10.5041 µs/sample in #457. This large variance on identical source means hosted-runner measurements are noisy; the four-lane optimization's performance benefit is not yet proven. Numerical tests pass; performance conclusion is open.

Neither candidate is listening-approved. Coupled interface energy conservation, measured modal/acoustic calibration, and user listening acceptance remain open. Keep FP64 and all 1,083 board modes.


## Projection benchmark repeatability work

Because identical-source #455/#457 profiles differed substantially, the old one-shot measurement is being replaced by three warmed trials per zone count, with rotated execution order and median/min/max output. Each trial has a 4,096-sample warm-up followed by 48,000 timed samples on the full 1,083-mode board. This is test-harness-only; no engine state or physical precision is changed. Corrected benchmark source commit `e57a74b548fa06be9598c2aef7cdecdeb506bae0` is under Windows Actions #462. Results pending.


## Production coupling audit — 2026-12-17

A source-level audit at branch head `10ae94a9735d936bb7dfe1be4787e5996c3493c4` confirms that the active MIDI path is reciprocal in force routing but remains a sample-held, staggered course/soundboard coupling. Each course consumes the previous board sample for all internal substeps; the shared board advances only after all active courses have advanced. The course-local energy ledger does not include the shared board modal energy or a complete discrete interface-work balance. Therefore global coupled energy conservation is not established. See [PRODUCTION_COUPLING_AUDIT_2026-12-17.md](PRODUCTION_COUPLING_AUDIT_2026-12-17.md).

The corrected warmed/repeated projection benchmark is under Windows Actions #462 (push) and #464 (PR); at the last poll both were still in progress and GitHub had not exposed job logs. No benchmark outcome is claimed. Latest docs-policy runs #239/#240 passed; these validate documentation policy only, not the Windows build or physics.

Next gate: add a full production-interface energy/work ledger and substep-convergence tests before selecting a simultaneous passive mobility or monolithic coupling solver. Preserve FP64 and all active board modes. No candidate is approved for listening or musical use.


## Corrected benchmark and latest Windows candidate — #462 / #467

The corrected warmed/repeated projection benchmark commit `e57a74b548fa06be9598c2aef7cdecdeb506bae0` completed Windows x64/MSVC in [Actions #462](https://github.com/udjd2772/Gameand/actions/runs/49906577111): Standalone/VST3 build succeeded and CTest passed 9/9. Three warmed trials per zone count reported 8-zone median 9.69051 µs/output sample (min 9.68954, max 9.72360); 4-zone 6.92258; 1-zone 4.85305; 0-zone 4.15371. Full 1,083-mode bank retained. The #462 ZIP is [here](https://github.com/udjd2772/Gameand/actions/runs/49906577111/artifacts/17048443192), 71,562,559 bytes, SHA-256 `8787987eb7d42e23e53ab910bddf01c62350cf21b8e14d867ccd298d945f5e55`.

Latest audit/documentation source commit `72b5baad26b83143b1712a78dddbb0873170a734` passed Windows x64/MSVC in [Actions #467](https://github.com/udjd2772/Gameand/actions/runs/49907531473): Standalone/VST3 build and CTest 9/9. Twelve-note JUCE RTF 0.763513 (repeat 0.762220); six-note RTF 0.5464; A4 estimate 441.887 Hz, periodicity 0.998831. Repeated projection medians: 8-zone 8.90733 µs/sample (min 8.884, max 8.969); 4-zone 6.57468; 1-zone 4.58412; 0-zone 3.95258. These two runs are different hosted-runner allocations and still do not constitute a controlled baseline-versus-four-lane A/B. The optimization's speedup remains unproven.

#467 artifact: [Windows ZIP](https://github.com/udjd2772/Gameand/actions/runs/49907531473/artifacts/17050627806), 71,562,379 bytes, SHA-256 `c95c1b2b02bcfac19e7584b928a84de0b53c83e5a9613795877117d36a1343d7`; [candidate-build-467](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-467). #467's physics logs still explicitly label coupled-course, bridge and acoustic validation as failed/pending final acceptance. Its 1.5 m pressure result remains provisional and is not calibrated SPL. Neither candidate is listening-approved.

The older #462/#464 pending status is superseded by #462's completed PASS and #464's cancellation. #465 was cancelled by a newer branch update; #467 is the successful Windows validation for the audit commit. Documentation-policy checks #243 and #248 passed.

Next gate remains a measured full production-interface energy/work ledger and a passive/simultaneous coupling redesign based on its residual. Preserve FP64 and all active board modes.


## Full soundboard modal-energy diagnostic added — 2026-12-17

Source/test commits `efa0bc21c34098f869dac0c7ec67f719e57df431`, `3f1cf2ebdd3a08b6ed4ed2262ed4f54e673a73cb`, and `23c7719ffdccfb2394b64939fd7ad3b02e320588` add `Soundboard::modalEnergyDiagnosticJoules()`. It traverses the complete active modal bank in FP64 and reports the mechanical proxy Σ[0.5 m v² + 0.5 m ω² q²], with velocity estimated from the recurrence's backward difference. Tests verify zero energy after prepare/reset, positive finite energy after force excitation, and zero after reset.

This is deliberately named and documented as a diagnostic proxy, not an exact invariant of the damped second-order recurrence. It does not yet include a discrete recurrence-consistent energy correction, radiation/damping work, or the course/board interface work. It is an enabling measurement API, not a claim that the coupled system now conserves energy. It does not modify audio rendering, recurrence coefficients, FP64 precision, or the 1,083-mode bank. Windows x64/MSVC validation is pending.


## Current coupling change — 2026-12-17

Latest source/test head: `d8f91984d315633fbbf2fb3df41b62b575373cf4`. The course now computes the shared-board reaction as the trapezoidal time-average across all internal course substeps in each output sample. The production processor sends this sample-average force to the once-per-sample soundboard instead of using only the last substep's instantaneous reaction. A regression exercises the external board port and checks that the averaged reaction is finite and positive.

**Windows validation pending:** [Actions #477](https://github.com/udjd2772/Gameand/actions/runs/49911307246). Runs #474/#475 were cancelled by later commits; they are not source/test failures. The latest completed Windows build before this change is #473: [Actions #473](https://github.com/udjd2772/Gameand/actions/runs/49909671489), CTest 9/9, artifact [ZIP](https://github.com/udjd2772/Gameand/actions/runs/49909671489/artifacts/17052185699), release [candidate-build-473](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-473). #473 does not validate the new force-average code.

This improves temporal force integration but does not resolve the sample-held board port or establish global energy conservation. FP64 state/audio calculations and all 1,083 board modes are retained. The model remains uncalibrated and no build is approved for listening or musical use.


## Windows regression follow-up — 2026-12-17

Actions [#477](https://github.com/udjd2772/Gameand/actions/runs/49911307246) compiled the new production source but CTest failed **1/9**. The failing assertion was the new external-board reaction regression. Investigation found its fixture configured the external board port before calling `strike()`; `strike()` resets the course and clears that port. The fixture now strikes first and sets the port afterward in commit `6f21169cc20266bfe673a0250bb05fe98e78c456`. This is a test setup correction, not a relaxation of the expected reaction. Corrected Windows validation is pending.

The same #477 run measured a 12-note JUCE render RTF of 0.94029 and board profile cost 10.57 µs/output sample at twelve voices. These are diagnostic numbers on that runner; no controlled baseline or optimization claim is made. FP64 and all 1,083 board modes remain unchanged. No current build is approved for listening.


## Latest Windows verification — Actions #483 — 2026-12-17

The corrected branch head `d0113906613b08fa12c049e88b70cefeede930b9` passed Windows x64/MSVC in [Actions #483](https://github.com/udjd2772/Gameand/actions/runs/49913050134): Standalone/VST3 build, physics unit tests, shared-hammer coupled-course diagnostics, isolated moving-bridge diagnostics, deterministic A4 contact/bridge diagnostics, and actual JUCE processor MIDI-render diagnostics all passed. Artifact upload and PR diagnostic release publication also succeeded. Documentation policy [#280](https://github.com/udjd2772/Gameand/actions/runs/49913050514) passed.

Artifact [Gameand-Windows-x64](https://api.github.com/repos/udjd2772/Gameand/actions/artifacts/17051739004), ID `17051739004`, digest `sha256:d5ab03a50dd2e1cb33e916aba822968e36fd2aec71a72b095a8b0372e8f08941`. Release [candidate-build-483](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-483), ZIP digest `sha256:2c77d7383295c0dad4f2fb8b0758c9efde2275059fc7f9f6b5d7a38e86ece3f3`.

**Classification: Windows build/test PASS; NOT APPROVED FOR LISTENING OR MUSICAL USE.** This closes the Windows validation gap for the sample-averaged external bridge reaction and corrected regression fixture, but not the production coupling audit. The soundboard port remains sample-held and the course/board energy-work balance is not globally proven. Next: implement a recurrence-consistent global energy/work ledger and substep/sample-rate convergence tests, then select a passive synchronized coupling method from measured residuals. Preserve FP64, all 1,083 board modes, temporal accuracy, and user quality options.

Detailed record: [WINDOWS_VALIDATION_2026-12-17_483.md](WINDOWS_VALIDATION_2026-12-17_483.md).


## Shared-board energy-ledger design audit — 2026-12-17

Source inspection confirms the external shared-board port is still sample-held: course internal substeps read a fixed board state, then the board advances once per output sample after course force accumulation. The course's external-port energy getter and the board's backward-difference modal-energy proxy are not compatible components of a proven global discrete-time invariant. Existing interface dashpot loss remains a local non-negative diagnostic only.

Added [SHARED_BOARD_PORT_ENERGY_LEDGER_DESIGN_2026-12-17.md](SHARED_BOARD_PORT_ENERGY_LEDGER_DESIGN_2026-12-17.md) specifying the reciprocal port sign convention, complete work/energy terms, solver alternatives, and regression matrix. This is a design/documentation commit only; no engine source, precision, mode count, or integration behavior changed. The next implementation must first establish an exact discrete energy/work identity for each isolated integrator and then validate a synchronized single-course/board reference before any production solver replacement.

Actions #486 passed on docs head `0d937360e08467c4f9c4abdc55810be4d5a012c1`; it revalidated the unchanged source already covered by #483. Documentation policy #288 passed. **Current classification remains Windows CI PASS for the prior source; energy ledger/synchronized coupling NOT IMPLEMENTED; NOT APPROVED FOR LISTENING OR MUSICAL USE.**


## Recurrence-consistent soundboard modal storage diagnostic — 2026-12-17

Added `Soundboard::modalDiscreteStorageDiagnosticJoules()`, which computes a positive quadratic storage from each mode's actual damped second-order recurrence coefficients and the current/previous FP64 states. In unforced free decay, the per-mode storage contracts by the recurrence radius squared each sample. The existing backward-difference diagnostic is retained unchanged.

A new regression excites the full soundboard, verifies positive finite recurrence storage, checks strict decay over 128 unforced samples, and checks reset to zero. All 1,083 modes and the existing recurrence/audio path are unchanged. The new diagnostic does not yet count force input work, damping/radiation work, or course/board interface work; it is not a global energy ledger or acoustic calibration.

Code commits: `42939f1`, `911f6e2`, `b5df756`. Final Windows validation is queued as [Actions #494](https://github.com/udjd2772/Gameand/actions/runs/49919250405). Earlier intermediate run #493 is not validation of the final test commit. **Status: implementation committed; Windows test pending; global energy balance and listening acceptance remain open.**

## Latest Windows verification — Actions #507 — 2026-12-17

Source head `ba969afa450aaf6bde2c1897bf033aa329638257` passed [Windows x64/MSVC Actions #507](https://github.com/udjd2772/Gameand/actions/runs/49923255200): Standalone/VST3 build, CTest **9/9**, coupled-course/moving-bridge/A4/MIDI diagnostics, and artifact upload. The previous all-mode per-sample ledger overhead had caused a six-note render regression (~1.032 s render time for 1.000 s audio). The ledger is now disabled by default and enabled only in its dedicated regression. No FP64 precision or 1,083-mode reduction was made.

Measured on this hosted runner: six-note JUCE render RTF 0.442788, twelve-note RTF 0.607959; 12-voice course+board isolated profile sum 1,092.72 ms per 48,000-sample second; 8-zone soundboard projection median 7.79696 µs/output sample. These are diagnostic measurements and vary with runner load.

Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49923255200/artifacts/17056007777), 71,564,550 bytes, SHA-256 `916325a6a01e0f974238b76dddd6727018e4704092b6c46dd0b9fefadfe11761`; expires 2026-12-30.

**Classification: Windows build/test PASS; NOT APPROVED FOR LISTENING OR MUSICAL USE.** The test executables explicitly label coupled-course energy conservation, damped physical calibration, two-way bridge/soundboard validation, moving-bridge full-piano validation, and final JUCE MIDI-render acceptance as failed/pending. CTest success means the diagnostic fixtures ran successfully, not that those physical acceptance gates passed. Next: implement and measure a synchronized/passive course-board port reference and close the discrete work balance before claiming physical passivity. Keep FP64, all 1,083 board modes, and user-selected quality settings.


## Latest Windows verification — Actions #519 — 2026-12-17

Source head `822d9f6d74b8d4b406e8d1e1966e6825f365aa34` passed Windows x64/MSVC Standalone/VST3 build and CTest **9/9** in [Actions #519](https://github.com/udjd2772/Gameand/actions/runs/49932688346). The new two-zone superposition regression passed for pressure and both bridge-port displacement/velocity responses.

The sparse pending-force mask limits modal force accumulation to zones that actually received a load, while retaining all **1,083** board modes and FP64 state/coefficients. No precision or modal-count reduction was made.

Hosted-runner performance: 12-note JUCE RTF **0.976561** (repeat 0.980302), six-note RTF 0.665066 (repeat 0.657916); 12-voice isolated course+board profile 1,806.59 ms per 48,000-sample second. Eight-zone projection median 13.1565 µs/output sample. Twelve-note processing is narrowly below real time in this run, not robustly demonstrated across hardware or loads; maintain the <1.0 target and improve headroom rather than relaxing the criterion.

Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49932688346/artifacts/17060608349), ID `17060608349`, 71,565,402 bytes, SHA-256 `a44539fb7e6e4dc48466182a5c14f54d7e10f7237d069ec3de44245f0929b3b4`.

**Classification: Windows build/test PASS; multi-zone superposition PASS; 12-note real-time diagnostic narrowly PASS on this hosted runner; NOT APPROVED FOR LISTENING OR MUSICAL USE.** Coupled-course energy conservation, damped physical calibration, two-way bridge/soundboard measured calibration, moving-bridge full-piano validation, and final JUCE MIDI acceptance remain open. Diagnostic exit success is not acoustic acceptance.


## Latest Windows verification — Actions #535 — 2026-12-17

Source head `ea7a361b9e3809853e29062062349ff2dc596ba0` passed Windows x64/MSVC Standalone/VST3 build and CTest **9/9** in [Actions #535](https://github.com/udjd2772/Gameand/actions/runs/49936976186). The explicit `std::uint8_t` conversion removes the prior MSVC C4244 narrowing warning without changing the bridge-port mask or numerical algorithm.

Measured hosted-runner JUCE render: 6-note RTF **0.494330** (repeat 0.493934), 12-note RTF **0.714926** (repeat 0.718395). Port projection cost for 0/1/4/8 requested zones: 5.64755/5.96805/6.91261/8.13379 µs per output sample. All **1,083** board modes and FP64 modal state remain intact. These are CI measurements, not hardware guarantees.

Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49936976186/artifacts/17064140764), ID `17064140764`, 71,565,089 bytes, SHA-256 `4be62cb388d5701a94fce6756e7423894d13223191812bd2f037c58b5a32124b`, expires 2026-12-31.

**Classification: Windows build/test PASS; warning cleanup PASS; NOT APPROVED FOR LISTENING OR MUSICAL USE.** Coupled-course energy conservation, damped physical calibration, two-way bridge/soundboard measured calibration, moving-bridge full-piano validation, and final JUCE MIDI acceptance remain open. Diagnostic exit success is not acoustic acceptance.


## Discrete bridge-port work diagnostics — 2026-12-17

Added allocation-free per-output-sample signed work accumulators to the coupled course: work on the course side, work on the soundboard side, and relative-port work, all integrated at the existing FP64 internal substep endpoints. The regression checks the sign/quadrature identity `W_course + W_board + W_relative = 0` with a scale-aware tolerance. This is an algebraic interface identity only; it does not establish global course/board energy conservation or calibrated acoustics.

Implementation commits: `62edc45` (read-only API), `ca7f7ce` (work accumulation), `7da6cf9` (regression), and `b6b8c3e` (initial midpoint-state quadrature correction), `f9ed202` (retain both evaluated bridge velocities in the trapezoidal integral). Detailed sign convention and limitations: [DISCRETE_BRIDGE_PORT_WORK_DIAGNOSTICS_2026-12-17.md](DISCRETE_BRIDGE_PORT_WORK_DIAGNOSTICS_2026-12-17.md).

Windows x64/MSVC validation is pending in [Actions #554](https://github.com/udjd2772/Gameand/actions/runs/49946649943); documentation policy is pending in [run #381](https://github.com/udjd2772/Gameand/actions/runs/49946649887). No result is claimed yet. Preserve FP64 and all 1,083 soundboard modes. The change is not listening-approved.

The interface-work regression now drives a nonzero external board-port velocity and requires nonzero board-side work, so the sign identity exercises both sides of the port rather than a stationary-board special case. Test commit: `35256e8`. Its Windows build is pending; the previous run was superseded by this test update.


## Synchronized course/board reference regression — 2026-12-17

- Added a lossless reference test in which one stiff-string piano course and two soundboard modal coordinates advance together on the same internal substep grid. This is intentionally distinct from the production shared-board sample-held port.
- The regression measures the combined course + board + bridge-contact-spring stored-energy envelope after hammer separation at 1x, 2x and 4x integration refinement. It rejects non-finite/non-positive energy and requires the 4x envelope to improve materially against 1x.
- This is a numerical convergence gate for the reduced synchronized reference model, not a proof of exact discrete energy conservation, not a validation of the 1,083-mode production board, and not acoustic calibration.
- Windows x64/MSVC Actions #560 passed Standalone/VST3 build, physics unit tests, all listed diagnostic steps and artifact upload for source/test head `35256e8c37aee58dc2d566e21d8bb04c07f4dd7b`. Documentation policy #391 passed.
- Next: use this regression to establish a stable reference baseline, then instrument the production shared-board recurrence's own discrete storage and input-work increment before attempting a synchronized multi-course solver. Do not claim listening approval.


## Three-zone soundboard recurrence ledger regression — 2026-12-17

- Added a 48 kHz, 8,192-sample regression that simultaneously forces three spatially separated bridge zones with distinct deterministic excitation frequencies.
- The complete 1,083-mode board remains active. The opt-in discrete recurrence ledger measures its recurrence-consistent modal storage, net discrete input work and homogeneous recurrence dissipation.
- Acceptance checks the signed balance `storage - input + dissipation = 0` with a scale-aware FP64 tolerance. This tests the board recurrence under multi-zone forcing; it does not certify course-to-board interface work or the production staggered coupling.
- Prior source/test head `f8206aedebf808864bfb2830f52fc12ccd40094f` passed Windows x64/MSVC Actions #564 and PR validation #565, including physics tests, diagnostics and the Windows artifact upload. Documentation policy #399/#400 passed.
- Keep the synchronized single-course/board reference as a separate gate. Next, connect the course port's force impulse to the board's discrete forcing map and measure the full co-simulation residual without replacing the board's exact recurrence ledger with continuous-time F·v estimates.


## Production partitioned course/board work-residual probe — 2026-12-17

- Inspected source/PluginProcessor.cpp: each active course reads the shared board's last projected displacement/velocity, advances through its internal substeps, submits its sample-average contact force, and the shared board advances once after all courses. This confirms the production port is staggered/sample-held, not a synchronized shared-state solve.
- Added a deterministic 4,096-sample probe for one external-port course and the complete soundboard. It accumulates the course-side substep-integrated board-port work and independently reads the board's exact discrete recurrence input-work ledger after each board update.
- The probe repeats at 1x/2x/4x course integration oversampling and reports both work values and their difference. It checks finiteness only; it intentionally does not call a small residual a pass or impose a physically unjustified tolerance. The gap is the measured partitioned-coupling residual to be reduced by a power-consistent synchronized reference.
- This is the first test that places the actual processor-style force routing and the soundboard's exact recurrence work accounting in one fixture. It does not yet close the global course+board energy balance, account for every course dissipation term, or validate calibrated piano acoustics.
- Test commit: 5ca84e309f5b6aecec35f56dc53d0384b8485f9c. Windows x64/MSVC verification is pending in Actions #567 (run status must be checked before classifying the result).
- Keep FP64 throughout, retain all 1,083 soundboard modes, and do not introduce artificial damping or reduce modal/temporal quality to make the residual appear smaller.


## Partitioned-port probe compile correction — 2026-12-17

- The first Windows attempt for the new port-work probe (#568) built the standalone/VST3 targets but failed while compiling the physics test source. MSVC identified a literal escaped newline after the first include directive and over-escaped newline sequences in the newly added diagnostic strings; the resulting parser errors were cascading errors from those source-format defects, not failures in the piano model.
- Corrected the include separation and C++ string escapes, then added the direct standard-library array include used by the probe's fixed-size result records.
- Correction commits: c2975c5 (newline escapes) and a1194e6 (explicit array include). The first failed attempt produced no test result and no artifact; it is not counted as a successful build.
- The corrected source is being rebuilt on Windows x64/MSVC. Do not infer test success until the new run completes physics unit tests and all diagnostic steps.


## Spatial bridge-zone discrete input-work ledger — 2026-12-17

- Added an opt-in per-zone decomposition of the soundboard's exact discrete recurrence input-work ledger. For each mode, the recurrence input increment is partitioned as `W_z = scale * (u_z * phaseTerm + u_z * u_total)`; summing all zones reproduces the existing aggregate recurrence work exactly, including simultaneous-zone cross terms.
- Exposed `modalDiscreteInputWorkAtBridgeZoneDiagnosticJoules(zone)`; all eight counters are cleared on ledger toggle/reset. The production modal recurrence, FP64 precision, 1,083 active modes, and force path are unchanged.
- Added a deterministic 8,192-sample, three-zone regression verifying finite/nonzero driven-zone contributions, aggregate-versus-zone-sum closure at scale-aware FP64 tolerance, and reset behavior.
- Important interpretation correction: the #578 partitioned-port probe compared course-side substep-integrated continuous-time port work with the board's exact discrete recurrence input work. Those are not identical discrete-time work definitions. Their difference is a useful diagnostic gap, but it is not by itself proof of a physical conservation defect. A power-conjugate discrete interface mapping is still needed before making a conservation claim.
- Detailed derivation and limitations: `docs/SPATIAL_BRIDGE_ZONE_DISCRETE_WORK_LEDGER_2026-12-17.md`.
- Baseline verification immediately before this change: Windows x64/MSVC Actions #578 passed build, physics tests, coupled-course diagnostics, moving-bridge diagnostics, deterministic A4 diagnostics, actual JUCE MIDI render diagnostics, and artifact upload. Processor diagnostic: A4 estimate 441.785 Hz; 12-note real-time factor 0.867083. These do not constitute acoustic approval.
- New source/test commits after that baseline require a fresh Windows x64/MSVC run; do not count this feature as verified until its zone-ledger regression passes.

- Follow-up lifecycle review found that `prepare()` resets the aggregate ledger but originally did not clear the newly added per-zone array. Added the matching reset and a re-prepare regression; this is included before the current Windows verification and avoids stale counters across sample-rate/reinitialization changes.


## Discrete power-conjugate bridge-port diagnostic — 2026-12-17

- Added an exact per-output-sample discrete-gradient velocity for each loaded bridge zone: \(v_{z,d}=W_z/(F_z\Delta t)\), where \(W_z\) is that zone's exact recurrence input work and \(F_z\) is the sample-held force. This is not instantaneous physical bridge velocity.
- The identity \(\sum_z F_zv_{z,d}\Delta t=\sum_z W_z\) is tested under simultaneous three-zone forcing, including unloaded-zone and invalid-index behavior.
- The diagnostic uses the existing opt-in ledger; it does not alter the audio path, force routing, FP64 precision, or the complete 1,083-mode bank.
- This provides a board-side discrete power-conjugate pair, not a completed synchronized course/board solver or a proof of global conservation. Acoustic acceptance remains open.
- Detailed derivation and limitations: docs/DISCRETE_POWER_CONJUGATE_BRIDGE_PORT_2026-12-17.md.


## Efficient discrete bridge-port regression — 2026-12-17

- Replaced the 8,192-sample, three-fixed-zone algebraic ledger regression with a 256-sample deterministic sweep over all eight zones (32x fewer full modal recurrence updates).
- The shorter sweep now checks every sample and every zone: per-zone force/velocity/work reconstruction, aggregate sample identity, rotating unloaded-zone behavior, all-zone participation, cumulative zone-vs-aggregate work, full-bank storage/input/dissipation closure, and prepare-time clearing of cumulative and last-sample diagnostics.
- All 1,083 FP64 modes remain active. This is a test-runtime reduction only; no production precision, modal count, damping, or audio path was reduced.
- This validates the board-side discrete port algebra, not global course/board conservation or acoustic acceptance.
- Detailed test design: docs/EFFICIENT_DISCRETE_PORT_TEST_STRATEGY_2026-12-17.md.


## Windows test execution efficiency — 2026-12-17

- Removed four duplicate direct test-executable invocations from the Windows workflow. Those same executables already run inside verbose CTest, so the separate invocations repeated the coupled-course, moving-bridge, MIDI integration, and processor render tests without adding coverage.
- Windows CI now runs the registered CTest suite once with bounded `--parallel 2`; verbose output retains diagnostic measurements. No registered test or acceptance threshold was removed.
- Workflow change: 9344e3657b257e0a1a7119cfcc65538101b43dc7. Fresh Windows validation is required.
