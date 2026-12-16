# Production MIDI course integration audit — 2026-12-16

## Scope and acceptance state

This audit records the production-engine source changes made after candidate-build-253. The current source revision is `9472d9dc0233f07b8715110e5e199fc4bc26ece5` on `physics/soundboard-modal-redesign`, PR #4.

**Build state: NOT COMPILED.** No GitHub Actions run is associated with this source SHA. No candidate build number, Windows binary, or release tag has been assigned to it. Do not call this candidate-build-254. The most recent compiled binary remains candidate-build-253, whose engine source was unchanged from #247. Neither #247 nor #253 is approved for listening or musical use.

## Production-path changes

### Previous production path

The processor allocated six voices. Each voice contained up to three independent `StiffString` instances and three independent `PassiveStringBridge` instances. Each string advanced its own bridge state, then contributed an averaged bridge force to the single shared soundboard. This did not represent one hammer striking a 1/2/3-string course on a common course termination.

### New production path

- `PluginProcessor.h` now allocates 12 voices.
- Each voice owns one `CoupledPianoCourse`, with one hammer state, 1/2/3 string modal banks, and one course-level bridge coordinate.
- The number of strings and their mensura are taken from the Estonia-Minion `PianoScale` entry for the MIDI note.
- String tension is constrained with `PianoScale::tensionForFundamental`; bending stiffness uses the steel-core diameter and Young's modulus assumption already used by the previous processor path.
- Each string's modal frequencies use the stiff-string dispersion relation. The course solver selects internal substeps based on its highest active frequency and the configured sample rate.
- The net string-course load on the course bridge is exposed as `bridgeDriveForceNewtons()` and sent to the single shared soundboard modal bank at that note's normalized key position.
- Voice stealing remains oldest-voice-first. A preparation failure deactivates the selected voice instead of leaving an old note marked active with an invalid course.
- MIDI note-off enables a release-damping proxy on the course's string modes and schedules retirement after five seconds.

### Hammer/felt contact

The course model now has a rate-dependent nonlinear contact term:

`F = clamp(k (delta^p + alpha p delta^(p-1) delta_dot), 0, 5000 N)`

The production value `alpha = 0.00025 s` is provisional and is not fitted to a measured hammer. This is a rate-dependent hereditary approximation, not a complete Stulov felt-memory/hysteresis implementation. The course's note-off damping proxy is also not a physical damper-contact model and does not implement sustain, sostenuto, or una-corda pedals.

### Bridge force transfer

The reported course bridge drive is accumulated from the hammer-contact lever contribution and the string modal coupling terms. The processor supplies that force to the spatial soundboard model. The soundboard is still a one-way recipient in the production path: its modal velocity/mobility is not fed back into the course bridge. Each note also has its own reduced course bridge coordinate; this is not yet one global, spatially continuous bridge shared by all piano notes.

## Regression additions and intended checks

- Course topology for one, two, and three strings.
- Independent stiff-string modal-frequency calculation.
- Temporal convergence at 1x, 2x, and 4x internal integration rates.
- Nonzero hammer contact, bridge velocity, and bridge-drive force.
- Lossless energy drift with felt relaxation explicitly disabled in that conservative regression.
- Note-off release damping compared against an otherwise identical held course.
- Rate-dependent felt dissipation compared against elastic contact.
- Rejection of negative felt-relaxation time.
- Actual JUCE processor render tests continue to check A4 pitch, finite output, stereo consistency, six-note timing, and twelve-note timing. The twelve-note test now exercises all 12 production voice slots.

These are test definitions only. They have not been run against this source revision.

## Uncalibrated assumptions and remaining defects

1. The bridge mass (0.12 kg), note-dependent bridge resonance formula, and bridge loss (0.65/s) are provisional test priors, not a measured bridge mobility fit.
2. The string-course detuning ratio is currently 1.0 for every string. No unison beating is generated from measured per-string tuning offsets.
3. The mensura source is a specific Estonia-Minion scale, not a universal piano scale. Core-only bending stiffness omits wound-string composite stiffness.
4. Hammer mass, hammer gap, felt stiffness, felt exponent, relaxation time, and velocity mapping require measurement/fitting for a named instrument.
5. Rate-dependent felt force is not a full hereditary felt model; note-off damping is a simplified proxy, not damper felt contact.
6. The 12-voice pool is not a guarantee of sustained 12-note real-time performance. The processor test must run on Windows and longer stress tests are still needed.
7. The shared soundboard remains the previous provisional clamped-Ritz modal bank. Modal residues/masses are not fitted to a specific piano; its radiation estimate is not calibrated SPL.
8. The production soundboard coupling remains one-way, and per-note bridge coordinates are not a global bridge network.
9. Pedals, damper interaction, sympathetic string coupling between notes, case/lid scattering, rear radiation, room acoustics, and measured microphone comparison remain incomplete.
10. The user has not accepted any build by listening. No source change or green CI run can change that status.

## Commit trail

The following commits make up this source integration, in chronological order:

| Commit | Change |
|---|---|
| `2a9ca4d85a9f987da61f3ee48d49fd269d70332d` | Replace per-string voice members with a course model and expand the voice pool to 12. |
| `a3b316ba3162f5a63aaad9bbc5435da321beeeb3` | Expose course release and bridge-drive state. |
| `656a8275fc38922cef3c0145ba621dd0ea1b1b88` | Add bridge-drive tracking and note-off damping state. |
| `96cef0b93adb1de9fe8be34ccc02e322c150aeaf` | Route production MIDI voices through the shared-hammer course model. |
| `632f4df734230be29ea7706c84d1e0cef4d253f2` | Correct header line breaks. |
| `83327fe8e3ad70cb6e020dc1ad611604234a8484` | Correct implementation line breaks. |
| `e0e16ac160582eab0f7c845d65481b8b13de23f5` | Correct bridge-load accumulation and reset/release state. |
| `3cc17f933f24512d2459d0d05fe86d44dd5b5c0a` | Add bridge-force and note-off regression coverage. |
| `d0abf823ba99947010f97feb89aca482680ab9c4` | Correct a test diagnostic string. |
| `3c4bc21a8b86f1dd0c0701e479b8c9f697f32a34` | Make voice stealing safe when course preparation fails. |
| `dd7e4b6180cd464bcd23b6dfd04fea91a25fe76d` | Correct production-role and remaining-limitation comments. |
| `8dc6433c3a2fc686b06d1eedadf81469bb0a4e58` | Update processor test comment for 12-note gate. |
| `3f4048203e584837d63f46d8136e5ebed71667b0` | Add bridge-drive metric to regression diagnostics. |
| `76c4ec20af435ece5e198ee69b95b61f86093001` | Correct the bridge-drive diagnostic format. |
| `26c0473f357554bfb6bac2a87d82c43e99a86f86` | Add rate-dependent felt relaxation parameter. |
| `7cb29bc40a81fe2ad23dfe2ac8fe76268608a978` | Implement rate-dependent nonlinear felt force. |
| `1cd1832334119f19cd82865523d9d2c931d5cd87` | Configure the provisional felt relaxation in production MIDI voices. |
| `9866b764868b3149a20916df112f7ff56debb243` | Reject negative felt-relaxation time in tests. |
| `3028ac50072e680cafa0e96754ca2a3121122603` | Keep the conservative energy regression free of felt dissipation. |
| `9472d9dc0233f07b8715110e5e199fc4bc26ece5` | Add a regression for dissipative rate-dependent felt behavior. |

A temporary validation mirror branch `ci/coupled-course-validation` and draft PR #6 were created at source SHA `76c4ec20af435ece5e198ee69b95b61f86093001`, then PR #6 was closed to avoid maintaining a duplicate PR. No Actions run was created for that SHA. PR #4 remains the active development PR.

## Next required engineering gates

1. Obtain an actual Windows 2022/MSVC build for the current source SHA; inspect compiler output before interpreting tests.
2. Fix every compile or regression failure and rerun from the corrected source SHA.
3. Verify bridge-drive sign, force units, and energy balance with an independent force/energy oracle; do not rely solely on the course's own diagnostic methods.
4. Run actual JUCE A4 and 12-note processor tests; measure sustained real-time headroom and audio-thread allocations/locks.
5. Compare spectra, attack, decay, and loudness against a named reference piano and measured bridge/soundboard data.
6. Do not promote a build until the user listens and explicitly accepts it.

## Research grounding

The course architecture is informed by, but does not claim to reproduce, these sources already listed in [RESEARCH.md](RESEARCH.md):

- Bensa et al. (2003), JASA, DOI 10.1121/1.1587146 — stiff-string vibration, dispersion, losses, and coupled strings.
- Chaigne & Askenfelt (1994), JASA, DOI 10.1121/1.408459 and 10.1121/1.408549 — nonlinear hammer/string interaction and comparison with measurements.
- Boutillon (1988), JASA, DOI 10.1121/1.396117 — experimentally determined hammer force/compression behavior.
- Stulov (1995), JASA, DOI 10.1121/1.411912 — history-dependent hammer felt; the current relaxation term is only a reduced approximation.
- Chabassier, Chaigne & Joly (2014), ESAIM: M2AN, DOI 10.1051/m2an/2013136 — coupled string, hammer, bridge, orthotropic soundboard and radiation model.

No external source code or dataset was copied as part of this integration. These references guide the model and do not constitute evidence that the current implementation matches an acoustic piano.
