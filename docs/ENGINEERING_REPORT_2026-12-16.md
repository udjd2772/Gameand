# Engineering retrospective and current validation report — 2026-12-16

## Executive verdict

**Project acceptance: FAILED / NOT ACCEPTED FOR LISTENING.** The Windows runner successfully built and tested the current source, and the latest 12-voice timing gate is now below real time. Neither result proves that the output sounds like a convincing acoustic piano. No listening acceptance has been recorded.

- Repository: https://github.com/udjd2772/Gameand
- Active PR: [#4 — orthotropic soundboard modal-bank redesign](https://github.com/udjd2772/Gameand/pull/4)
- Branch: `physics/soundboard-modal-redesign`
- Source revision covered by the latest verified Windows run: `bc66ed6e6726455dc8a7abf625a68c169c6cdd3e`
- Latest Windows run: [#271 / run 49701838913](https://github.com/udjd2772/Gameand/actions/runs/49701838913)
- Artifact: [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49701838913/artifacts/16955173724), 71,077,901 bytes, retention 14 days.
- No versioned release was published by run #271; the release steps were skipped for this PR diagnostic run.

This report supersedes older status snapshots where they describe the active engine as six voices, a 12-mode board, an isolated course, or an uncompiled source revision. Those statements remain historically correct for their recorded dates/revisions, but they are not the current source state.

## 1. Development chronology and retrospective

### Phase A — rejection of the first physical-string prototype

The initial active chain used a 48-mode analytic/stiff-string model and a small, provisional soundboard representation. The user's listening reports repeatedly identified extremely weak output, ticking/striking-like sounds, electronic noise, and an FM-like impression rather than a recognizable piano. These are the controlling acoustic outcomes; the earlier CI passes did not overturn them.

The source and test audits found that pitch/periodicity/nonzero-output tests were too weak to establish instrument quality. The development policy was therefore reset: no gain-only, EQ-only, artificial-harmonic, or arbitrary-resonator patch may be described as a physical-model improvement. Physical parameters, force transfer, energy, spectra, decay, radiation, and measured reference comparison must be evaluated separately.

### Phase B — scale, hammer, and bridge research

- An 88-note Estonia-Minion scale table was introduced as a provisional physical scale source. An independent calculation using speaking length, per-string tension, linear density, and a steel-core bending approximation gave 0.554% RMS relative frequency error and 1.318% worst error across the published frequency column. This is a scale-consistency result, not a complete piano calibration; wound-string composite stiffness remains simplified.
- The hammer/felt law evolved from a compression-only approximation toward a rate-dependent unilateral contact approximation. The production relaxation value remains provisional and is not a fitted felt-memory model.
- A passive string/bridge mechanics foundation and then moving-bridge/coupled-course prototypes were introduced. Lossless energy, damped energy, and time-step convergence checks were added. These tests verify numerical properties of their fixtures, not measured piano bridge parameters.
- Literature review covered Chaigne & Askenfelt's hammer/string work, Stulov's felt models, Chabassier/Chaigne/Joly coupled-piano modelling, Pianolib (studied as a GPLv3 research reference, not copied as a dependency), measured bridge-admittance extraction, and soundboard/radiation measurement literature. The bibliography and provenance are maintained in `RESEARCH.md`, `REALTIME_MODAL_ENGINE_RESEARCH.md`, `SOUNDBOARD_MEASUREMENT_AUDIT.md`, and `RESEARCH_AUDIT_2026-12-16.md`.

### Phase C — replacement of the low-order board model

The former 12-mode isotropic/rectangular soundboard was replaced by a 1,083-mode clamped orthotropic Ritz plate approximation. The implementation work included:

- Orthotropic bending stiffness and areal mass priors, with explicit disclosure that these describe a generic large-grand starting model, not a fitted named piano.
- A consistent clamped beam/Ritz basis for frequency, mode shape, mobility and radiation.
- Exact clamped-beam roots and zero-displacement/zero-slope boundary regressions.
- Sample-rate/Nyquist-aware active mode count, sorting and high-order mode coverage checks.
- Eight spatial bridge-drive zones and a shared modal state.
- Complex baffled-front-face Rayleigh radiation transfer to a declared reference microphone position. An earlier arbitrary rear-face delayed negative source was removed; the complex transfer is independently checked.
- Adaptive radiation quadrature based on both structural shape and outgoing acoustic phase resolution.
- Damping priors informed by Suzuki (1986), with explicit recognition that the measured Model L board includes rim/brace conditions not represented by this generic plate.

The board still lacks measured modal residues/shapes for a named piano, explicit ribs/waveguide transition, crown/residual-stress and bridge heterogeneity, complete case/lid diffraction, rear-hemisphere radiation, and room acoustics. The 1,083-mode count and a plausible mean mobility do not prove correct piano timbre.

### Phase D — actual production MIDI course integration

The production processor was changed from separate per-string objects toward one `CoupledPianoCourse` per played key:

- 12 voice slots, one shared hammer state per note, and 1/2/3 modal strings according to the scale row.
- One course-level bridge coordinate and a net course bridge-drive force.
- MIDI note-on prepares and strikes the course; note-off applies a simplified release damping proxy and a retirement timer.
- The course bridge load is routed to one shared spatial soundboard bank.
- Rate-dependent nonlinear felt contact is present as a reduced approximation.

This is a significant change to the active processor path, but it remains an incomplete physical piano. The bridge mass/resonance/loss values are provisional; the soundboard is driven one-way in the production route and does not feed its mobility back into the course bridge; per-note bridge coordinates are not one continuous global bridge. Unison detuning is currently zero, note-off damping is not a physical damper, and pedals/sympathetic coupling are absent. Full details and the course commit trail remain in `PRODUCTION_COURSE_INTEGRATION_AUDIT.md`.

### Phase E — processor-level verification and real-time optimization

The project added a JUCE `processBlock()` MIDI-render test, followed by six-note and twelve-note polyphony timing gates. This closed a major observability gap: previous mechanical-object tests did not prove that the real plugin MIDI path produced output.

Optimization sequence in the latest source history:

| Commit | Change | Intended effect |
|---|---|---|
| `28e5050` | Store soundboard bridge residues mode-major | Improve memory locality |
| `423417b` | Fuse modal drive accumulation and board oscillator update | Avoid repeated traversal |
| `c57a0bb` | Limit modal force summation to active bridge zones | Reduce per-mode work |
| `6929877` / `306791a` | Cache modal inverse masses | Remove repeated divisions |
| `f82bfc9` | Remove redundant per-sample modal scratch clearing | Reduce memory traffic |
| `28d6c28` | Skip string modal contact traversal after hammer separation | Reduce inactive contact work |
| `36ffa02` | Change internal integration cycle ceiling from 0.08 to 0.10 | Reduce course substeps while retaining 1x/2x/4x convergence and energy tests |
| `c2eaee8` / `bc66ed6` | Precompute/fold soundboard radiation output coefficients | Remove two per-mode/per-sample multiplications while preserving complex radiation transfer |

The substep change alone did not pass the twelve-note gate. The soundboard coefficient precomputation was then applied to the hot render loop. The latest run verifies that combined source state.

## 2. Recent Windows Actions record

| Run | Source SHA | Outcome | Evidence / interpretation |
|---|---|---|---|
| #264 / 49697772857 | `28d6c28a83f865ac4ecdf40246567abb56d2acb8` | FAILED | Six-note real-time factor 0.827; twelve-note 1.142. The 12-note workload exceeded real time. |
| #269 / 49700045956 | `36ffa022e0e7faea6d4e8ac84f07b71151b8c003` | FAILED | Six-note 0.738; twelve-note 1.073. Better, but still above the 1.0 real-time threshold. |
| #270 / 49701832585 | `c2eaee8d92ffdb478d07ac25e79264c663772679` | CANCELLED | Intermediate coefficient-precompute commit was superseded immediately by the next source commit. No completed build evidence. |
| #271 / 49701838913 | `bc66ed6e6726455dc8a7abf625a68c169c6cdd3e` | WINDOWS CI PASS; PROJECT NOT ACCEPTED | Configure, Standalone/VST3 build, all 8 CTest suites, diagnostics, artifact collection and upload completed. Twelve-note real-time factor 0.876. |

### Run #271 detailed measurements

- Windows 2022 / MSVC configure: passed.
- Standalone and VST3 compilation: passed.
- CTest: **8/8 passed**, 0 failed; total CTest time 11.29 s.
- Actual JUCE `processBlock()` MIDI render at 48 kHz: peak 0.204131, RMS 0.0481633, maximum adjacent-sample delta 0.018845, note-on offset 32 samples, note-off at 35,936 samples, estimated A4 440.311 Hz, periodicity 0.998856.
- Single-note render time: 224.798 ms per simulated second; real-time factor 0.224798.
- Six-note render: 612.159 ms per simulated second; factor 0.612159.
- Twelve-note render: 876.374 ms per simulated second; factor 0.876374. This clears the test's short-run <1.0 gate on this Windows runner; it is not a sustained 12-note guarantee.
- MIDI string→bridge→soundboard integration: bridge-force peak 0.72194 N; 42 active spatial string nodes; one internal string substep; bridge-energy peak 8.145e-05 J; hammer-force peak 29.6788 N; no force-clamp samples; estimated pressure peak 0.0322735 Pa and RMS 0.0025969 Pa at 1.5 m; mean mobility 0.00103969 s/kg. Pressure is model output using provisional board geometry, not calibrated SPL.
- Modal-board test: first generic clamped-Ritz modes 61.6369, 112.228, 119.313, 169.904, 188.477, 206.24 Hz; Suzuki Model L comparison values 49.7, 76.5, 85.3 (rim), 116.1, 135.6, 161.1 Hz. This difference reinforces that the generic plate is not a fit to the measured Model L board.
- The course test prints diagnostics explicitly marked “FAILED pending soundboard/radiation and piano validation” or “FAILED pending physical calibration.” CTest success means the assertions passed, not that those models are validated.

Artifact provenance:
- Artifact name: `Gameand-Windows-x64`
- Artifact ID: `16955173724`
- Download URL: https://github.com/udjd2772/Gameand/actions/runs/49701838913/artifacts/16955173724
- Size: 71,077,901 bytes; artifact retention 14 days.
- No Release tag or versioned candidate package was published by #271.

## 3. Retrospective build and release policy

Historical records from #107, #138/#141, #142–#144, #171, #227, #230, #241, #243/#244, #246/#247 and #248–#253 remain in `DEVELOPMENT_LOG.md` and `STATUS.md`. Their outcomes are not to be rewritten as success because later code changed. In particular:

- User-rejected listening builds remain rejected even if CI passed.
- Compile/test success is runner telemetry, not acoustic acceptance.
- Cancelled runs produce no verified artifact and must be recorded as cancelled.
- A source revision with no matching Windows run is unbuilt, not a candidate build.
- Documentation-only commits do not imply a new audio-engine improvement.
- Artifact availability does not imply the binary is approved for musical use.
- Candidate numbers must correspond to immutable source SHA and a completed Windows run; never invent numbers for unbuilt revisions.

The cumulative log already contains detailed earlier per-candidate measurements and provenance. This retrospective adds a consolidated chronological map and the missing current run #264/#269/#271 evidence without deleting the earlier record.

## 4. Current architecture facts versus unimplemented target

### Present in active source

- 88-key scale table and pitch-constrained course setup.
- Twelve production voice slots.
- Shared-hammer 1/2/3-string course model.
- Rate-dependent unilateral felt approximation.
- Course-level moving bridge coordinate and bridge-drive output.
- Shared 1,083-mode orthotropic clamped-Ritz board.
- Eight bridge-force zones.
- Complex baffled-front-face Rayleigh transfer to a fixed reference receiver.
- Windows x64 Standalone and VST3 build and eight test suites.
- Short actual JUCE MIDI render and polyphony timing tests.

### Still absent or provisional

- A bridge admittance fitted to measured bridge impulse/mobility data.
- Full reciprocal production coupling of the soundboard's measured mobility back into the bridge/course.
- A continuous global bridge model shared across all notes.
- Measured/fitted hammer felt hysteresis and action kinematics.
- Measured unison detuning, duplex scale and sympathetic inter-note string coupling.
- Physical dampers, sustain/sostenuto/una-corda pedals.
- Explicit rib-waveguide/high-frequency transition, rim/case/lid scattering, rear radiation and room.
- Named-piano measured modal shapes/residues and calibrated microphone/SPL comparison.
- Sustained polyphony, worst-case audio-thread safety and multiple host/device configurations.
- User listening approval.

## 5. Next work order

1. Preserve the #271 source SHA and its passing regression suite as the current diagnostic baseline.
2. Profile the 12-note and denser chord path over long renders, not only the short test window. Include audio-thread allocation/lock checks and worst-case notes across the keyboard.
3. Replace provisional bridge parameters with a provenance-tracked measured bridge-admittance fit; verify passivity, phase, and work/energy transfer independently.
4. Close the production soundboard feedback loop with a numerically stable, energy-accounted port. Do not connect a synthetic modal fixture and call it measured production coupling.
5. Calibrate the soundboard modal frequencies, residues, damping and radiation against a named piano dataset, including the ribbed/waveguide regime and microphone-position pressure.
6. Fit hammer/felt, per-string unison offsets, dampers and pedals against measurements.
7. Compare bass/middle/treble spectra, attack, partial decay, register balance, dynamics, pressure and transient behavior against independent reference data.
8. Provide a Windows diagnostic artifact only after its exact SHA and test result are recorded. Keep the build marked NOT APPROVED FOR LISTENING until the user has listened and explicitly accepted it.

## Source provenance

The current verified source SHA is `bc66ed6e6726455dc8a7abf625a68c169c6cdd3e`. The preceding performance changes are recorded by commits `36ffa02`, `28d6c28`, `f82bfc9`, `c57a0bb`, `423417b`, `28e5050`, `306791a`, and `6929877`. Earlier soundboard, scale, bridge and course implementation details are retained in the linked docs and PR #4 commit history. This report is a retrospective engineering record, not a claim of acoustic success.


## Additional architecture and research traceability documents

- [ARCHITECTURE.md](ARCHITECTURE.md): detailed source-level production architecture, mechanics, audio path, module responsibilities, tests, and missing physical components.
- [RESEARCH_TRACEABILITY.md](RESEARCH_TRACEABILITY.md): source-by-source research evidence, implementation decisions, code/test mapping, reasons for modifications, results, and limitations. This is a retrospective traceability ledger, not proof that cited papers were fully reproduced.


## Candidate #275 and follow-up register test — 2026-12-16

Windows Actions #275 completed successfully for source `6c82dce9967bf727f32e845d5e663589a0cecd8f`: Standalone/VST3 build, CTest 8/8, four diagnostic executables, and artifact upload. The twelve-note render factor improved from 0.905382 (#273) to 0.865826 (#275) in the explicit diagnostic rerun. This is a narrow timing improvement; it does not establish a convincing piano timbre. Pressure remains provisional and uncalibrated. Candidate #275 remains failed/unapproved for listening.

A subsequent test-only source commit `6a27ffc8db7eafcbd5d1e67656f0af38b62d6833` adds non-silent finite-output tests for the top four MIDI notes (105–108). Actions #276 is running. The current source branch therefore has newer test code than candidate #275.

## 2026-12-16 — Physical excitation calibration revision

The production strike input previously used `0.55 + 4.0 * normalizedMidiVelocity`, an arbitrary affine mapping with a large nonzero hammer speed even at the softest MIDI values. The new `PianoDynamics` class uses the inverse Goebl–Bresin Disklavier fit, with a bounded 0.15–7.0 m/s model domain. This shifts soft/medium notes toward measured hammer-speed values and extends the upper dynamic range, allowing the existing nonlinear felt/contact equations to change compression and attack brightness through the physical state rather than a post-output gain control. The mapping is explicitly instrument-specific and provisional. Tests check zero velocity, soft/mezzo anchors, monotonicity, and the high-speed bound. Source references and limitations are in `RESEARCH.md` entries 13–16.

## 2026-12-16 — Register-dependent string decay calibration

The production string damping constants were previously identical across the keyboard. Bensa et al. (2003) provide empirical fits for key-dependent frequency-independent and frequency-dependent loss coefficients. The new `PianoStringLoss` component maps each key fundamental to these coefficients; the production modal course continues to apply the same wave-number-dependent damping equation. C2/C4/C7 values are checked against the paper's Table I. This should produce the documented increase in intrinsic loss toward the treble and stronger high-partial attenuation, but no acoustic improvement is claimed before rendered-spectrum and listening comparisons. Source SHA `738710a5b56fcacf083ea032a9c56029755a9fca` awaits Windows CI.

## 2026-12-16 — Hammer-felt hereditary constitutive update

The production felt law has been changed from the prior local rate approximation to Stulov's exponential hereditary state-space form. A scalar memory state is stored per string contact, with an exact exponential first-order-hold update each internal substep. Medium-hammer epsilon and relaxation-time anchors at A0/A3/A6 are interpolated by MIDI note. The existing stiffness/force scale and exponent are retained because the published normalized compression convention cannot be mapped without independent calibration. Added tests cover anchor values, monotonic interpolation, finite unilateral contact force and relative energy dissipation. Windows Actions #300 (49713812859) is still in progress at report time. This is a physical-model implementation milestone only, not proof of piano timbre or instrument-specific accuracy.


Verification correction: the initial felt-model CI attempt #300 was cancelled when the final source signature fix superseded it. The authoritative Windows validation is run #302 (49714148490), source SHA 86dbf52294b96d37cc6582ee49a6602a9380db0c; results are pending.

## 2026-12-16 — First hereditary felt build failure and dimensional model correction

The Windows build of source SHA 86dbf52294b96d37cc6582ee49a6602a9380db0c succeeded, but one of eight tests failed: the actual JUCE twelve-note render ran at 1.17174x real time. A4 peak/RMS fell to 0.0380337/0.00696107 and periodicity to 0.98306. This showed the inherited force scale/exponent were not compatible with the new hereditary memory parameters. The model was then corrected to use Stulov's dimensionless compression U/d and Table I-II F0, d and p anchors, with force divided across course strings. Exact memory coefficients are now precomputed, and the per-state felt power is calculated once. Current run #314 (49715538807), source SHA fe518732f090936443d81d24bd46e3745376e6bc, is pending.


Verification correction: the normalized felt model run #314 (49715538807) failed in test compilation due malformed newline escapes in PianoScaleTests.cpp. The plugin/model compilation outcome is not accepted from that run; the corrected test source is under run #315 (49716244353), source SHA 9ee4d67decbd72ab083d9a030387ee1c22863a62.

## 2026-12-16 — Windows candidate #315 results

The normalized Stulov hammer-felt model compiled for Windows Standalone/VST3 and passed all eight tests, including the real JUCE processor event/render path. The A4 diagnostic was 440.414 Hz with periodicity 0.996829, peak 0.326358 and RMS 0.0585484. Six- and twelve-note realtime factors were 0.489872 and 0.727274. The top-register notes 105–108 each rendered nonzero output. Artifact ID 16961527303 was uploaded. These results show the software pipeline is active and below real time in the CI environment, but do not prove acoustic piano quality or calibrated SPL.

## Unison tuning update

The production processor now applies key-dependent, symmetric per-string detuning rather than a hard-coded unity ratio. The spread is based on published tuning preference/measurement ranges and preserves the center pitch. It should create natural course beating without changing the nominal scale frequency. This does not yet model bridge-induced false beats or coupling between different notes; those remain physical-model priorities. Windows run #320 / source SHA aa95683e5011e6426bdfac0b9b87e3b73961f946 is pending.

## 2026-12-16 — Unison detuning candidate #320

The production processor now applies key-dependent symmetric detuning to each string in a unison course. The Windows x64/MSVC build passed, all eight CTest suites passed, and actual JUCE MIDI render diagnostics passed. A4 periodicity was 0.999127; twelve-note realtime factor was 0.896937. Top-register notes 105–108 were non-silent. Artifact ID 16961738577 was uploaded. The implementation is a smoothed literature prior; measured individual-string tuning and full reciprocal shared-bridge/soundboard coupling remain outstanding.

## Shared bridge feedback update

The previous one-way soundboard connection has been replaced by a reciprocal reduced-order bridge port. It exposes low-mode displacement and velocity at the eight bridge zones, feeds that state to each active course, and returns the equal/opposite course reaction to the shared board. The port is updated inside the board's existing modal loop. The coupling is staggered by one sample and uses provisional contact stiffness/damping; it must pass energy/stability and polyphony tests before further tuning.


Correction to the reciprocal bridge update: initial 4.8e6 N/m one-sample feedback coupling caused six-note clipping and shifted A4; the extra test Soundboard also caused a stack overflow. The test now heap-allocates that modal bank and production uses 4.8e5 N/m with 2.5 Ns/m damping pending calibration. Run #322 (49720121400) is the current validation.

## 2026-12-16 — Reciprocal board feedback candidate #322

The Windows x64/MSVC build and all eight tests passed. The new external shared-board port exchanges reciprocal force with the courses; six-note and twelve-note rendering remain below real time. The 4.8e6 N/m trial clipped the six-note case, so the provisional coupling was reduced to 4.8e5 N/m with 2.5 Ns/m damping. Candidate #322 passes, but its A4 estimate is 441.976 Hz and RMS is lower than the one-way build. The board port impedance therefore needs measured calibration before acoustic acceptance.

## Model correction: per-string hammer contact force

Stulov (1995) demonstrates the A3 medium hammer interacting with one string of a three-string course. F0 is therefore applied to each local string contact, and the common hammer reacts to the sum. Removed the erroneous 1/stringCount division from force and hereditary energy. Added a one-vs-three-string force scaling regression. Source commit 02ad32e58c4c97ed0b088d15b99dba47eea7104f; Windows run #333 is pending.

## Dynamic finite-width hammer excitation

The current source replaces point-only hammer modal excitation with a compression-dependent spatial window. Circular crown radii from Stulov (1995), DOI 10.3176/eng.1995.2.05, interpolate A0/A3/A6 anchors 17/11/5 mm. The half-width is a=sqrt(2Ru-u²); uniform spatial averaging yields the modal sinc factor sin(k*a)/(k*a). Chaigne & Askenfelt (1994), DOI 10.1121/1.408459, supports finite spatial force-density excitation. The pressure window is a reduced uniform approximation, not an instrument-measured felt contact profile. Source SHA 262ecdded23c86b5570ccb760135ce4e26b022ae; Windows run #343 pending.


## Damper mechanics update

The former immediate, uniform note-off damping has been replaced with a finite-width modal dashpot whose loss varies with each partial's displacement beneath the damper felt. Contact rises exponentially over 15 ms after note-off. Note-on assumes the action has lifted the damper before hammer impact. The profile is provisional, transferred from the Unsampled Piano open model, and requires target-instrument release-envelope fitting. Tests were added for the analytic modal projection, partial dependence, time constant and disabled-damper behavior. Windows Actions validation pending.


## MIDI sustain update

Added MIDI CC64 sustain and half-pedal behavior, with per-voice key-down tracking and independent damper lift/fall dynamics. A processor-level late-release RMS test checks that the pedal-held note rings longer than an ordinary note-off. The combined Windows build/test run is 49802565243 and is pending; no acoustic acceptance is claimed.


## Sustain lifetime and free-decay CPU correction — 2026-12-16

Source audit found that MIDI CC64 lifted the damper but the processor still retired released voices after five seconds. A pedal held longer than that could therefore become silent despite the damper remaining lifted. Full CC64 now suspends the retirement countdown; releasing the pedal starts the normal release-tail countdown. Half-pedal retains its finite release behavior and partial damper contact.

The coupled-course modal evaluator also computed the hammer contact-patch sinc for every partial on every integration substep after the corresponding string's contact force had become zero. The evaluator now skips the contact-patch square-root/sine work when there is no positive hammer force; the free-decay modal force equation is unchanged.

A processor-level regression now holds CC64 beyond five seconds and measures the final 250 ms before pedal release. Windows Actions validation is required. No CPU improvement or acoustic acceptance is claimed until the 12-note real-time gate and listening/physical validation are complete.

 
## Validation correction — Actions #49802565243

Windows configuration succeeded but the build stopped in PluginProcessor.cpp because JUCE 8 does not expose MidiMessage::controllerSustain as a class member. The MIDI controller number is the standardized literal 64. Replaced the unavailable symbol with the explicit CC64 number in commit 9f5fb77f9c2536a0fb415c3f245449e8465eca9a. No test was reached in run #49802565243; the corrected Windows run #49803364390 is pending. 


## Longitudinal string coupling — research outcome

Research confirms a major production gap: only transverse string modes are currently represented. Chabassier et al. and Bank & Sujbert describe geometric transverse-to-longitudinal coupling and its phantom partial contribution. A proper implementation requires coupled longitudinal states and a longitudinal bridge/radiation path; an ad hoc transverse stiffness adjustment would be incomplete. This is the next physics redesign target, not yet implemented.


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
