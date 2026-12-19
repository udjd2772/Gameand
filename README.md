# Gameand — Physical Modeling Piano

> **Engineering knowledge base:** [Documentation index](docs/INDEX.md). Research, architecture, development history, test evidence, corrections and release records are maintained under `docs/`. Mandatory contributor/agent rules: [AGENTS.md](AGENTS.md).

> **BINARY RELEASE BOARD — persistent project announcement**
>
> The table below is the canonical, cumulative list of downloadable Windows builds. New tagged releases are published to [GitHub Releases](https://github.com/udjd2772/Gameand/releases), and older versions remain listed there rather than being overwritten.
>
> | Version / build | Date | Status | Download / record |
> |---|---:|---|---|
> | Candidate build `#986` | 2026-12-19 | **WINDOWS CI PASS — Standalone/VST3, CTest 19/19, ZIP + diagnostic Release; NOT APPROVED FOR LISTENING** | [PR run #986](https://github.com/udjd2772/Gameand/actions/runs/50355342656) · [candidate Release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-986) · [ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/50355342656/artifacts/17251744576) · [source commit](https://github.com/udjd2772/Gameand/commit/7022d80dd0488f2b051a4ae8db53a9cdb0458386) |
> | Candidate build `#987` | 2026-12-19 | **CANCELLED — superseded during Standalone/VST3 build; no tests or artifact** | [Push run #987](https://github.com/udjd2772/Gameand/actions/runs/50497020115) · [source commit](https://github.com/udjd2772/Gameand/commit/61e45665413f1b03510a4163e12342a6c3069487) |
> | Candidate build `#988` | 2026-12-19 | **CANCELLED during Configure after PR-head update; no build/test/artifact** | [PR run #988](https://github.com/udjd2772/Gameand/actions/runs/50497023220) · [source commit](https://github.com/udjd2772/Gameand/commit/61e45665413f1b03510a4163e12342a6c3069487) |
> | Candidate build `#989` | 2026-12-19 | **CANCELLED during Configure after documentation-only PR-head update; no build/test/artifact** | [PR run #989](https://github.com/udjd2772/Gameand/actions/runs/50497153638) · [corrected source](https://github.com/udjd2772/Gameand/commit/df0fb85fd76a4f5cd6f3ed12b119578c297e865c) |
> | Candidate build `#990` | 2026-12-19 | **FAILED CTest 18/19 — production 48-mode eigenpair residual gate; no artifact; NOT APPROVED** | [Push run #990](https://github.com/udjd2772/Gameand/actions/runs/50497281710) · [source](https://github.com/udjd2772/Gameand/commit/df0fb85fd76a4f5cd6f3ed12b119578c297e865c) |
> | Candidate build `#991` | 2026-12-19 | **FAILED CTest 18/19 — same production 48-mode eigenpair residual gate; no artifact; NOT APPROVED** | [PR run #991](https://github.com/udjd2772/Gameand/actions/runs/50497287008) · [source](https://github.com/udjd2772/Gameand/commit/df0fb85fd76a4f5cd6f3ed12b119578c297e865c) |
> | Candidate build `#968` | 2026-12-19 | **FAILED CTest 19/20 — old 16-note timing gate; no artifact; NOT APPROVED** | [Push run #968](https://github.com/udjd2772/Gameand/actions/runs/50335743961) · [source commit](https://github.com/udjd2772/Gameand/commit/01297cdfd62b035377ec3371650acd247544be58) |
> | Candidate build `#969` | 2026-12-19 | **FAILED CTest 19/20 — old 16-note timing gate; no artifact; NOT APPROVED** | [PR run #969](https://github.com/udjd2772/Gameand/actions/runs/50335754347) · [source commit](https://github.com/udjd2772/Gameand/commit/01297cdfd62b035377ec3371650acd247544be58) |
> | Candidate build `#970` | 2026-12-19 | **WINDOWS CI PASS — Standalone/VST3, CTest 19/19, ZIP uploaded; NOT APPROVED FOR LISTENING** | [Push run #970](https://github.com/udjd2772/Gameand/actions/runs/50339160435) · [ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/50339160435/artifacts/17245763997) · [source commit](https://github.com/udjd2772/Gameand/commit/49bf5bb81f2526b8f21f59f916d1f31481d9c00b) |
> | Candidate build `#971` | 2026-12-19 | **CANCELLED during Configure after PR-head update; no build/test/artifact; superseded by #972** | [PR run #971](https://github.com/udjd2772/Gameand/actions/runs/50339171082) · [latest PR validation #972](https://github.com/udjd2772/Gameand/actions/runs/50339515611) |
> | Candidate build `#972` | 2026-12-19 | **WINDOWS CI PASS — Standalone/VST3, CTest 19/19, ZIP + diagnostic Release published; NOT APPROVED FOR LISTENING** | [PR run #972](https://github.com/udjd2772/Gameand/actions/runs/50339515611) · [candidate Release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-972) · [ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/50339515611/artifacts/17247460167) · [PR-head commit](https://github.com/udjd2772/Gameand/commit/93707f0163d0a2f1d830398869162de6a3652f1e) |
> | Candidate build `#974` | 2026-12-19 | **WINDOWS CI PASS — Standalone/VST3, CTest 19/19, ZIP uploaded; energy-balance residual remains; NOT APPROVED** | [Push run #974](https://github.com/udjd2772/Gameand/actions/runs/50343431642) · [ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/50343431642/artifacts/17248332295) · [source commit](https://github.com/udjd2772/Gameand/commit/8bea9e9f64ecccb0db367e009d5b39a97758f4f9) |
> | Candidate build `#975` | 2026-12-19 | **CANCELLED during Configure after PR-head documentation sync; no test/artifact; superseded by #976** | [PR run #975](https://github.com/udjd2772/Gameand/actions/runs/50343442232) · [replacement #976](https://github.com/udjd2772/Gameand/actions/runs/50343691232) |
> | Candidate build `#976` | 2026-12-19 | **WINDOWS CI PASS — Standalone/VST3, CTest 19/19, ZIP + diagnostic Release; energy-balance residual remains; NOT APPROVED** | [PR run #976](https://github.com/udjd2772/Gameand/actions/runs/50343691232) · [candidate Release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-976) · [ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/50343691232/artifacts/17246499944) · [PR head](https://github.com/udjd2772/Gameand/commit/9317bf3121325b5e54de8f9353fb5f931c2c5bce) |
> | Candidate build `#978` | 2026-12-19 | **WINDOWS CI PASS — Stage 23 impact/free-flight diagnostic, CTest 19/19, ZIP uploaded; energy closure open; NOT APPROVED** | [Push run #978](https://github.com/udjd2772/Gameand/actions/runs/50347535731) · [ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/50347535731/artifacts/17248954154) · [source commit](https://github.com/udjd2772/Gameand/commit/84a39a247abea5a67ad72f8bab4805ceb1657c31) |
> | Candidate build `#979` | 2026-12-19 | **WINDOWS CI PASS — Stage 23 impact/free-flight diagnostic, CTest 19/19, ZIP + diagnostic Release; energy closure open; NOT APPROVED** | [PR run #979](https://github.com/udjd2772/Gameand/actions/runs/50347547473) · [candidate Release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-979) · [ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/50347547473/artifacts/17249592837) |
> | Candidate build `#980` | 2026-12-19 | **FAILED Standalone/VST3 compile — getter/backing-field collision and missing lambda capture; no CTest/artifact** | [Push run #980](https://github.com/udjd2772/Gameand/actions/runs/50350760600) · [source commit](https://github.com/udjd2772/Gameand/commit/301cb76b00aee2e1dbfa768af3266af3b9bced64) |
> | Candidate build `#981` | 2026-12-19 | **FAILED Standalone/VST3 compile — same two Stage 24 source errors; no CTest/artifact** | [PR run #981](https://github.com/udjd2772/Gameand/actions/runs/50350771327) · [source commit](https://github.com/udjd2772/Gameand/commit/301cb76b00aee2e1dbfa768af3266af3b9bced64) |
> | Candidate build `#982` | 2026-12-19 | **Windows compile PASS; CTest 18/19 — signed potential diagnostic incorrectly constrained positive; no artifact** | [Push run #982](https://github.com/udjd2772/Gameand/actions/runs/50351649522) · [source commit](https://github.com/udjd2772/Gameand/commit/700848166fb1ed8d330df13f30671d061b301f9a) |
> | Candidate build `#983` | 2026-12-19 | **Windows compile PASS; CTest 18/19 — same signed potential diagnostic assertion; no artifact** | [PR run #983](https://github.com/udjd2772/Gameand/actions/runs/50351663500) · [source commit](https://github.com/udjd2772/Gameand/commit/700848166fb1ed8d330df13f30671d061b301f9a) |
> | Candidate build `#984` | 2026-12-19 | **WINDOWS CI PASS — corrected Stage 24 contact audit, Standalone/VST3, CTest 19/19, ZIP uploaded; NOT APPROVED FOR LISTENING** | [Push run #984](https://github.com/udjd2772/Gameand/actions/runs/50353305936) · [ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/50353305936/artifacts/17253350031) · [source commit](https://github.com/udjd2772/Gameand/commit/a9e42f54ff0943c2c4671e6a924494ca5e64d5d8) |
> | Candidate build `#985` | 2026-12-19 | **WINDOWS CI PASS — Stage 24 contact audit, Standalone/VST3, CTest 19/19, ZIP + diagnostic Release; NOT APPROVED FOR LISTENING** | [PR run #985](https://github.com/udjd2772/Gameand/actions/runs/50353314985) · [candidate Release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-985) · [ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/50353314985/artifacts/17251848381) |
> | `v0.1.0-alpha.1` | 2026-12-15 | **WITHDRAWN** — produced loud electronic noise, not a recognizable piano tone; do not use | [Release history](RELEASES.md) · [original build run](https://github.com/udjd2772/Gameand/actions/runs/49528779208) |
> | Windows CI build `#48` | 2026-12-15 | **FAILED — runner completed build/tests, but no acceptable piano sound was established; engineering artifact has no user value** | [Actions run and artifact](https://github.com/udjd2772/Gameand/actions/runs/49534549086) |
> | Windows CI build `#49543144055` | 2026-12-15 | **WITHDRAWN — user listening test reports electronic noise again; do not use as a piano instrument** | [Actions run and historical artifact record](https://github.com/udjd2772/Gameand/actions/runs/49543144055) |
>
 > **Release policy:** no intermediate build is approved or called successful. All binaries remain failed/diagnostic artifacts until the final version is completed and accepted. Preserve history; do not market or recommend interim builds.

A Windows-first, sample-free acoustic piano research synthesizer. Audible tones are intended to be generated by physical models, not recorded piano samples, sample banks, or prerecorded wavetables.

## Latest engineering build announcement — candidate #671

**Windows x64/MSVC CI: PASS · Physical/acoustic acceptance: NOT APPROVED**

- Source: `bc3389115369e39041e370d707639d580f255eb6` on `physics/soundboard-modal-redesign`
- Actions: [Windows build and test run #671](https://github.com/udjd2772/Gameand/actions/runs/49998514468)
- Release: [candidate-build-671](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-671)
- Artifact: [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49998514468/artifacts/17090975509)
- Artifact SHA-256: `95b05644743a982ca81682b2e5f56e084d88e9216ee861d00e4f66ac3eb26a57`
- Standalone/VST3 build and CTest 9/9 passed. Actual JUCE processBlock RTF: one note 0.203252, six notes 0.398335, twelve notes 0.556590; A4 estimate 441.785 Hz / periodicity 0.998846.

**Important:** this build verifies a test-only correction separating literature measurements from different piano models; no production sound physics changed. Production course/soundboard coupling remains sample-held and its work residual remains 2.64140803e-05 J at 1x. The synchronized 8-port reference is test-only, not a production conservation proof. FP64 and all 1,083 soundboard modes remain enabled. This is a diagnostic build, not an approved piano instrument.

See [current status](docs/STATUS.md), [candidate #671 release record](docs/RELEASES.md), and [soundboard regime redesign](docs/SOUNDBOARD_REGIME_REDESIGN_2026-12-17.md).

## Latest engineering build announcement — candidate #473

**Windows CI: PASS · Physical/acoustic acceptance: NOT APPROVED**

- Version: `candidate-build-473`
- Source: `29cd3a945fcb50db15baf24513934aba6d4ef0a5`
- Actions: [Windows run #473](https://github.com/udjd2772/Gameand/actions/runs/49909671489)
- Versioned diagnostic Release: [candidate-build-473](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-473)
- Download: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49909671489/artifacts/17052185699)
- Artifact size: 71,562,724 bytes · SHA-256: `c7ea1043203113e7f1ac857044c34547a92de8b92e737d10ec769719c7f3dcfa`
- Result: Windows 2022/MSVC Standalone and VST3 built; CTest 9/9 passed; A4 estimate 441.887 Hz / periodicity 0.998831; 12-note RTF diagnostics 0.6095 and 0.6320.

**Important:** #473 predates the latest substep-averaged bridge-reaction source change. Its successful runner result does not validate that newer code. The current source/test revision is `d8f91984d315633fbbf2fb3df41b62b575373cf4`; Windows validation is running in [#477](https://github.com/udjd2772/Gameand/actions/runs/49911307246) and the PR validation for the docs-updated head is [#479](https://github.com/udjd2772/Gameand/actions/runs/49911455283).

**Product verdict: NOT APPROVED FOR LISTENING OR MUSICAL USE.** The engine remains physically and acoustically uncalibrated; global course/board energy conservation and explicit listening acceptance remain open. CI success is not evidence of a finished piano instrument.

Full development and research records are maintained in [PR #4](https://github.com/udjd2772/Gameand/pull/4) on branch `physics/soundboard-modal-redesign`:
- [Development log](https://github.com/udjd2772/Gameand/blob/physics/soundboard-modal-redesign/docs/DEVELOPMENT_LOG.md)
- [Engineering report](https://github.com/udjd2772/Gameand/blob/physics/soundboard-modal-redesign/docs/ENGINEERING_REPORT_2026-12-17.md)
- [Research register](https://github.com/udjd2772/Gameand/blob/physics/soundboard-modal-redesign/docs/RESEARCH.md)
- [Production coupling audit](https://github.com/udjd2772/Gameand/blob/physics/soundboard-modal-redesign/docs/PRODUCTION_COUPLING_AUDIT_2026-12-17.md)
- [Release history](https://github.com/udjd2772/Gameand/blob/physics/soundboard-modal-redesign/docs/RELEASES.md)

## Current status — ALL BUILDS AND DEVELOPMENT ATTEMPTS FAILED UNTIL FINAL VERSION\n\n**No build, test run, implementation stage, or intermediate result is to be recorded as successful.** CI status may be retained solely as diagnostic metadata. The only success criterion is a final Windows application/plugin that passes independent physical validation and the user's listening acceptance.

**There is no approved listening build.** The latest spatial-modal test build only has runner-reported compile/test completion, but the user reports that the output has reverted to electronic noise. It is therefore withdrawn as an instrument build. Compilation, finite-output checks, and simple periodicity checks have no acceptance value without a final, acoustically validated piano.

The current reduced modal-string / 12-mode plate signal path is no longer accepted as the foundation for incremental tone shaping. The physical engine is being redesigned from the single-string subsystem upward, with energy-consistent hammer/string contact, measured or defensible string parameters, two-way bridge mobility, soundboard dynamics, and acoustic radiation treated as coupled physical systems.

- [All versioned binary releases](https://github.com/udjd2772/Gameand/releases)
- [Latest Windows GitHub Actions runs](https://github.com/udjd2772/Gameand/actions)
- [통합 개발·연구·시행착오 기록](docs/DEVELOPMENT_LOG.md)\n- [Development status](docs/STATUS.md)
- [Research review](docs/RESEARCH.md)\n- [Architecture and model details](docs/ARCHITECTURE.md)
- [Release history and withdrawn builds](RELEASES.md)

## Targets
- Windows standalone piano application
- VST3 instrument plugin
- MIDI 1.0 and 88-key performance
- All build, test, and packaging work runs on GitHub-hosted Windows runners only. No local builds are part of acceptance.

## Research and validation policy

See [docs/RESEARCH.md](docs/RESEARCH.md) and [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). A successful compile is not proof of a piano sound. A new listening build must pass numerical, energy/stability, spectral-envelope, decay, and register tests, followed by listening review demonstrating a recognizable piano tone with plausible attack and decay.

No recorded piano audio, multisamples, SoundFonts, prerecorded wavetables, or convolution impulse responses may be used as musical tone sources.

## License
The project is intended to use GPL-3.0-or-later with JUCE under its compatible open-source terms. Third-party notices must be maintained.


## Latest Windows diagnostic candidate — 2026-12-16

**Candidate #359 — CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.** Windows 2022/MSVC Standalone + VST3 compiled and all 8/8 CTest suites passed. The 12-note processor gate measured 0.76859× realtime. This is a runner performance result, not evidence of acoustic-piano realism.

- [Windows Actions #359 and artifact](https://github.com/udjd2772/Gameand/actions/runs/49810140301)
- [Diagnostic ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/49810140301/artifacts/17007576015)
- [Active engineering PR #4](https://github.com/udjd2772/Gameand/pull/4)
- [Production bridge-port/soundboard regime audit](https://github.com/udjd2772/Gameand/blob/physics/soundboard-modal-redesign/docs/BRIDGE_PORT_AUDIT_2026-12-16.md)

No listening approval or acoustic validation is claimed. The artifact is an Actions artifact, not a published GitHub Release.


## Latest completed Windows candidate #362 — 2026-12-16

Windows 2022/MSVC Standalone + VST3 compiled and **8/8 CTest suites passed**. The external shared-board port energy regression matched its expected 0.24 J spring energy. The twelve-note processor gate measured 0.785525× realtime. This is an engineering diagnostic candidate, not an acoustically validated or listening-approved instrument.

- [Actions #362 and Windows artifact](https://github.com/udjd2772/Gameand/actions/runs/49812807150)
- [Download diagnostic ZIP](https://github.com/udjd2772/Gameand/actions/runs/49812807150/artifacts/17006739947)
- [Active engineering PR #4](https://github.com/udjd2772/Gameand/pull/4)
- [Bridge-port/soundboard audit](https://github.com/udjd2772/Gameand/blob/physics/soundboard-modal-redesign/docs/BRIDGE_PORT_AUDIT_2026-12-16.md)

Candidate #366 is validating the per-mode soundboard mobility damping correction; it remains pending. No acoustic or listening approval is claimed.


## Output-format requirement — 2026-12-16

Required selectable standalone output settings: **44.1 / 48 / 96 / 192 kHz** and **16 / 24 / 32 bit**. These controls are not yet implemented or verified. The VST3 plugin follows its DAW host's sample rate and float32 processing format; it cannot independently change the DAW's hardware output format. Standalone device negotiation and final PCM conversion must be implemented and tested before claiming support.

Latest diagnostic candidate #385 failed: [Windows Actions #385](https://github.com/udjd2772/Gameand/actions/runs/49828809465). Compilation passed, but CTest was 7/8 because the 384 kHz processor smoke test was silent. No artifact was uploaded. **No approved listening build.**


## Latest Windows diagnostic candidate #386 — PENDING

[Actions #386](https://github.com/udjd2772/Gameand/actions/runs/49830855233) tests the float32 processor path at 44.1/48/96/192 kHz. Windows build and CTest are still running. No artifact or listening approval is available yet.


## Current engineering state — 2026-12-17

**FAILED / NOT APPROVED.** The latest checked source branch contains the coupled hammer/string course and reciprocal sample-held port to a shared 1,083-mode soundboard. This is still a reduced, incompletely calibrated model. Windows Actions #392 compiled Standalone/VST3 but failed CTest 7/8: the twelve-note render exceeded real time (RTF 1.13255), so no diagnostic artifact was uploaded. The new modeling audit and remaining physical validation gates are recorded in [docs/ENGINEERING_REPORT_2026-12-17.md](docs/ENGINEERING_REPORT_2026-12-17.md).

The supported product targets remain user-selected 44.1/48/96/192/384 kHz, integer PCM 16/24/32-bit and float32/float64 output, and 32/64/128/256/384 polyphony (default 128). No automatic quality or capacity reduction is used. These targets are not a claim of maximum-setting real-time performance or verified Windows device negotiation.

## Latest Windows diagnostic candidate — #424 (2026-12-17)

**CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.** Windows x64/MSVC Standalone and VST3 compiled; CTest 9/9 passed. Actual JUCE 12-note render: 827.338 ms / RTF 0.827338 (repeat diagnostic 0.828843). A4 estimate 441.887 Hz, periodicity 0.998831. The isolated 12-voice profile measured course 903.222 ms and board 532.922 ms for one second at 48 kHz; this is not closed-loop timing. The soundboard remains uncalibrated and no acoustic/listening acceptance is claimed.

- Actions: [#424](https://github.com/udjd2772/Gameand/actions/runs/49880263535)
- Versioned diagnostic prerelease: [candidate-build-424](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-424)
- Windows ZIP artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49880263535/artifacts/17036884172)
- SHA-256: `88e0a10d8ca2e9d9a1633968363aacbf972052168ebcfc09a0e5c0811c83570e`

The prior #392 status above is historical and superseded by this #424 result. A single real-time pass is not a robust performance margin; repeat measurements and acoustic validation remain required.

## Latest Windows diagnostic candidate — #425 (2026-12-17)

**CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.** Windows x64/MSVC Standalone/VST3 compiled; CTest 9/9 passed. Actual JUCE 12-note render: 637.818 ms / RTF 0.637818. A4 estimate 441.887 Hz, periodicity 0.998831. Isolated 12-voice profile: course 722.806 ms and board 359.935 ms for one second at 48 kHz; this is not closed-loop timing. Coupled board/radiation model remains uncalibrated.

- Actions: [#425](https://github.com/udjd2772/Gameand/actions/runs/49883827665)
- Versioned diagnostic prerelease: [candidate-build-425](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-425)
- Windows ZIP artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49883827665/artifacts/17039669290)
- SHA-256: `313e009c5937154612058e636c41d5733f55086ddca4f9955cea25070d6bccb4`

A new diagnostic-only test is measuring the soundboard reciprocal-port projection at 0/1/4/8 requested zones. Results are pending. No acoustic or listening acceptance is claimed.

## Latest Windows engineering candidate — #443 (2026-12-17)

**Windows CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.** Both #440 and #443 compiled Standalone/VST3 with Windows x64/MSVC and passed CTest 9/9. The four-lane FP64 bridge-port projection experiment retains all 1,083 soundboard modes. The measured 8-zone projection was 8.87518 µs/output sample in #440 and 9.40485 µs in #443, versus 11.2128 µs in #439; runner variation means this is promising but not yet a controlled, repeatable speedup.

- Latest validation: [Actions #443](https://github.com/udjd2772/Gameand/actions/runs/49900281716)
- Versioned diagnostic prerelease: [candidate-build-443](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-443)
- Windows ZIP artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49900281716/artifacts/17045109469)
- SHA-256: `0944aefcfcad8290e545de85fdcca569e4b0c99ab686ea49f5281d69564e2389`
- Repeat experiment artifact: [Actions #440 ZIP](https://github.com/udjd2772/Gameand/actions/runs/49899996599/artifacts/17046263970)

**#437 remains a failed run**, not superseded: it compiled but failed CTest 8/9 because the twelve-note RTF was 1.00587 and produced no artifact. [Actions #437](https://github.com/udjd2772/Gameand/actions/runs/49897972501).

Next engineering work: repeated same-source profile runs, zone-count slope comparison, numerical reduction-error checks, and generated-code inspection. Preserve FP64 and all physical modes. The coupled soundboard/radiation model remains uncalibrated; full discrete-time energy conservation and user listening approval are still open. No candidate is approved for listening or musical use.


## Latest Windows test candidate — #457 (2026-12-17)

**Windows CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.** The compensated full-modal bridge displacement and velocity reference regression passed in #455 and repeated docs-only PR run #457; both Windows x64/MSVC builds passed CTest 9/9. #455 artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49903723915/artifacts/17050255318), SHA-256 `1da69e404826d5afebf05292f3e4540b1829bc748025a1153d554a8588788c17`. Latest versioned prerelease: [candidate-build-457](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-457), [ZIP](https://github.com/udjd2772/Gameand/actions/runs/49903781658/artifacts/17049921153), SHA-256 `74cf2d88a3b57e80561ba1451fb30287ff1cbe8337d05e277ba67d658c67d47c`.

The four-lane FP64 projection keeps all 1,083 soundboard modes. But identical-source runs show substantial runner variability: 8-zone projection 7.42383 µs/sample (#455) versus 10.5041 (#457), 12-note RTF 0.6071 versus 0.9218. Therefore no fixed speedup is claimed; controlled same-runner A/B measurements remain necessary.

Physical validation is still incomplete: coupled discrete energy conservation, measured modal/acoustic calibration, and user listening approval remain open. The provisional pressure output is not calibrated SPL. Keep FP64 and all modes; no candidate is approved for listening or musical use.


## Latest Windows engineering candidate — #467 (2026-12-17)

**Windows x64/MSVC CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.** [Actions #467](https://github.com/udjd2772/Gameand/actions/runs/49907531473) built Standalone/VST3 and passed CTest 9/9 on audit commit `72b5baad26b83143b1712a78dddbb0873170a734`. The latest diagnostic prerelease is [candidate-build-467](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-467); [Windows ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/49907531473/artifacts/17050627806), SHA-256 `c95c1b2b02bcfac19e7584b928a84de0b53c83e5a9613795877117d36a1343d7`.

Actual JUCE 12-note render RTF was 0.763513 (repeat 0.762220); six-note RTF 0.5464. The 1,083-mode FP64 soundboard remains intact. The corrected repeated projection benchmark passed in [#462](https://github.com/udjd2772/Gameand/actions/runs/49906577111), reporting 8-zone median 9.69051 µs/sample; #467 reported 8.90733 µs/sample. These are separate hosted-runner runs, not a controlled serial-versus-four-lane A/B; no fixed speedup is claimed.

The production course/soundboard interface is still staggered and sample-held; global discrete-time energy conservation, measured acoustic calibration and listening approval remain open. The pressure diagnostic is not calibrated SPL. Keep FP64 and every active mode; no candidate is approved for listening or musical use.


## Latest engineering candidate — Stage 17 Windows validation pending

The previous candidate `95e2e5c` compiled Standalone/VST3 but failed CTest 19/20: the single-note discrete port-work gate passed (relative residual 6.07265e-11), while the six-note JUCE real-time test measured RTF 2.07302 / 2.12505 on the Push / PR runs. The six-note failure stopped execution before the 16-note gate, which remains active and unchanged. The new branch-head candidate applies safeguarded secant acceleration to the same eight-port fixed-point system without relaxing its 1e-13 solver tolerance or 1e-8 work-closure limit. Windows Actions validation is pending; no artifact or listening approval is claimed.

- Previous diagnostic runs: [#960](https://github.com/udjd2772/Gameand/actions/runs/50325993452) and [#961](https://github.com/udjd2772/Gameand/actions/runs/50326005623).
- Source branch: `physics/soundboard-modal-redesign`.
- Status: **FAILED predecessor / NEW CANDIDATE PENDING / NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## Latest engineering candidate — Stage 24 hammer-contact energy audit validated on Windows

**Windows x64/MSVC build and CTest: PASS · Global piano/acoustic acceptance: NOT APPROVED.**

Push #984 and PR #985 both built Standalone/VST3, passed CTest **19/19**, and uploaded Windows ZIPs. PR #985 also published [candidate-build-985](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-985).

Both runs reproduced the same 1x/2x/4x contact energy audit:

- Impact residual: `1.83372346e-4 / 1.83365278e-4 / 1.83356135e-4 J`.
- Finite-patch modal mismatch work: `9.96082741e-7 / 9.96195422e-7 / 9.96223630e-7 J`.
- Unilateral/clamped-force mismatch work: `3.63927055e-8 / 1.80177297e-8 / 8.98518482e-9 J`.
- Felt potential removed at separation: `-1.82376233e-4 / -1.82355605e-4 / -1.82349787e-4 J` (signed; negative means the active-branch reset increases the stored-energy expression).
- Explained impact residual: `1.83408709e-4 / 1.83369818e-4 / 1.83354996e-4 J`.
- Unexplained impact residual: `-3.63630553e-8 / -4.54023073e-9 / 1.13884658e-9 J`.
- Free-flight residual remains `-2.42715051e-7 / -8.51713003e-8 / -3.35389991e-8 J`.

The new signed terms explain almost all of the previously unexplained hammer-contact residual; the remainder decreases under substep refinement. The full course/board global balance and physical/acoustic calibration still require more work. No force law, state equation, energy function, FP64 precision, modal budget, substep policy, or six-/sixteen-note timing criterion was changed in this audit stage. **NOT APPROVED FOR LISTENING OR MUSICAL USE.**
