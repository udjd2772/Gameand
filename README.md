# Gameand — Physical Modeling Piano

> **Engineering knowledge base:** [Documentation index](docs/INDEX.md). Research, architecture, development history, test evidence, corrections and release records are maintained under `docs/`. Mandatory contributor/agent rules: [AGENTS.md](AGENTS.md).

> **Repository build announcement board**
>
> Every Windows Actions run is assigned its immutable candidate build number. Every build, including failures, is listed here and in [RELEASES.md](RELEASES.md). Candidate releases are diagnostic only; no candidate is approved for musical use. The binary archive is [GitHub Releases](https://github.com/udjd2772/Gameand/releases).

## Latest build announcement

**CI PASS — PRODUCT NOT APPROVED**

| Version | Date (UTC) | Build result | Download / record |
|---|---|---|---|
| **candidate-build-275** | 2026-12-16 | Windows 2022 / MSVC Standalone + VST3 compiled; CTest 8/8 and processor diagnostics passed. Twelve-note render factor 0.866 versus 0.905 in #273. **NOT APPROVED FOR LISTENING OR MUSICAL USE**. | [Windows artifact](https://github.com/udjd2772/Gameand/actions/runs/49705369389/artifacts/16957108252) · [Actions #275](https://github.com/udjd2772/Gameand/actions/runs/49705369389) |
| **candidate-build-273** | 2026-12-16 | Windows 2022 / MSVC Standalone + VST3 compiled; CTest 8/8 and processor diagnostics passed. Twelve-note render factor 0.905. **NOT APPROVED FOR LISTENING OR MUSICAL USE**. | [Windows artifact](https://github.com/udjd2772/Gameand/actions/runs/49704438603/artifacts/16957545039) · [Actions #273](https://github.com/udjd2772/Gameand/actions/runs/49704438603) |
| **candidate-build-253** | 2026-12-16 | Windows 2022 / MSVC Standalone + VST3 rebuilt; CTest 8/8 passed; source commit was README-only, so engine unchanged from #247. **NOT APPROVED FOR LISTENING OR MUSICAL USE**. | [Windows ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-253/Gameand-253-Windows-x64.zip) · [Release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-253) · [Actions #253](https://github.com/udjd2772/Gameand/actions/runs/49678695241) |
| **candidate-build-247** | 2026-12-15 | Windows 2022 / MSVC Standalone + VST3 compiled; CTest 8/8 passed; diagnostics and package upload completed. **NOT APPROVED FOR LISTENING OR MUSICAL USE**: acoustic model remains provisional and uncalibrated. | [Windows ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-247/Gameand-247-Windows-x64.zip) · [Release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-247) · [Actions #247](https://github.com/udjd2772/Gameand/actions/runs/49677145339) |
| candidate-build-246 | 2026-12-15 | **FAILED** — CTest 7/8; independent Rayleigh test oracle had a real-component sign error. No package published. | [Actions #246](https://github.com/udjd2772/Gameand/actions/runs/49675845503) · [failure analysis](docs/DEVELOPMENT_LOG.md) |

**Pending source validation:** top-register production MIDI output tests were added at source SHA `6a27ffc8db7eafcbd5d1e67656f0af38b62d6833`; Actions #276 is running. The engine source SHA `6c82dce9967bf727f32e845d5e663589a0cecd8f` was compiled and tested in #275. The latest compiled candidate is #275; it is not approved for listening.
| v0.1.0-alpha.1 | 2026-12-15 | **WITHDRAWN** — user listening test reported loud electronic noise without a recognizable piano tone. Do not use. | [Release history](RELEASES.md) · [Actions](https://github.com/udjd2772/Gameand/actions/runs/49528779208) |
| Windows CI build #48 | 2026-12-15 | **FAILED / NOT ACCEPTED** — runner completed its then-current build/tests, but no acceptable piano sound was established. | [Actions and artifact](https://github.com/udjd2772/Gameand/actions/runs/49534549086) |
| Windows CI run #49543144055 | 2026-12-15 | **WITHDRAWN** — user listening test again reported electronic noise. | [Actions run](https://github.com/udjd2772/Gameand/actions/runs/49543144055) |

**Candidate #247 measurements (diagnostic only):** actual JUCE A4 render at 48 kHz estimated 440.367 Hz, periodicity 0.927252, peak 0.101517 and RMS 0.00807025; six-note and twelve-note render factors were approximately 0.749 and 0.567. MIDI-to-board model pressure at 1.5 m was estimated as 0.0336644 Pa peak / 0.00267748 Pa RMS using provisional geometry. These values do not establish calibrated loudness, timbral realism, or a convincing acoustic piano. Some test executables explicitly mark their model diagnostics as pending full piano validation.

## Current product verdict

**There is no approved listening build.** Candidate #275 passes Windows compilation and CTest 8/8. It moves complete per-key course setup out of the MIDI callback and improves the measured twelve-note render factor from 0.905 in #273 to 0.866 in #275 on the same diagnostic harness. This is a narrow performance result, not evidence of acoustic realism. The clamped Ritz soundboard, bridge residues, and radiation parameters remain provisional; pressure is not calibrated against a reference piano or microphone measurement. User listening acceptance is outstanding.

Do not compensate for model defects by simply raising gain, adding synthetic harmonics, applying FM synthesis, or hiding errors with EQ/reverb. The target remains a sample-free physical model of strings, hammer/felt, bridge, soundboard, and acoustic radiation.

## Project records

- [Complete development, failure, measurement and build log](docs/DEVELOPMENT_LOG.md)
- [Production MIDI course integration audit](docs/PRODUCTION_COURSE_INTEGRATION_AUDIT.md)
- [Research bibliography and source findings](docs/RESEARCH.md)
- [Mandatory record-keeping and build-numbering policy](docs/RECORDING_AND_BUILD_POLICY.md)
- [Current engineering status and next gates](docs/STATUS.md)
- [Architecture and physical model](docs/ARCHITECTURE.md)
- [Soundboard experimental measurement audit](docs/SOUNDBOARD_MEASUREMENT_AUDIT.md)
- [2026-12-16 research/implementation audit](docs/RESEARCH_AUDIT_2026-12-16.md)
- [Versioned release and rejection history](RELEASES.md)
- [All Windows Actions runs](https://github.com/udjd2772/Gameand/actions)

## Targets

- Windows x64 standalone piano application
- VST3 instrument plugin
- MIDI 1.0 and full 88-key range
- GitHub-hosted Windows 2022 / MSVC is the build and acceptance environment; Linux builds are not part of acceptance.
- No recorded piano samples, SoundFonts, multisamples, prerecorded wavetables, or convolution impulse responses as musical tone sources.

## Build and release rules

Each Actions run receives its immutable run-number candidate version. PR builds use `candidate-build-N`; main-branch builds use `build-N`; formal `vMAJOR.MINOR.PATCH` product versions are reserved for the final physically validated and user-accepted instrument. Every run, including failures, is recorded. The README is the front-page announcement board, while GitHub Releases preserve the versioned binaries. See [RECORDING_AND_BUILD_POLICY.md](docs/RECORDING_AND_BUILD_POLICY.md).

A successful compile, passing test suite, correct A4 estimate, or real-time benchmark is evidence only for that narrow check. A final listening build must pass independent physical, energy/stability, spectral-envelope, decay, register, pressure-calibration and sustained-performance validation, followed by explicit user listening acceptance.

## License

The project is intended to use GPL-3.0-or-later with JUCE under compatible open-source terms. Third-party notices and source/data licenses must be reviewed and maintained.


## Current Windows validation update — 2026-12-16

- **Latest completed run #357:** [Actions](https://github.com/udjd2772/Gameand/actions/runs/49808404145) — Standalone/VST3 compiled; CTest 7/8. The corrected half-pedal test now passes. Twelve-note realtime gate still fails at 1.11897×; no artifact was published.
- **Current source optimization:** [commit `fb9c595`](https://github.com/udjd2772/Gameand/commit/fb9c59504c857926a01a88e1a290f12ef6ba2a6e) precomputes invariant modal damper-damping coefficients without changing the damping equation, modal bank or integration rate.
- **Windows validation #359:** [Actions](https://github.com/udjd2772/Gameand/actions/runs/49810140301) is running for this optimization. It is pending; no performance improvement is claimed until its diagnostics finish.
- All outputs remain engineering diagnostics, not a listening-approved piano instrument.


## Windows candidate #359 — 2026-12-16 — CI PASS / NOT LISTENING-APPROVED

- Actions: https://github.com/udjd2772/Gameand/actions/runs/49810140301
- Source commit: `fb9c59504c857926a01a88e1a290f12ef6ba2a6e`
- Windows 2022 / MSVC: Standalone and VST3 compiled; all **8/8 CTest suites passed**.
- Twelve-note processor gate: **0.76859×** realtime (768.59 ms per simulated second); separate post-test diagnostic: 0.773374×. Six-note gate: 0.54890×; separate diagnostic: 0.548668×.
- Single A4 processor diagnostic: estimated 441.799 Hz, periodicity 0.998741, peak 0.292087, RMS 0.0304987. These are signal-path measurements only, not timbre or acoustic validation.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49810140301/artifacts/17007576015), 71,512,672 bytes; SHA-256 `6011023283f419d1d3f64fe221b35821448b88cd7bedbedc148189bcc15d6851`.
- The PR-release step was skipped for this push-triggered run. This is an Actions artifact, not a published GitHub Release.
- **Verdict: engineering candidate only.** No acoustic validation or user listening approval. The diagnostic labels “FAILED pending … validation” in the test output denote unresolved product-validation gates, not failed CTest assertions.


**Next model research:** see [the 2026-12-16 bridge/soundboard audit](docs/BRIDGE_PORT_AUDIT_2026-12-16.md). The current 64-mode feedback port and 1,083-mode global radiation bank cross the published plate-to-waveguide transition; no listening approval is implied.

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


The bridge-port research limitations and next physics gates are documented in [the detailed audit](docs/BRIDGE_PORT_AUDIT_2026-12-16.md).