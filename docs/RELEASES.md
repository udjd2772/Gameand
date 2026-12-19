## Windows diagnostic failure — production 48-mode generalized eigenpair gate — 2026-12-19

- **Actions run:** [#998 / run ID 50500825465](https://github.com/udjd2772/Gameand/actions/runs/50500825465)
- **Source commit:** [5c9d5d722299db68ac17d0b6b0aa2abf7c3954a2](https://github.com/udjd2772/Gameand/commit/5c9d5d722299db68ac17d0b6b0aa2abf7c3954a2)
- Windows x64/MSVC Configure and Standalone/VST3 compilation succeeded. CTest: **18/19 passed**; the only failure was `gameand_coupled_orthotropic_plate_eigenmodes_tests`, where the 48-mode production basis exceeded the direct relative residual criterion (2.0\times10^{-6}).
- Modal mass normalization and pairwise mass orthogonality passed. The test did not print per-mode residuals, so the failing mode and numerical cause remain undetermined.
- Artifact collection/upload and candidate Release publication were skipped. No ZIP, artifact or Release was produced by this run.
- Product verdict: **FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**. A subsequent test-only diagnostic change must be validated in a new Windows run; it must not relax the residual threshold.

---

# Releases

## v0.1.0-alpha.1 — WITHDRAWN / acoustically rejected

**Date:** 2026-12-15  
**Source commit:** [721823aef942a68ecea86401bf9f4962c62a766e](https://github.com/udjd2772/Gameand/commit/721823aef942a68ecea86401bf9f4962c62a766e)  
**Build run:** [49528779208](https://github.com/udjd2772/Gameand/actions/runs/49528779208)

The runner reported compilation and completion of its original limited physics test. These are runner diagnostics only, not project success. After listening, the user reported only loud electronic noise and no recognizable string tone. The build is therefore **FAILED / WITHDRAWN**. Compilation and the earlier finite/nonzero test were inadequate evidence of a valid piano model.

Do not present this artifact as a working piano or recommend it for musical use. The old Actions artifact may remain available until GitHub expires it, but its existence does not change this rejection.

## Absolute policy: every pre-final build is failed

No intermediate build, test, prototype, or release is successful or valuable to the user. Runner-reported pass states are retained only as diagnostic metadata. Every release before the final, physically validated and user-accepted version must be labeled **FAILED — NOT FINAL — NOT FOR USE**.

## Final release gate

A new listening build will not be published until all of the following are true:

- Windows Standalone and VST3 compile successfully in GitHub Actions.
- Physics tests verify analytical modal frequencies across multiple string lengths/registers, hammer-force transfer, finite/stable output, and decay behavior.
- Hammer excitation is spatially distributed and normalized rather than applied as an arbitrary point load.
- The output path is driven by a physically meaningful bridge/soundboard model, not merely a near-bridge string-velocity monitor.
- Listening confirms a recognizable pitched string tone, a controlled attack, stable decay/release, and no harsh electronic-noise failure.

No recorded piano samples, SoundFonts, prerecorded wavetables, or convolution impulse responses are permitted as tone sources.


## candidate-build-247 — Windows x64 diagnostic build — NOT APPROVED — 2026-12-16

- **Actions run:** [#247 / run ID 49677145339](https://github.com/udjd2772/Gameand/actions/runs/49677145339)
- **Source commit:** [3fdf3d785d87bcdd7ae093beb0dddd0d149ba5dc](https://github.com/udjd2772/Gameand/commit/3fdf3d785d87bcdd7ae093beb0dddd0d149ba5dc)
- **Branch:** `physics/soundboard-modal-redesign`
- **Versioned release:** [candidate-build-247](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-247)
- **Windows ZIP:** [Gameand-247-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-247/Gameand-247-Windows-x64.zip)
- **ZIP size:** 71,064,250 bytes
- **SHA-256:** `d9e8b3960da4066d75395e1ec252d83f3b30885f26b11f39e59352d45e39a692`
- **Actions artifact:** `Gameand-Windows-x64`, 71,067,411 bytes, SHA-256 `bd53cd3679cade00fd4c70a8230c18753b149442625f190953c712ddd8a501f8`, expires 2026-12-29 unless retained elsewhere.

### Runner result

Windows 2022 / MSVC configured and compiled Standalone and VST3. CTest reported **8/8 passed**. The four subsequent diagnostic executables (coupled-course, moving-bridge, MIDI/soundboard integration, actual JUCE processor render) completed. Packaging, artifact upload and candidate Release publication completed.

Important CTest/diagnostic outputs:
- String diagnostic: target f1 120.762 Hz, measured 120.603 Hz, periodicity 0.999785, peak velocity 1.10853, RMS 0.260664.
- Modal piano diagnostic: f1 110 Hz, periodicity 0.999099, hammer contact 229 samples, maximum compression 0.000771917 m, bridge peak 9.65375, soundboard peak 0.43296123662.
- MIDI → string → bridge → soundboard: bridge-force peak 0.72194 N; 42 active string spatial nodes; bridge energy peak 8.145e-05 J; hammer-force peak 29.6788 N; pressure peak 0.0336644 Pa and RMS 0.00267748 Pa at 1.5 m; mean mobility 0.00103969 s/kg. The board geometry and radiation model remain provisional.
- Actual JUCE 48 kHz A4 MIDI render: peak 0.101517, RMS 0.00807025, max adjacent-sample delta 0.00829064, estimated pitch 440.367 Hz, periodicity 0.927252. Render time approximately 192 ms per simulated second (real-time factor 0.192).
- Six-note render: peak 0.433325, RMS 0.0737745, approximately 749 ms per simulated second (factor 0.749).
- Twelve-note render: peak 0.17664, RMS 0.0311155, approximately 567 ms per simulated second (factor 0.567).
- The diagnostic executables intentionally label coupled-course, moving-bridge and processor-render results as failed/pending full piano validation. CTest passing means their harness assertions passed; it does not promote these models to physically calibrated production subsystems.

### Change and failure correction

Candidate #246 compiled but failed 1/8 tests because the independent Rayleigh-transfer test oracle had the wrong sign for the real component under the production outgoing-wave convention. The implementation uses exp(-ikr) multiplied by +iρω/(2π); the expected real term is +K·sin(kr), not -K·sin(kr). Candidate #247 corrects that test-oracle sign and updates the MIDI diagnostic wording to describe the baffled front-face Rayleigh model.

The production soundboard still uses a provisional clamped Ritz basis and ideal baffled-plate approximation. Rear-hemisphere radiation, case diffraction, room acoustics, measured grand-piano modal calibration, and independent acoustic validation are not established by this build.

**Product verdict: FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE.** The runner result proves a successful Windows engineering build and the listed automated checks only. It does not prove a convincing acoustic piano, acceptable loudness, timbral realism, or user listening acceptance. Preserve this candidate for diagnostics only.


## candidate-build-253 — Windows x64 documentation-only rebuild — NOT APPROVED — 2026-12-16

- **Actions run:** [#253 / run ID 49678695241](https://github.com/udjd2772/Gameand/actions/runs/49678695241)
- **Source commit:** [7f01147979424fae230e88b2b52dc7215bc73891](https://github.com/udjd2772/Gameand/commit/7f01147979424fae230e88b2b52dc7215bc73891)
- **Branch:** physics/soundboard-modal-redesign
- **Versioned release:** [candidate-build-253](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-253)
- **Windows ZIP:** [Gameand-253-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-253/Gameand-253-Windows-x64.zip)
- **ZIP size:** 71,064,252 bytes
- **SHA-256:** 68fffe7f696a17bda5ace85e7783ef609b442cd87ea541208792c60fe9aa9b1b
- **Actions artifact:** Gameand-Windows-x64, 71,067,470 bytes, SHA-256 bef9d0cedf82ead74b9d6cbfbb0616ef3203b1e438700a27514bcd27ad61142f, expires 2026-12-30.
- Windows 2022 / MSVC Standalone/VST3 build and CTest 8/8 passed (7.70 s); diagnostics, package upload and Release publication succeeded.
- The source commit changed README.md only; no production engine code changed relative to #247. Repeated render factors: A4 0.218744; six-note 0.732146; twelve-note 0.566781. Pressure remains an uncalibrated estimate, not SPL.
- **Verdict:** FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE. Documentation-only rebuild; no acoustic improvement.


## Unbuilt source revision — no candidate number or release assigned — 2026-12-16

The active PR #4 source branch contains the production MIDI course integration at source SHA `9472d9dc0233f07b8715110e5e199fc4bc26ece5`. It replaces per-string bridge instances with a shared-hammer 1/2/3-string course per note, routes course bridge drive into the shared soundboard, expands the voice pool to 12, and adds rate-dependent felt and note-off damping proxies. See [the full integration audit](docs/PRODUCTION_COURSE_INTEGRATION_AUDIT.md).

No GitHub Actions run is associated with this source SHA. It has not been compiled or tested on Windows, has no candidate build number, and has no release asset. Do not create or describe a candidate-build-254 until an actual Actions run exists. The latest compiled release remains candidate-build-253 and is **FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## candidate-build-273 — Windows x64 diagnostic artifact — FAILED / NOT APPROVED — 2026-12-16

- **Actions:** [#273 / run 49704438603](https://github.com/udjd2772/Gameand/actions/runs/49704438603)
- **Tested source:** `5f384dd6b3fbcd1e238ef76095c62bebf6caecde`
- **Artifact:** [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49704438603/artifacts/16957545039), 71,079,821 bytes
- **Artifact SHA-256:** `4539a4599ba80fe1ab3d980b67698b6d5395b0a555dbc9a7a3fcd7684c3c7b86`
- Windows Standalone/VST3 compile passed; CTest 8/8 passed; all four explicit diagnostics passed; artifact upload succeeded. This was a push event, so the PR-release step was skipped.
- Actual JUCE A4: 440.311 Hz, periodicity 0.998856, peak 0.204131, RMS 0.0481633. Six-note factor 0.610; twelve-note factor 0.905 (explicit diagnostic rerun: 0.905382).
- Model pressure at 1.5 m: 0.0322735 Pa peak / 0.0025969 Pa RMS; provisional geometry, not calibrated SPL.
- **Verdict:** FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE. CI success is not acoustic acceptance.

## candidate-build-275 — Windows x64 diagnostic artifact — FAILED / NOT APPROVED — 2026-12-16

- **Actions:** [#275 / run 49705369389](https://github.com/udjd2772/Gameand/actions/runs/49705369389)
- **Tested source:** `6c82dce9967bf727f32e845d5e663589a0cecd8f`
- **Artifact:** [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49705369389/artifacts/16957108252), 71,087,799 bytes
- **Artifact SHA-256:** `89dbda7eb8e2d6ff0c04c187f7ea66e62c10e3bff70130d557952994f1ca5bae`
- Windows Standalone/VST3 compile passed; CTest 8/8 passed; coupled-course, moving-bridge, MIDI-to-board and actual processor diagnostics passed; artifact upload succeeded. This was a push event, so the PR-release step was skipped.
- Actual JUCE A4: 440.311 Hz, periodicity 0.998856, peak 0.204131, RMS 0.0481633. Six-note factor 0.605 (explicit rerun 0.605327); twelve-note factor 0.866 (explicit rerun 0.865826). Compared with #273's explicit twelve-note factor 0.905382, the new prebuilt-course path reduced this measured factor by about 4.4%. One runner comparison is not a universal performance guarantee; retain repeated measurements.
- Model pressure at 1.5 m: 0.0322735 Pa peak / 0.0025969 Pa RMS, provisional geometry and not calibrated SPL.
- **Verdict:** FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE. CI success and improved timing do not establish a convincing piano tone.

## Current unbuilt test change — source SHA 6a27ffc — 2026-12-16

Top-register production MIDI tests for MIDI notes 105–108 were added after candidate #275. They prepare a fresh processor for each note and require finite, non-silent output. Actions #276 is the first validation of this test change. It is not a new engine build until that run completes and produces an artifact.


## Windows candidate #357 — FAILED — 2026-12-16

- Actions run: https://github.com/udjd2772/Gameand/actions/runs/49808404145
- Source: `9edc0d8e83d4050f07d487847ed7820ab0fafd6f`
- Windows 2022/MSVC Standalone + VST3 compilation passed; CTest **7/8**.
- The corrected half-pedal lift/re-engagement regression passed. The sole failure was twelve-note realtime processing: **1.11897×** (1118.97 ms per simulated second; required <1.0×). Six-note factor 0.770556; single-note factor 0.264567.
- Diagnostics, packaging, artifact upload and release steps were skipped after the failed test. No binary was published.
- No acoustic or listening acceptance is claimed.

## Windows candidate #359 — PENDING — 2026-12-16

- Actions run: https://github.com/udjd2772/Gameand/actions/runs/49810140301
- Source optimization: precomputed the per-mode damper damping coefficient and removed invariant multiplication from the modal evaluation loop when damper contact is zero. The physical damping equation and integration settings are unchanged.
- Result not yet available. Do not treat this candidate as passed or as a performance improvement until the Windows run and 12-note gate complete.


## Windows candidate #359 — 2026-12-16 — CI PASS / NOT LISTENING-APPROVED

- Actions: https://github.com/udjd2772/Gameand/actions/runs/49810140301
- Source commit: `fb9c59504c857926a01a88e1a290f12ef6ba2a6e`
- Windows 2022 / MSVC: Standalone and VST3 compiled; all **8/8 CTest suites passed**.
- Twelve-note processor gate: **0.76859×** realtime (768.59 ms per simulated second); separate post-test diagnostic: 0.773374×. Six-note gate: 0.54890×; separate diagnostic: 0.548668×.
- Single A4 processor diagnostic: estimated 441.799 Hz, periodicity 0.998741, peak 0.292087, RMS 0.0304987. These are signal-path measurements only, not timbre or acoustic validation.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49810140301/artifacts/17007576015), 71,512,672 bytes; SHA-256 `6011023283f419d1d3f64fe221b35821448b88cd7bedbedc148189bcc15d6851`.
- The PR-release step was skipped for this push-triggered run. This is an Actions artifact, not a published GitHub Release.
- **Verdict: engineering candidate only.** No acoustic validation or user listening approval. The diagnostic labels “FAILED pending … validation” in the test output denote unresolved product-validation gates, not failed CTest assertions.


## External production-port energy-ledger correction — Windows candidate #362 pending

Source commits:
- `da30de867630692ee4258a27cf3d1c9b42310a66`: `CoupledPianoCourse::storedEnergyJoules()` now includes the recoverable interface-spring potential when the course uses the production external shared-board port and has no private board modal bank.
- `0792e131ee9a18a08d5cbd53293071378ea2f851`: corrected the class-level architecture comment to describe the sample-held external board port accurately; the production coupling is reciprocal in force routing but is not a measured simultaneous mobility solve.
- `d423b59063af05bc2d849607912dc088e91da3dc`: added a regression that holds the external board port at 1 mm displacement with the course otherwise at rest and checks the exact spring energy (E=\frac12 k_c\Delta x^2). With the current provisional (k_c=480,000\,\mathrm{N/m}), the expected stored energy is 0.24 J.

This fixes an energy-accounting omission in the diagnostic API; it does not change the audio render equations or establish production-port passivity. The external board's own modal energy is still outside the course-only energy function. A full coupled energy residual and substep-convergence test remain required.

**Windows Actions #362:** https://github.com/udjd2772/Gameand/actions/runs/49812807150 — pending on source head `d423b59063af05bc2d849607912dc088e91da3dc`. Do not claim the regression or build passes until CTest completes. The previous #359 remains the latest completed Windows candidate.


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



## Windows candidate #366 — 2026-12-16 — CI PASS / NOT LISTENING-APPROVED

- Actions run: [#366 / 49814096214](https://github.com/udjd2772/Gameand/actions/runs/49814096214)
- Source commit: `dd696a1243dca4317bfa455ce2163e8f0cf6417f` on `physics/soundboard-modal-redesign`.
- Windows 2022 / MSVC: Standalone and VST3 build succeeded; **8/8 CTest suites passed**; coupled-course, moving-bridge, MIDI/soundboard and actual JUCE processor diagnostics completed.
- Actual JUCE A4 MIDI render: peak 0.292087, RMS 0.0304987, estimated pitch 441.799 Hz, periodicity 0.998741; single-note realtime factor 0.23895.
- Six-note render: peak 0.204227, RMS 0.0387904, realtime factor 0.632402. Twelve-note render: peak 0.388103, RMS 0.0636844, realtime factor 0.902294.
- MIDI → string → bridge → soundboard diagnostic at 1.5 m: pressure peak 0.0322735 Pa, RMS 0.0025969 Pa; bridge-force peak 0.72194 N; mean mobility 0.00103617 s/kg. Board geometry/radiation remain provisional.
- External shared-board port spring-energy regression: 0.24 J for 1 mm displacement at provisional 480,000 N/m stiffness. This verifies the interface-spring term only, not complete course+board passivity.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49814096214/artifacts/17008126896), 71,512,876 bytes; SHA-256 `55e746cb65c0801cdf939269d52073bf4d000fc567033b011325fc67ef8a002b`; expires 2026-12-30.
- Versioned Release publication steps were skipped for this push-triggered run. This is an Actions artifact, not a GitHub Release.
- **Verdict: engineering candidate only.** No user acoustic listening approval. Diagnostic output itself retains “FAILED pending … validation” labels; passing CTest does not resolve the physical-model or sound-quality gates.


## Windows candidate #385 — 2026-12-16 — FAILED / NO ARTIFACT

- Actions: [#385 / run 49828809465](https://github.com/udjd2772/Gameand/actions/runs/49828809465)
- Source: `191cb738502f1ee22a0011ae3ad25b26ad124a77`; branch `physics/soundboard-modal-redesign`.
- Windows Server 2022 / MSVC 19.44: CMake configure and Standalone/VST3 compilation passed.
- CTest: **7/8**. `gameand_processor_render_tests` failed at the 384 kHz float32 smoke test: processor output peak was zero/silent. The 48 kHz A4 signal-path diagnostic before it was peak 0.280905, RMS 0.030139, estimated 441.887 Hz, periodicity 0.998831.
- All subsequent diagnostics and artifact upload were skipped. No artifact or release exists.
- **Verdict: FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE.**


## Windows candidate #386 — PENDING — 2026-12-16

- Actions: [#386 / run 49830855233](https://github.com/udjd2772/Gameand/actions/runs/49830855233)
- Source: `325c3d4bb27e8641f070897c2f30ce39244ac9f6`
- Scope: 44.1/48/96/192 kHz float32 processor smoke checks.
- Windows/MSVC build, CTest, diagnostics and artifact: **PENDING**. No artifact or acceptance result is claimed.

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

## Windows candidate #425 — 2026-12-17 — CI PASS / NOT LISTENING-APPROVED

- Actions: [#425 / run 49883827665](https://github.com/udjd2772/Gameand/actions/runs/49883827665)
- Source: `f246ee20ee41e9870bb053eeef9818216d37f4d0`; branch `physics/soundboard-modal-redesign`.
- Windows x64/MSVC: Standalone and VST3 compiled; CTest 9/9 passed; diagnostics, artifact upload and versioned PR prerelease succeeded.
- Actual JUCE processor: A4 estimate 441.887 Hz, periodicity 0.998831, peak 0.280905, RMS 0.030139. Six-note render 456.720 ms (RTF 0.456720); twelve-note render 637.818 ms (RTF 0.637818).
- Independent 48 kHz / 48,000-sample profile: 1 voice course 59.175 ms / board 179.553 ms; 6 voices course 382.567 ms / board 257.388 ms; 12 voices course 722.806 ms / board 359.935 ms. This is isolated component timing, not closed-loop callback performance.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49883827665/artifacts/17039669290), 71,560,495 bytes; SHA-256 `313e009c5937154612058e636c41d5733f55086ddca4f9955cea25070d6bccb4`; expires 2026-12-30.
- Versioned diagnostic prerelease: [candidate-build-425](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-425).
- **Verdict: CI PASS / engineering candidate only.** No acoustic calibration, measured soundboard modal residues, listening approval, or musical-use approval.

## Windows candidate #437 — 2026-12-17 — FAILED / NO ARTIFACT

- Actions: [#437 / run 49897972501](https://github.com/udjd2772/Gameand/actions/runs/49897972501)
- Source: `ceb41fc41e6c4914c5f3ecca26949ec64cebdb46`.
- Windows x64/MSVC Standalone and VST3 compilation passed. CTest **8/9**; `gameand_processor_render_tests` failed the strict twelve-note real-time gate at 1,005.87 ms / RTF 1.00587. Six-note RTF was 0.70805.
- Diagnostic profile: 12-course integration 1,177.55 ms, board 625.303 ms per 48,000 samples; 8-zone port projection 12.9665 microseconds/output sample. No artifact or release was uploaded.
- **Verdict: FAILED / NOT APPROVED.** Do not mark the runner's compile step as project success.

## Windows candidate #439 — 2026-12-17 — CI PASS / NOT LISTENING-APPROVED

- Actions PR validation: [#439 / run 49898021933](https://github.com/udjd2772/Gameand/actions/runs/49898021933)
- Source tree: same engine source as #437, at docs-only head `9b8857e0314602670c09da176bdb2c33e816609b`.
- Windows x64/MSVC Standalone/VST3 compiled; **CTest 9/9 passed**.
- Actual JUCE A4: 441.887 Hz estimated, periodicity 0.998831, peak 0.280905, RMS 0.030139. Six-note RTF 0.584582. Twelve-note RTF 0.826915, repeated at 0.826639.
- Isolated 12-voice profile: course 953.766 ms, board 533.058 ms per 48,000 samples; 8-zone projection 11.2128 microseconds/output sample. Component timings are not the production callback timing.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49898021933/artifacts/17046821471), 71,560,318 bytes; SHA-256 `0c5575880c6f6789b94582635dec09bb9eb32b84ff1803d38ae21bcfd80ecdd6`.
- Versioned diagnostic prerelease: [candidate-build-439](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-439).
- **Verdict: CI PASS / diagnostic candidate only.** This repeat run demonstrates runner timing spread relative to failed #437; it does not establish stable performance headroom, calibrated piano acoustics, or listening approval.

## Windows candidates #440 / #441 — PENDING — 2026-12-17

- Source commit: `4b58a9b5c5f2090539b49753d7ea1d7a900f3086`.
- Scope: four-lane FP64 unrolling of full-mode bridge-port displacement/velocity reductions; all 1,083 soundboard modes remain included. No state precision or physical resolution reduction.
- Actions #440 (push) and #441 (PR): https://github.com/udjd2772/Gameand/actions/runs/49900009551 and https://github.com/udjd2772/Gameand/actions/runs/49900009640.
- Build, CTest, numerical equivalence, performance and artifact status: **PENDING**. Do not claim the optimization is effective until measured.


## Windows candidate #440 — 2026-12-17 — CI PASS / NOT LISTENING-APPROVED

- Actions: [#440](https://github.com/udjd2772/Gameand/actions/runs/49899996599); source `4b58a9b5c5f2090539b49753d7ea1d7a900f3086`.
- Windows x64/MSVC Standalone/VST3 build succeeded; CTest 9/9 passed.
- Twelve-note JUCE render RTF 0.7644 (repeat 0.7613); A4 estimate 441.887 Hz, periodicity 0.998831.
- 12-voice isolated profile: course 950.710 ms, board 430.505 ms; 8-zone projection 8.87518 µs/output sample.
- [Artifact](https://github.com/udjd2772/Gameand/actions/runs/49899996599/artifacts/17046263970), 71,562,429 bytes; SHA-256 `60d639df7ace40d5b3d73db5e6b1d49bcb29da956aefaa03e795703776c8acf0`.
- Diagnostic candidate only. No acoustic or listening acceptance.

## Windows candidate #443 — 2026-12-17 — CI PASS / NOT LISTENING-APPROVED

- Actions: [#443](https://github.com/udjd2772/Gameand/actions/runs/49900281716); source head `3afa48361f3fe30d2d81b6f5f86931d9261ae564`, containing the same engine experiment.
- Windows x64/MSVC Standalone/VST3 build succeeded; CTest 9/9 passed.
- Twelve-note JUCE render RTF 0.8409; six-note RTF 0.5955; A4 estimate 441.887 Hz, periodicity 0.998831.
- 12-voice isolated profile: course 998.071 ms, board 444.802 ms; 8-zone projection 9.40485 µs/output sample.
- [Versioned diagnostic prerelease](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-443).
- [Artifact](https://github.com/udjd2772/Gameand/actions/runs/49900281716/artifacts/17045109469), 71,562,380 bytes; SHA-256 `0944aefcfcad8290e545de85fdcca569e4b0c99ab686ea49f5281d69564e2389`.
- Diagnostic candidate only. No acoustic or listening acceptance.


## Windows candidate #455 — 2026-12-17 — CI PASS / NOT LISTENING-APPROVED

- [Actions #455](https://github.com/udjd2772/Gameand/actions/runs/49903723915), source/test `cc33c7c4a58e3bb1cb979376888b103f622ab556`.
- Windows x64/MSVC Standalone/VST3 build succeeded; CTest 9/9 passed, including Neumaier-compensated FP64 full-modal displacement and velocity reference checks.
- Twelve-note JUCE RTF 0.607107; six-note RTF 0.441025; A4 estimate 441.887 Hz, periodicity 0.998831.
- 12-voice profile: course 697.567 ms, board 344.917 ms; 8-zone projection 7.42383 µs/output sample.
- [Artifact](https://github.com/udjd2772/Gameand/actions/runs/49903723915/artifacts/17050255318), 71,562,387 bytes; SHA-256 `1da69e404826d5afebf05292f3e4540b1829bc748025a1153d554a8588788c17`.
- Diagnostic only; no listening approval.

## Windows candidate #457 — 2026-12-17 — CI PASS / NOT LISTENING-APPROVED

- [Actions #457](https://github.com/udjd2772/Gameand/actions/runs/49903781658), docs-only head `3fa7dee0066d3cb7978a5472c3cd199abd104b97`, same engine/test source.
- Windows x64/MSVC Standalone/VST3 build succeeded; CTest 9/9 passed.
- Twelve-note JUCE RTF 0.921759 (repeat 0.925025); six-note RTF 0.660523.
- 12-voice profile: course 1,183.06 ms, board 502.972 ms; 8-zone projection 10.5041 µs/output sample.
- [Versioned diagnostic prerelease](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-457); [artifact](https://github.com/udjd2772/Gameand/actions/runs/49903781658/artifacts/17049921153), SHA-256 `74cf2d88a3b57e80561ba1451fb30287ff1cbe8337d05e277ba67d658c67d47c`.
- Identical-source performance spread versus #455 demonstrates hosted-runner noise; optimization speedup remains unproven. Diagnostic only.


## Windows candidate #462 — 2026-12-17 — CI PASS / NOT LISTENING-APPROVED

- Corrected warmed/repeated benchmark source: `e57a74b548fa06be9598c2aef7cdecdeb506bae0`.
- [Actions #462](https://github.com/udjd2772/Gameand/actions/runs/49906577111); Windows x64/MSVC Standalone/VST3 build and CTest 9/9 passed.
- 0/1/4/8-zone projection medians: 4.15371/4.85305/6.92258/9.69051 µs/output sample; 8-zone min/max 9.68954/9.72360.
- [Artifact](https://github.com/udjd2772/Gameand/actions/runs/49906577111/artifacts/17048443192), 71,562,559 bytes; SHA-256 `8787987eb7d42e23e53ab910bddf01c62350cf21b8e14d867ccd298d945f5e55`.
- Diagnostic only; no controlled serial-versus-four-lane A/B and no listening approval.

## Windows candidate #467 — 2026-12-17 — CI PASS / NOT LISTENING-APPROVED

- Audit/docs source commit `72b5baad26b83143b1712a78dddbb0873170a734`.
- [Actions #467](https://github.com/udjd2772/Gameand/actions/runs/49907531473); Windows x64/MSVC Standalone/VST3 build and CTest 9/9 passed.
- Twelve-note JUCE RTF 0.763513 (repeat 0.762220); six-note RTF 0.5464; A4 estimate 441.887 Hz, periodicity 0.998831.
- 0/1/4/8-zone repeated medians: 3.95258/4.58412/6.57468/8.90733 µs/output sample; 8-zone min/max 8.884/8.969.
- [Artifact](https://github.com/udjd2772/Gameand/actions/runs/49907531473/artifacts/17050627806), 71,562,379 bytes; SHA-256 `c95c1b2b02bcfac19e7584b928a84de0b53c83e5a9613795877117d36a1343d7`; [candidate-build-467](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-467).
- Hosted-runner variation prevents claiming a fixed projection speedup. Physical/acoustic validation remains failed or pending; diagnostic candidate only.


## candidate-build-473 — Windows x64 engineering diagnostic — NOT APPROVED FOR LISTENING — 2026-12-17

- **Actions:** [Windows Build and Test #473](https://github.com/udjd2772/Gameand/actions/runs/49909671489)
- **Source commit:** `29cd3a945fcb50db15baf24513934aba6d4ef0a5`
- **Release:** [candidate-build-473](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-473)
- **Windows ZIP artifact:** [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49909671489/artifacts/17052185699)
- **Artifact size:** 71,562,724 bytes
- **Uploaded ZIP SHA-256:** `c7ea1043203113e7f1ac857044c34547a92de8b92e737d10ec769719c7f3dcfa`

Windows 2022 / MSVC built Standalone and VST3; CTest passed **9/9**. Actual JUCE processor diagnostics reported A4 estimate 441.887 Hz, periodicity 0.998831, peak 0.280905 and RMS 0.030139. Twelve-note render diagnostics were 0.6095 and 0.6320 real-time factors in the two reported passes. The board retained 1,083 modes.

This is a runner/engineering diagnostic only. The processor diagnostic still prints **FAILED pending final acceptance**; board geometry and radiation remain provisional, and no physical energy-conservation or listening approval is established. This build predates the later sample-averaged interface-force change; it does not validate that change.

## Windows CI artifact #507 — 2026-12-17 — CI PASS / NOT LISTENING-APPROVED

- Source: `ba969afa450aaf6bde2c1897bf033aa329638257`; [Actions #507](https://github.com/udjd2772/Gameand/actions/runs/49923255200).
- Windows x64/MSVC Standalone/VST3 build succeeded; CTest **9/9**; all diagnostic executables completed.
- Six-note JUCE render RTF 0.442788; twelve-note RTF 0.607959. A4 estimate 441.785 Hz, periodicity 0.998846, peak 0.280964, RMS 0.0296588.
- 12-voice isolated course+board profile sum: 1,092.72 ms per 48,000-sample second. 8-zone soundboard projection median: 7.79696 µs/output sample.
- [Artifact](https://github.com/udjd2772/Gameand/actions/runs/49923255200/artifacts/17056007777), 71,564,550 bytes; SHA-256 `916325a6a01e0f974238b76dddd6727018e4704092b6c46dd0b9fefadfe11761`; expires 2026-12-30.
- An earlier per-sample energy-ledger implementation caused a six-note real-time regression; the diagnostic ledger is now opt-in and disabled in normal rendering. FP64 and all 1,083 modes are retained.
- CI success is not physical/acoustic acceptance. Coupling energy conservation, calibration, moving-bridge full-piano validation, and listening approval remain open.


## candidate-build-543 — Windows x64 diagnostic build — NOT APPROVED — 2026-12-17

- Source commit: `7425db9e73675a4f45c3675378e564d565b72a06`, branch `physics/soundboard-modal-redesign`.
- Windows Actions: [run 49942020431](https://github.com/udjd2772/Gameand/actions/runs/49942020431); Standalone/VST3 build succeeded; CTest **9/9**.
- Versioned release: [candidate-build-543](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-543).
- Artifact: [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49942020431/artifacts/17065702209), 71,565,039 bytes; SHA-256 `43b9ea75baf0e86893178a3b723edb852eab88bc5d5fe5f37ce404c96a4ec0d0`; expires 2026-12-31.
- A4 JUCE render: estimated 441.785 Hz, periodicity 0.998846, peak 0.280964, RMS 0.0296588. Six-note RTF 0.601545; twelve-note RTF 0.818438.
- All 1,083 board modes and FP64 state remain. The prior source head failed its physics test; commit `7425db9` corrected hammer-separation detection and passed.
- Diagnostic executables still label global lossless coupling, damped calibration, two-way measured board calibration, moving-bridge full-piano validation and final MIDI listening acceptance as failed/pending.

**Classification: Windows CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.** Runner diagnostics are not measured acoustic validation or user listening approval.


## candidate-build-662 — Windows x64 diagnostic — NOT APPROVED FOR LISTENING — 2026-12-17

- Source: `1db17c68752e62cc9df3d8b3473099b6162fd380`, branch `physics/soundboard-modal-redesign`.
- Actions: [Windows Build and Test #662](https://github.com/udjd2772/Gameand/actions/runs/49993814116).
- Windows x64/MSVC Standalone/VST3 build completed; CTest **9/9** passed.
- Actual JUCE MIDI render: A4 estimate 441.785 Hz, periodicity 0.998846; one-note RTF 0.292620; twelve-note RTF 0.941501.
- Twelve-voice isolated profile: course 1,135.59 ms, board 530.206 ms per 48,000 samples; eight-zone projection median 10.6775 µs/output sample. Isolated profile and end-to-end RTF are different diagnostics.
- Eight-course/full-board synchronized test: maximum force residual 9.9919184e-11 N, port-work residual 3.12555158e-19 J, up to 7 iterations. This is not production global energy conservation.
- Artifact: [ZIP](https://github.com/udjd2772/Gameand/actions/runs/49993814116/artifacts/17089305458), 71,580,980 bytes, SHA-256 `5615debeee5ec0a20511fe36eeea8a6c9fda4a5bca72546736f421c0e3609661`; [candidate-build-662](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-662).
- **Classification:** CI diagnostic pass only. Production sample-held coupling, full-system energy balance, measured soundboard calibration and listening approval remain open. Do not use as an approved piano instrument.


## candidate-build-665 — Windows x64 diagnostic — NOT APPROVED FOR LISTENING — 2026-12-17

- Source commit: `794e0c6d028371952c0dd9572bb01fa815e0ec81`, branch `physics/soundboard-modal-redesign`.
- Windows Actions [#665](https://github.com/udjd2772/Gameand/actions/runs/49996187752): Standalone/VST3 build succeeded; CTest **9/9**. Documentation policy [run 49996187760](https://github.com/udjd2772/Gameand/actions/runs/49996187760) passed.
- Actual JUCE processBlock RTF: one note **0.234183**, six notes **0.592744**, twelve notes **0.811064**. A4 estimate 441.785 Hz, periodicity 0.998846; 12-note peak 0.389043, RMS 0.0634513.
- Separate component profile: 12-voice course 899.909 ms, board 582.145 ms over 48,000 samples; 8-zone board projection median 9.7679 μs/output sample. Do not treat isolated profile timings as end-to-end render time.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49996187752/artifacts/17090250539), 71,580,961 bytes, SHA-256 `25a642605971a0283058fa9784532f63e825da8bce6af03a9e9997bcf7adf785`; release [candidate-build-665](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-665).
- This build predates the later test-only literature-diagnostic correction and does not validate it. CI success is not acoustic calibration or user listening acceptance. Production sample-held coupling and global course/board energy conservation remain unresolved.

**Classification: WINDOWS CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.**


## candidate-build-671 — Windows x64 diagnostic — NOT APPROVED FOR LISTENING — 2026-12-17

- Source commit: `bc3389115369e39041e370d707639d580f255eb6`, branch `physics/soundboard-modal-redesign`.
- Windows Actions [#671](https://github.com/udjd2772/Gameand/actions/runs/49998514468): Standalone/VST3 build succeeded; CTest **9/9**. Engineering-record policy [run 49998514416](https://github.com/udjd2772/Gameand/actions/runs/49998514416) passed.
- Actual JUCE processBlock RTF: one note **0.203252**, six notes **0.398335**, twelve notes **0.556590**. A4 estimate 441.785 Hz, periodicity 0.998846.
- Separate 12-voice component profile: course 646.466 ms, board 369.591 ms over 48,000 samples; 8-zone port projection 6.42955 μs/output sample. These are not end-to-end render times.
- Test diagnostics: 8-course/full-board synchronized reference max force residual 9.9919184e-11 N and max port-work residual 3.12555158e-19 J; production partitioned work residual remains 2.64140803e-05 J at 1x and is explained by held-velocity vs discrete-gradient mismatch. This is not a production conservation pass.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49998514468/artifacts/17090975509), 71,581,006 bytes, SHA-256 `95b05644743a982ca81682b2e5f56e084d88e9216ee861d00e4f66ac3eb26a57`; release [candidate-build-671](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-671).
- The build verifies the test-only separation of Suzuki Model L and Corradi Fazioli F278 modal reference data. It does not change production board physics or validate acoustic realism.

**Classification: WINDOWS CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.**


## candidate-build-679 — Windows x64 diagnostic — NOT APPROVED FOR LISTENING — 2026-12-17

- Source commit: `794346fd10978a34b1963d610ad3ba528419b5f9`, branch `physics/soundboard-modal-redesign`.
- Windows Actions [#679 / run 50000777492](https://github.com/udjd2772/Gameand/actions/runs/50000777492): Standalone/VST3 build succeeded; CTest **9/9**.
- 4,096-sample eight-course/full-1,083-mode synchronized test reference: max force residual 9.99287736e-11 N; max port-work residual 3.12555158e-19 J; max iterations 7; mean 6.586914; solver time 1,268.687 ms. Iteration histogram: 1:71, 2:1, 3:8, 4:42, 5:9, 6:1085, 7:2880.
- This is test-only replay/reference work, not a production coupling implementation. Its iteration cost is too high to justify direct processBlock integration. Existing production coupling and its unresolved global energy balance are unchanged.
- Actual JUCE processBlock diagnostics: one-note RTF 0.262021; six-note RTF 0.604272; A4 estimate 441.785 Hz, periodicity 0.998846. Hosted-runner timings are not acoustic acceptance.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50000777492/artifacts/17091078330), 71,580,962 bytes, SHA-256 `7f15137bae29924ee8d83d9fb5a555335d1e0e6aa2e26627a3ca821aa0907292`; expires 2026-12-31.

**Classification: WINDOWS CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.**


## candidate-build-682 — Windows x64 diagnostic — NOT APPROVED FOR LISTENING — 2026-12-17

- Source commit: `8a6d82f6123a440b25f0a660982dbb0aab9daff4`, branch `physics/soundboard-modal-redesign`.
- Windows Actions [#682 / run 50002813228](https://github.com/udjd2772/Gameand/actions/runs/50002813228): Windows x64/MSVC Standalone/VST3 build succeeded; CTest **9/9**.
- Test-only optimization removes redundant copies of all eight course states in each fixed-point iteration, replacing them with a copy of only the course replayed in the current row. No production physics, FP64 path or mode count changed.
- 4,096-sample synchronized reference elapsed **1,189.076 ms**, compared with 1,268.687 ms in #679 (6.27% single-run reduction); max iterations 7, mean 6.586914, unchanged histogram 1:71, 2:1, 3:8, 4:42, 5:9, 6:1085, 7:2880. This is a test-reference timing, not an end-to-end production performance claim.
- Max force residual **9.99287736e-11 N**; max port-work residual **3.12555158e-19 J**.
- Actual JUCE processBlock RTF: one note **0.242567**, six notes **0.618238**, twelve notes **0.859055**. A4 estimate 441.785 Hz, periodicity 0.998846. Hosted-runner measurements are variable and do not establish acoustic realism.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50002813228/artifacts/17092054957), **71,580,993 bytes**, ZIP SHA-256 `893bc0ca365c79ba2fb9bd20950b82bb6472f33510c422b560ad4ed45d666baf`; expires 2026-12-31.

**Classification: WINDOWS CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.**


## candidate-build-683 — Windows x64 diagnostic — NOT APPROVED FOR LISTENING — 2026-12-17

- Documentation-head source commit: `8864a93ea639424b2c1afe65f3229af665f183bd`; Windows Actions [#683 / run 50007221911](https://github.com/udjd2772/Gameand/actions/runs/50007221911) succeeded; CTest **9/9**.
- Eight-course/full-board 4,096-sample synchronized reference: **1,152.937 ms**, max force residual `9.99287736e-11 N`, max port-work residual `3.12555158e-19 J`, max 7 / mean 6.586914 iterations. Test-only diagnostic.
- Production partitioned course/board work residual remains 2.64140803e-05 J at 1x, 2.64114386e-05 J at 2x, 2.64107791e-05 J at 4x; the measured discrepancy is attributable to the port-velocity mismatch. No conservation pass.
- JUCE processBlock RTF: one-note 0.300635, six-note 0.637182, twelve-note 0.939112. Hosted runner measurement only; twelve-note case near real-time limit. A4 estimate 441.785 Hz, periodicity 0.998846; no acoustic approval implied.
- Profile identifies all-mode bridge-port projection as a major board-side cost: 4-zone 9.30031 us/output sample; 8-zone 10.7178 us/output sample. Preserve FP64 and all 1,083 active modes.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50007221911/artifacts/17094636739), **71,581,027 bytes**, ZIP SHA-256 `215ee2eaef78feb2ddf1aa820c1ba0855659f80a17f98f8cf55f1dc0692dbfb0`; expires 2026-12-31.

**Classification: WINDOWS CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.**


## candidate-build-683 — Windows x64 diagnostic — NOT APPROVED FOR LISTENING — 2026-12-17

- Source commit: `8864a93ea639424b2c1afe65f3229af665f183bd`, branch `physics/soundboard-modal-redesign`.
- Windows Actions [#683 / run 50007221911](https://github.com/udjd2772/Gameand/actions/runs/50007221911): Windows x64/MSVC Standalone/VST3 build succeeded; CTest **9/9**.
- Synchronized 4,096-sample eight-course/full-1,083-mode test reference: **1,152.937 ms**, max force residual **9.99287736e-11 N**, max port-work residual **3.12555158e-19 J**, max iterations 7, mean 6.586914. Hosted-runner timing only; not a production performance claim.
- Production partitioned course/board work residual remains **2.64140803e-05 J** at 1x; the discrepancy is attributed to port-velocity mismatch, so global production conservation is not established.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50007221911/artifacts/17094636739), **71,581,027 bytes**, SHA-256 `215ee2eaef78feb2ddf1aa820c1ba0855659f80a17f98f8cf55f1dc0692dbfb0`; expires 2026-12-31.

**Classification: WINDOWS CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.**


## Candidate build #935 — PENDING / NOT APPROVED

**Date:** 2026-12-18  
**Source commit:** [af54dc9ea15fbc1abdd4ce6e5fd3a02983a904ce](https://github.com/udjd2772/Gameand/commit/af54dc9ea15fbc1abdd4ce6e5fd3a02983a904ce)  
**Branch:** `physics/soundboard-modal-redesign`  
**Windows push run:** [#935 / 50312400721](https://github.com/udjd2772/Gameand/actions/runs/50312400721) — running when recorded.  
**PR counterpart:** [#936 / 50312412199](https://github.com/udjd2772/Gameand/actions/runs/50312412199) — cancelled after the PR branch advanced with documentation-only commits; not a validation result.  
**Documentation policy:** runs [#884](https://github.com/udjd2772/Gameand/actions/runs/50312400680) and [#885](https://github.com/udjd2772/Gameand/actions/runs/50312412180) passed.

This candidate contains the Stage 15 sample-rate-specific orthotropic mode cutoff and additional absolute/relative course-to-board discrete port-work diagnostics. No Windows build/test conclusion or artifact is claimed while run #935 is active. Even if it passes, it remains **NOT APPROVED FOR LISTENING OR MUSICAL USE** pending complete physical/acoustic and user listening acceptance.

Earlier superseded Windows candidates #929–#934 were cancelled while the source commits were being assembled; they did not complete configure/build/test and produced no artifact. Their exact run IDs are listed in the Stage 15 entry in `DEVELOPMENT_LOG.md`.


## Candidate build #951 — PENDING / NOT APPROVED

**Date:** 2026-12-18  
**Source commit:** [cf924add0268616fa8620216db4a37ccf8fe99e7](https://github.com/udjd2772/Gameand/commit/cf924add0268616fa8620216db4a37ccf8fe99e7)  
**Branch:** `physics/soundboard-modal-redesign`  
**Windows push run:** [#951 / 50315637012](https://github.com/udjd2772/Gameand/actions/runs/50315637012) — configure was still running when recorded.  
**Documentation policy:** Push #908 and PR #909 passed; these checks do not establish a Windows build or physics-test result.

Candidate #951 contains the Stage 16 correction that reads exact external/internal board-port velocity in the course work ledger, a small-velocity regression, a corrected low-rate test invariant, and an independent short-plate mode-pruning regression. No Windows build or CTest outcome is claimed while run #951 is active. No artifact is available or claimed. Any eventual runner pass remains an engineering diagnostic only; the candidate is **NOT APPROVED FOR LISTENING OR MUSICAL USE** pending physical/acoustic validation and user listening acceptance.


## Candidate build #960 — FAILED / NO ARTIFACT / NOT APPROVED

**Date:** 2026-12-19  
**Source commit:** [95e2e5c0d497d98502ea6a1e566cf351f82239f0](https://github.com/udjd2772/Gameand/commit/95e2e5c0d497d98502ea6a1e566cf351f82239f0)  
**Branch:** `physics/soundboard-modal-redesign`  
**Windows Push:** [#960 / 50325993452](https://github.com/udjd2772/Gameand/actions/runs/50325993452) — Standalone/VST3 build passed; CTest 19/20, failed six-note real-time gate (RTF 2.07302).  
**Windows PR:** [#961 / 50326005623](https://github.com/udjd2772/Gameand/actions/runs/50326005623) — Standalone/VST3 build passed; CTest 19/20, failed six-note real-time gate (RTF 2.12505).  
**Documentation policy:** Push [#922](https://github.com/udjd2772/Gameand/actions/runs/50325993449) and PR [#923](https://github.com/udjd2772/Gameand/actions/runs/50326005601) passed.  
**Port-work diagnostic:** single-note max relative residual 6.07265e-11; max absolute residual 1.44002e-25 J.  
**16-note gate:** not reached because the six-note test failed.  
**Artifact:** none; artifact collection/upload were skipped after CTest failure.

The Stage 16 direct-velocity correction and small-velocity regression did not by themselves resolve the production port-work failure. The Stage 16 follow-up tightening to 1e-13 did close the single-note work gate, but at excessive multi-note CPU cost. This candidate is a failed diagnostic build, not a product release and **NOT APPROVED FOR LISTENING OR MUSICAL USE**. Superseded runs #958/#959 (50325833514/50325842779) were cancelled and are not counted as validation.


## Candidate build #962 — FAILED / NO ARTIFACT / NOT APPROVED

**Date:** 2026-12-19  
**Source commit:** [56eb338e7716a4cc3899acc5464acff88acd4085](https://github.com/udjd2772/Gameand/commit/56eb338e7716a4cc3899acc5464acff88acd4085)  
**Branch:** `physics/soundboard-modal-redesign`  
**Windows Push:** [#962 / 50328838669](https://github.com/udjd2772/Gameand/actions/runs/50328838669) — Standalone/VST3 build passed; CTest 19/20; six-note RTF 2.73719, maximum iterations 5, maximum work-relative residual 8.13467e-14.  
**Windows PR:** [#963 / 50328849385](https://github.com/udjd2772/Gameand/actions/runs/50328849385) — Standalone/VST3 build passed; CTest 19/20; six-note RTF 2.80936, maximum iterations 5, maximum work-relative residual 8.13467e-14.  
**Single-note work residual:** 1.48246e-15 relative; max absolute 1.00974e-28 J.  
**Profiler:** six-voice isolated course 523.077/535.420 ms; board 333.407/333.476 ms; actual processBlock 2,737.19/2,809.36 ms.  
**16-note gate:** not reached due to six-note failure.  
**Artifacts:** none; collection/upload skipped.

The safeguarded secant method did not meet realtime performance despite excellent discrete work closure. The next candidate avoids copying immutable modal coefficients on every trial replay and strengthens full-render metrics. This candidate is a failed diagnostic build, not a release and **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## Candidate build #964 / #965 — FAILED COMPILATION / NO TESTS / NO ARTIFACT

**Date:** 2026-12-19  
**Source commit:** [579bc09e0cad6d8866075c19766883e6a55eba1f](https://github.com/udjd2772/Gameand/commit/579bc09e0cad6d8866075c19766883e6a55eba1f)  
**Branch:** `physics/soundboard-modal-redesign`  
**Windows Push:** [#964 / 50331768413](https://github.com/udjd2772/Gameand/actions/runs/50331768413) — CMake configure passed; Standalone/VST3 compilation failed (MSVC C2365 and follow-on identifier/member-function errors).  
**Windows PR:** [#965 / 50331781550](https://github.com/udjd2772/Gameand/actions/runs/50331781550) — same compile failure.  
**Documentation policy:** Push [#926](https://github.com/udjd2772/Gameand/actions/runs/50331768397) and PR [#927](https://github.com/udjd2772/Gameand/actions/runs/50331781587) passed.  
**CTest:** skipped; build did not complete.  
**16-note gate:** not reached.  
**Artifacts:** none; build stopped before tests and artifact collection.

The failure is a naming collision between the cumulative failure-counter storage member and its public getter. The follow-up candidate renames the private storage member only; this failed candidate remains in history and is **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## Candidate build #966 / #967 — FAILED 16-NOTE REAL-TIME GATE / NO ARTIFACT

**Date:** 2026-12-19  
**Source commit:** [506c8b5f83b47381d5a47298c89c25750cf11f0d](https://github.com/udjd2772/Gameand/commit/506c8b5f83b47381d5a47298c89c25750cf11f0d)  
**Windows Push:** [#966 / 50332795448](https://github.com/udjd2772/Gameand/actions/runs/50332795448) — compile passed, CTest 19/20; six-note RTF 2.03904; 16-note RTF **4.09483**.  
**Windows PR:** [#967 / 50332807046](https://github.com/udjd2772/Gameand/actions/runs/50332807046) — compile passed, CTest 19/20; six-note RTF 1.69835; 16-note RTF **3.43438**.  
**Six-note solve:** max iterations 5; failed samples 0; max relative work residual 1.00041e-10. Dynamic-state restore and 12-note functional checks passed.  
**16-note gate:** failed (`realtime-factor < 1.0`).  
**Artifacts:** none; skipped after CTest failure.

Stage 20 batches shared soundboard port-map calculations to remove redundant per-note work. This candidate remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## Candidate build #968 — Stage 20 Windows Push — FAILED TEST POLICY / NO ARTIFACT

- **Date:** 2026-12-19
- **Source commit:** [01297cdfd62b035377ec3371650acd247544be58](https://github.com/udjd2772/Gameand/commit/01297cdfd62b035377ec3371650acd247544be58)
- **Actions:** [Windows Push #968 / run 50335743961](https://github.com/udjd2772/Gameand/actions/runs/50335743961)
- **Result:** Windows 2022/MSVC Configure and Standalone/VST3 build succeeded; CTest 19/20. Only the 16-note real-time factor assertion failed.
- **Diagnostics:** one-note render-time 525.928 ms per 48,000 samples; six-note RTF 2.0177; sixteen-note RTF 4.04277; six-note maximum coupling iterations 5, failed samples 0, maximum relative port-work residual 1.00041e-10; 12-note functional test passed.
- **Artifacts:** none; collection/upload/release steps skipped after CTest failure.
- **Status:** runner test failed under the then-active performance gate; timing values are historical only following the user's Stage 21 instruction. Not approved for listening or musical use.

## Candidate build #969 — Stage 20 Windows PR — FAILED TEST POLICY / NO ARTIFACT

- **Date:** 2026-12-19
- **Source commit:** [01297cdfd62b035377ec3371650acd247544be58](https://github.com/udjd2772/Gameand/commit/01297cdfd62b035377ec3371650acd247544be58)
- **Actions:** [Windows PR #969 / run 50335754347](https://github.com/udjd2772/Gameand/actions/runs/50335754347)
- **Result:** Windows 2022/MSVC Configure and Standalone/VST3 build succeeded; CTest 19/20. Only the 16-note real-time factor assertion failed.
- **Diagnostics:** one-note render-time 330.007 ms per 48,000 samples; six-note RTF 1.27368; sixteen-note RTF 2.6018; 12-note functional test passed.
- **Artifacts:** none; collection/upload/release steps skipped after CTest failure.
- **Status:** runner test failed under the then-active performance gate; timing values are historical only following the user's Stage 21 instruction. Not approved for listening or musical use.

## Stage 21 — polyphony functional checks retained; six-/sixteen-note performance gates removed

The current policy excludes wall-clock timing and real-time-factor checks for six and sixteen simultaneous notes. Their actual render paths remain in the processor test, with numerical checks for finite output, no clipping, non-silence, fixed-point convergence, zero failed solve samples, and the existing course/board discrete port-work residual limit. The standalone component timing profiler remains buildable but is no longer automatically executed by CTest. No production-model equations, precision, mode counts, substeps or tolerances changed. Windows validation is pending.


## Candidate build #970 — Stage 21 Windows Push — PASS / ENGINEERING ARTIFACT

- **Date:** 2026-12-19
- **Source commit:** [49bf5bb81f2526b8f21f59f916d1f31481d9c00b](https://github.com/udjd2772/Gameand/commit/49bf5bb81f2526b8f21f59f916d1f31481d9c00b)
- **Actions:** [Windows Push #970 / run 50339160435](https://github.com/udjd2772/Gameand/actions/runs/50339160435)
- **Result:** Windows 2022 / MSVC Configure and Standalone/VST3 build succeeded; CTest **19/19**; artifact collection/upload succeeded.
- **Functional checks:** six-note JUCE render passed (mean/max solve iterations 4.95213/5, failure samples 0, max relative port-work residual 1.00041e-10); twelve-note functional render passed; sixteen-note finite/non-clipping/non-silent render and port-work checks passed (max absolute/relative residual 1.98523e-23 J / 2.55834e-14).
- **Actions artifact:** [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/50339160435/artifacts/17245763997), ID `17245763997`, 72,499,254 bytes, SHA-256 `7ed3c44ebd720b8295d255219d9c80e06c4fcd25955ec1912a8f66354470a1a0`.
- **Status:** CI/build/regressions passed; engineering artifact only; not approved for listening or musical use.

## Candidate build #971 — Stage 21 superseded PR run — CANCELLED / NO ARTIFACT

- **Date:** 2026-12-19
- **Source commit at checkout:** PR merge candidate contained `49bf5bb81f2526b8f21f59f916d1f31481d9c00b`; run was superseded by the later documentation-only PR head `93707f0163d0a2f1d830398869162de6a3652f1e`.
- **Actions:** [Windows PR #971 / run 50339171082](https://github.com/udjd2772/Gameand/actions/runs/50339171082)
- **Result:** cancelled during Configure after the PR head advanced; no Standalone/VST3 build, CTest or artifact was produced.
- **Replacement:** [Windows PR #972 / run 50339515611](https://github.com/udjd2772/Gameand/actions/runs/50339515611), which validated the final PR head.
- **Status:** cancelled duplicate attempt, not a source failure; no listening approval.

## Candidate build #972 — Stage 21 Windows PR — PASS / VERSIONED DIAGNOSTIC RELEASE

- **Date:** 2026-12-19
- **PR head:** [93707f0163d0a2f1d830398869162de6a3652f1e](https://github.com/udjd2772/Gameand/commit/93707f0163d0a2f1d830398869162de6a3652f1e); contains Stage 21 source change `49bf5bb81f2526b8f21f59f916d1f31481d9c00b`.
- **Actions:** [Windows PR #972 / run 50339515611](https://github.com/udjd2772/Gameand/actions/runs/50339515611)
- **Result:** Windows 2022 / MSVC Configure and Standalone/VST3 build succeeded; CTest **19/19**; artifact collection/upload and PR diagnostic Release publication succeeded.
- **Actions artifact:** [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/50339515611/artifacts/17247460167), ID `17247460167`, 72,499,274 bytes, SHA-256 `b4c25f1867aa2570541594cc4612ad36662bb4bf18684d9cf3ef569b8a545aa9`.
- **Versioned Release:** [candidate-build-972](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-972), asset [Gameand-972-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-972/Gameand-972-Windows-x64.zip), release-asset SHA-256 `ce9d843cc23c7a094bba21a8a89f3de4d66c0de68ac52ccac56bd231359ea805`.
- **Functional checks:** six-note solver and work-closure, twelve-note functional render and sixteen-note render/port-work checks passed. No six-/sixteen-note timing or RTF acceptance criteria were used.
- **Status:** CI/build/functional regressions passed. The Release is explicitly **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## Stage 22 — optional course dissipation ledger — PENDING WINDOWS VALIDATION

- **Source:** source/physics/CoupledPianoCourse.h/.cpp, tests/physics/CoupledPianoCourseTests.cpp.
- **Change:** adds opt-in, per-output-sample FP64 trapezoidal estimates of five already-modeled dissipation channels. No physical equations, coefficients, state updates, precision or integration policy were changed.
- **Regression intent:** lossless zero-loss check; positive finite channel checks for a damped trajectory; 1x/2x/4x residual diagnostics without an invented conservation threshold.
- **Status:** Windows x64/MSVC build and CTest pending. Not approved for listening or musical use.


## Candidate builds #974 / #975 — Stage 22 course dissipation ledger — PENDING

- **Date:** 2026-12-19
- **Source:** [commit 8bea9e9f64ecccb0db367e009d5b39a97758f4f9](https://github.com/udjd2772/Gameand/commit/8bea9e9f64ecccb0db367e009d5b39a97758f4f9)
- **Windows Push:** [#974 / run 50343431642](https://github.com/udjd2772/Gameand/actions/runs/50343431642)
- **Windows PR:** [#975 / run 50343442232](https://github.com/udjd2772/Gameand/actions/runs/50343442232)
- **Documentation policy:** Push #938 / run 50343431632 and PR #939 / run 50343442335 are queued.
- **Change:** optional per-output-sample loss estimates for five existing course mechanisms; force/state equations unchanged; lossless/damped/1x-2x-4x numerical regressions added.
- **Status:** Windows x64/MSVC build, CTest and artifact outcomes pending. NOT APPROVED FOR LISTENING OR MUSICAL USE.

## Candidate build #974 — Stage 22 Windows Push — PASS / ENGINEERING ARTIFACT

- **Source:** [8bea9e9f64ecccb0db367e009d5b39a97758f4f9](https://github.com/udjd2772/Gameand/commit/8bea9e9f64ecccb0db367e009d5b39a97758f4f9)
- **Actions:** [Windows Push #974 / run 50343431642](https://github.com/udjd2772/Gameand/actions/runs/50343431642)
- **Result:** Standalone/VST3 build passed, CTest **19/19**.
- **Artifact:** [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/50343431642/artifacts/17248332295), ID `17248332295`, 72,507,387 bytes, SHA-256 `47821940922e426ea8b6943d093150b9de2c883b743fa91804b986aa01f6dbba`.
- **Energy note:** five dissipation channels measured positive/finite. 1x/2x/4x balance residuals `1.83129633e-4` / `1.83280109e-4` / `1.83322597e-4 J`; no global closure claim. Not approved for listening.

## Candidate build #975 — Stage 22 superseded PR run — CANCELLED / NO ARTIFACT

- **Actions:** [Windows PR #975 / run 50343442232](https://github.com/udjd2772/Gameand/actions/runs/50343442232)
- **Result:** cancelled during Configure after documentation-only PR-head update; no compilation, CTest or artifact.
- **Replacement:** [Windows PR #976 / run 50343691232](https://github.com/udjd2772/Gameand/actions/runs/50343691232). This was a superseded duplicate attempt, not a source failure.

## Candidate build #976 — Stage 22 Windows PR — PASS / DIAGNOSTIC RELEASE

- **PR head:** [9317bf3121325b5e54de8f9353fb5f931c2c5bce](https://github.com/udjd2772/Gameand/commit/9317bf3121325b5e54de8f9353fb5f931c2c5bce); contains Stage 22 source change `8bea9e9f64ecccb0db367e009d5b39a97758f4f9`.
- **Actions:** [Windows PR #976 / run 50343691232](https://github.com/udjd2772/Gameand/actions/runs/50343691232)
- **Result:** Standalone/VST3 build passed, CTest **19/19**, package and diagnostic Release publication passed.
- **Actions artifact:** [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/50343691232/artifacts/17246499944), ID `17246499944`, 72,507,429 bytes, SHA-256 `7658438728ab17c4e4fb12d14aaf2e865ad3a3923bfce7dc630672f896439e31`.
- **Release:** [candidate-build-976](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-976), [Gameand-976-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-976/Gameand-976-Windows-x64.zip), asset SHA-256 `2d2d0514aba85da9572251a86601a605b867ac4c6a8097659b487cd07ffa75a2`.
- **Energy note:** five loss channels positive/finite; the 1x/2x/4x residual does not converge, so global energy closure remains unproven. Not approved for listening.
## Stage 23 — split impact/free-flight energy residual diagnostic — PENDING WINDOWS VALIDATION

- **Change:** test-only modification to `tests/physics/CoupledPianoCourseTests.cpp`.
- **Diagnostic:** split the Stage 22 total dissipation audit into impact/contact and post-separation free-flight energy balances; record no-force contact separation sample count and residual geometric hammer half-width.
- **Purpose:** isolate contact-force conjugacy/separation-energy effects from the damping-work quadrature residual.
- **Production changes:** none. No physics equation, parameter, FP64 arithmetic, mode/substep budget, or acceptance threshold changed.
- **Status:** Windows x64/MSVC CTest pending. Not approved for listening or musical use.
## Candidate build #978 — Stage 23 Windows Push — PASS / ENGINEERING ARTIFACT

- **Source:** [84a39a247abea5a67ad72f8bab4805ceb1657c31](https://github.com/udjd2772/Gameand/commit/84a39a247abea5a67ad72f8bab4805ceb1657c31)
- **Actions:** [Windows Push #978 / run 50347535731](https://github.com/udjd2772/Gameand/actions/runs/50347535731)
- **Result:** Windows x64/MSVC Standalone/VST3 build and CTest **19/19** passed.
- **Artifact:** [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/50347535731/artifacts/17248954154), ID `17248954154`, SHA-256 `e3d104e9cb1639dc11c4d98e594e85b9b3600d73043e49bce90bc91caa470415`.
- **Energy diagnostic:** impact residual `1.83372346e-4 / 1.83365278e-4 / 1.83356135e-4 J`; free-flight residual `-2.42715051e-7 / -8.51713003e-8 / -3.35389991e-8 J` (1x/2x/4x). No global energy closure claim; not approved for listening.

## Candidate build #979 — Stage 23 Windows PR — PASS / DIAGNOSTIC RELEASE

- **PR head:** `84a39a247abea5a67ad72f8bab4805ceb1657c31`.
- **Actions:** [Windows PR #979 / run 50347547473](https://github.com/udjd2772/Gameand/actions/runs/50347547473)
- **Result:** Windows x64/MSVC Standalone/VST3 build and CTest **19/19** passed; artifact upload and diagnostic Release publication succeeded.
- **Artifact:** [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/50347547473/artifacts/17249592837), ID `17249592837`, SHA-256 `7cc617ccedac5ab30611c8d792bb9411f43d6fd3aaf1644f361018774cade53d`.
- **Release:** [candidate-build-979](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-979), asset [Gameand-979-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-979/Gameand-979-Windows-x64.zip), asset SHA-256 `6d54c2b3b880f76fb63565fa60cb2ac6a3a46934c9badbe30a5eeadac460e048`.
- **Energy diagnostic:** same impact/free-flight residual split as #978. Not approved for listening.

## Stage 24 — signed hammer-contact energy mismatch audit — PENDING WINDOWS VALIDATION

- **Source:** `source/physics/CoupledPianoCourse.h/.cpp`, `tests/physics/CoupledPianoCourseTests.cpp`.
- **Change:** opt-in signed audit of finite-patch modal-force mismatch, unilateral/clamped-force mismatch and felt compression potential removed at contact separation. These are not dissipated work.
- **Regression:** reports explained and unexplained impact residual at 1x/2x/4x, keeps the Stage 23 free-flight residual output, and checks dynamic-state restore for the new audit snapshot.
- **Production mechanics:** unchanged. No equation, parameter, precision, mode/substep budget or acceptance threshold changed.
- **Status:** Windows x64/MSVC build and CTest pending; not approved for listening or musical use.
## Candidate build #980 — Stage 24 initial Windows Push — FAILED COMPILE / NO ARTIFACT

- **Source:** [301cb76b00aee2e1dbfa768af3266af3b9bced64](https://github.com/udjd2772/Gameand/commit/301cb76b00aee2e1dbfa768af3266af3b9bced64)
- **Actions:** [Windows Push #980 / run 50350760600](https://github.com/udjd2772/Gameand/actions/runs/50350760600)
- **Result:** Configure succeeded; Standalone/VST3 failed with MSVC C2365 getter/backing-field collision and C3493/C2065 missing `this` capture for `stepSeconds`.
- **CTest:** skipped. **Artifacts:** none.
- **Follow-up:** rename private snapshot field and restore `[this]` capture; corrected Windows validation pending.

## Candidate build #981 — Stage 24 initial Windows PR — FAILED COMPILE / NO ARTIFACT

- **Source:** [301cb76b00aee2e1dbfa768af3266af3b9bced64](https://github.com/udjd2772/Gameand/commit/301cb76b00aee2e1dbfa768af3266af3b9bced64)
- **Actions:** [Windows PR #981 / run 50350771327](https://github.com/udjd2772/Gameand/actions/runs/50350771327)
- **Result:** Configure succeeded; Standalone/VST3 failed with the same MSVC C2365 getter/backing-field collision and missing `[this]` capture.
- **CTest:** skipped. **Artifacts:** none.
- **Follow-up:** rename private snapshot field and restore `[this]` capture; corrected Windows validation pending.
## Candidate build #982 — Stage 24 corrected-source Push — FAILED CTEST / NO ARTIFACT

- **Source:** [700848166fb1ed8d330df13f30671d061b301f9a](https://github.com/udjd2772/Gameand/commit/700848166fb1ed8d330df13f30671d061b301f9a)
- **Actions:** [Windows Push #982 / run 50351649522](https://github.com/udjd2772/Gameand/actions/runs/50351649522)
- **Result:** Configure and Standalone/VST3 build succeeded; CTest **18/19**. The single failure was the Stage 24 course dissipation audit validity check.
- **Cause:** the test required the signed `U_before - U_after` felt-potential branch-change term to be positive. It must remain signed and is not dissipated work.
- **Artifacts:** none; CTest failure skipped artifact collection.
- **Follow-up:** remove the positive-only assertion, retain finite-value checking and print signed audit terms on failure.

## Candidate build #983 — Stage 24 corrected-source PR — FAILED CTEST / NO ARTIFACT

- **Source:** [700848166fb1ed8d330df13f30671d061b301f9a](https://github.com/udjd2772/Gameand/commit/700848166fb1ed8d330df13f30671d061b301f9a)
- **Actions:** [Windows PR #983 / run 50351663500](https://github.com/udjd2772/Gameand/actions/runs/50351663500)
- **Result:** Configure and Standalone/VST3 build succeeded; CTest **18/19**. The single failure matched Push #982's signed-potential positivity assumption.
- **Artifacts:** none; CTest failure skipped artifact collection.
- **Follow-up:** remove the positive-only assertion, retain finite-value checking and print signed audit terms on failure.
## Candidate build #984 — Stage 24 Windows Push — PASS / ENGINEERING ARTIFACT

- **Source/test head:** [a9e42f54ff0943c2c4671e6a924494ca5e64d5d8](https://github.com/udjd2772/Gameand/commit/a9e42f54ff0943c2c4671e6a924494ca5e64d5d8)
- **Actions:** [Windows Push #984 / run 50353305936](https://github.com/udjd2772/Gameand/actions/runs/50353305936)
- **Result:** Windows x64/MSVC Configure and Standalone/VST3 build passed; CTest **19/19**; artifact collection/upload passed.
- **Artifact:** [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/50353305936/artifacts/17253350031), ID `17253350031`, size `72,514,665` bytes, SHA-256 `2200eea4cbcf1a28dc40d59d911b2ed1a1364e90e521fcec9d13acd3e07ab02b`.
- **Contact audit:** impact residual `1.83372346e-4 / 1.83365278e-4 / 1.83356135e-4 J`; unexplained remainder `-3.63630553e-8 / -4.54023073e-9 / 1.13884658e-9 J` (1x/2x/4x).
- **Status:** build/regressions passed; engineering artifact only; not approved for listening or musical use.

## Candidate build #985 — Stage 24 Windows PR — PASS / VERSIONED DIAGNOSTIC RELEASE

- **PR head:** `a9e42f54ff0943c2c4671e6a924494ca5e64d5d8`.
- **Actions:** [Windows PR #985 / run 50353314985](https://github.com/udjd2772/Gameand/actions/runs/50353314985)
- **Result:** Windows x64/MSVC Configure, Standalone/VST3, CTest **19/19**, artifact upload and diagnostic Release publication passed.
- **Actions artifact:** [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/50353314985/artifacts/17251848381), ID `17251848381`, size `72,514,712` bytes, SHA-256 `e6190ef000dc046822efc3b6135e8053617342712132e4fc6eddf47e666bd455`.
- **Versioned Release:** [candidate-build-985](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-985), asset [Gameand-985-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-985/Gameand-985-Windows-x64.zip), asset SHA-256 `57d260a1ab03e21d08dd358c91574fe6ec131777793c15defa5227e61226d04a`.
- **Contact audit:** same signed 1x/2x/4x audit values as Push #984; unexplained impact residual decreases to `1.13884658e-9 J` at 4x.
- **Status:** CI/build/regressions passed; this is an engineering diagnostic release, not approved for listening or musical use.

## Candidate build #986 — Stage 24 Windows PR — PASS / ENGINEERING DIAGNOSTIC

- **Source:** `7022d80dd0488f2b051a4ae8db53a9cdb0458386`.
- **Actions:** [Windows PR #986 / run 50355342656](https://github.com/udjd2772/Gameand/actions/runs/50355342656).
- **Result:** Windows x64/MSVC Configure, Standalone/VST3 build, CTest **19/19**, artifact upload and diagnostic Release publication passed.
- **Actions artifact:** [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/50355342656/artifacts/17251744576), artifact ID `17251744576`, size `72,516,150` bytes.
- **Versioned Release:** [candidate-build-986](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-986), asset [Gameand-986-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-986/Gameand-986-Windows-x64.zip), SHA-256 `a3d3b6c88369fb12df39b548dff8ac5e5acaeb8a71f42e264b440fc655ce2707`.
- **Status:** the build confirms only the named engineering regressions. No physical/acoustic calibration or listening approval; NOT APPROVED FOR LISTENING OR MUSICAL USE.

## Candidate build #987 — Stage 25 Windows Push — PENDING

- **Source:** `61e45665413f1b03510a4163e12342a6c3069487`, branch `physics/soundboard-modal-redesign`.
- **Actions:** [Windows Push #987 / run 50497020115](https://github.com/udjd2772/Gameand/actions/runs/50497020115).
- **Result at record time:** Configure in progress; Standalone/VST3 build, CTest, artifact and Release steps pending.
- **Targeted regression:** production-size 8x6 plate, 252 full / 140 free DOFs, all 48 generalized eigenpairs; maximum relative residual < `2e-6`, mass-norm error < `2e-7`, off-diagonal M-inner product < `2e-7`.
- **Artifact/Release:** not yet available. Do not infer that an artifact will exist.
- **Status:** PENDING / NOT APPROVED FOR LISTENING OR MUSICAL USE.

## Candidate build #988 — Stage 25 Windows PR — PENDING

- **Source:** `61e45665413f1b03510a4163e12342a6c3069487`, branch `physics/soundboard-modal-redesign`, PR #4.
- **Actions:** [Windows PR #988 / run 50497023220](https://github.com/udjd2772/Gameand/actions/runs/50497023220).
- **Result at record time:** Configure in progress; Standalone/VST3 build, CTest, artifact and diagnostic Release steps pending.
- **Targeted regression:** identical production-size 48-mode generalized-eigenbasis assertions as candidate #987.
- **Artifact/Release:** not yet available. Do not infer that an artifact will exist.
- **Status:** PENDING / NOT APPROVED FOR LISTENING OR MUSICAL USE.


## Stage 25 superseding Actions outcomes — 2026-12-19

These final results supersede the earlier pending snapshots; those entries remain as historical launch-time status.
- Candidate #987 / Push run 50497020115, source 61e45665413f1b03510a4163e12342a6c3069487: Configure passed; Standalone/VST3 build cancelled while running after branch update; CTest/artifact skipped. No artifact.
- Candidate #988 / PR run 50497023220, same source: Configure cancelled after PR-head update; build/CTest/artifact skipped. No artifact.
- Candidate #989 / PR run 50497153638, source de15ed02a7711d6b3abf0796e5c070079182da10: Configure cancelled after source correction; build/CTest/artifact skipped. No artifact.
- Candidate #990 / Push run 50497281710, source df0fb85fd76a4f5cd6f3ed12b119578c297e865c: Configure and Standalone/VST3 passed; CTest **18/19**, one failure at production 48-mode generalized residual assertion; artifact and Release skipped.
- Candidate #991 / PR run 50497287008, same source: Configure and Standalone/VST3 passed; CTest **18/19**, same failure; artifact and Release skipped.
- Unit mass norm and pairwise mass orthogonality passed; actual maximum residual was not printed. Do not weaken the limit until the numerical miss is measured.
- Documentation policy Push #958 / run 50497281641 and PR #959 / run 50497287007 passed; these are not binary validation.
