# Repository history and historical reconciliation

**Audit:** 2026-12-16. **Working branch:** `physics/soundboard-modal-redesign`. **PR:** [#4](https://github.com/udjd2772/Gameand/pull/4). **Audited head:** `7889f951e94af77e3825cd119050f74798ed46f5`.

## Branch and inventory findings
The active PR branch is the engineering source of truth for this work; PR #4 is open against `main` and must not be described as merged. It reported 377 commits during this audit. The default branch's older documentation set included ARCHITECTURE, DEVELOPMENT_LOG, LISTENING_TEST, PIANO_SCALE_DATA, REALTIME_MODAL_ENGINE_RESEARCH, RESEARCH, RESEARCH_AUDIT, SOUNDBOARD_MEASUREMENT_AUDIT and STATUS. The active branch preserves and expands that set with ENGINEERING_REPORT, PRODUCTION_COURSE_INTEGRATION_AUDIT, BRIDGE_PORT_AUDIT, RECORDING_AND_BUILD_POLICY and RESEARCH_TRACEABILITY. This is a tree comparison, not proof every external file ever created is present.

## Technical chronology (details and exact metrics remain in dated logs)
1. Early audio candidates were rejected as electronic/noise-like rather than recognizable piano. Finite/nonzero samples and periodicity checks were insufficient. Earlier signal paths used weak proxies for bridge/radiation, concentrated excitation and simplistic hammer contact; those builds remain rejected.
2. The engine was reset around separately falsifiable physical layers: stiff string; finite-width nonlinear hammer/felt; course/bridge coupling; distributed soundboard; radiation; dampers/pedals; human listening acceptance.
3. The production model evolved to 1/2/3-string courses, modal stiff-string behavior, hereditary felt memory, prepared per-key state outside the MIDI callback, shared hammer/board structures and a spatial soundboard model. These are engineering milestones, not calibrated-piano evidence.
4. PR #4 replaces a small isotropic plate approximation with a literature-informed 1,083-mode clamped orthotropic Ritz model spanning nominally 61 Hz–20 kHz. It is not fitted to a named piano. The bridge audit identifies the global-mode/high-frequency rib-waveguide regime mismatch and sample-held delayed coupling; measured bridge mobility, residues and full coupled energy balance remain open.
5. A production external-port energy-ledger correction adds the missing interface spring term; the regression expects 0.24 J for 1 mm displacement at the then-provisional 480,000 N/m stiffness. This validates one bookkeeping term only, not complete passivity or acoustic realism.

## Existing canonical documents
- ARCHITECTURE.md — current engine and signal/energy paths.
- DEVELOPMENT_LOG.md — append-only chronological research, implementation and build history.
- STATUS.md — current verified state and unresolved gates.
- RESEARCH.md — bibliography and source findings.
- RESEARCH_TRACEABILITY.md — cited work mapped to code/tests and limitations.
- REALTIME_MODAL_ENGINE_RESEARCH.md — modal reduction and real-time constraints.
- PIANO_SCALE_DATA.md — scale parameters, units and provenance.
- LISTENING_TEST.md — human listening procedure and acceptance.
- ENGINEERING_REPORT_2026-12-16.md — engineering retrospective.
- RESEARCH_AUDIT_2026-12-16.md and SOUNDBOARD_MEASUREMENT_AUDIT.md — research/measurement audits.
- PRODUCTION_COURSE_INTEGRATION_AUDIT.md and BRIDGE_PORT_AUDIT_2026-12-16.md — production and bridge coupling audits.
- RECORDING_AND_BUILD_POLICY.md — mandatory evidence and build recording.
- RELEASES.md — canonical complete build/release history, copied from former root RELEASES.md.

## Connected GitHub records
Repository metadata: default branch `main`; Actions and PRs enabled; Wiki flag enabled. PR #4 remains open. Existing PR conversation includes instructions for cumulative development/build records and candidate build announcements; those are codified in RECORDING_AND_BUILD_POLICY.md and AGENTS.md. The wiki flag is enabled, but `Gameand.wiki` and `Home.md` returned 404; there were no accessible wiki pages to migrate.

## Build and acceptance
At the 2026-12-16 audit, Actions #366 (run [49814096214](https://github.com/udjd2772/Gameand/actions/runs/49814096214), source `dd696a1243dca4317bfa455ce2163e8f0cf6417f`) was still executing Standalone/VST3 compilation when polled. Mark it pending until completion. Previous green CI runs establish only the recorded runner/build/test results. The user has not approved an acoustic listening build.

## Limits
This consolidation cannot reconstruct uncommitted local files, expired artifacts, inaccessible wiki content, or unrecorded external conversations. Missing evidence must be marked unavailable, not invented. It does not merge PR #4, approve any sound, or prove the physics model is validated. The documentation CI gate checks that required records were changed, not their scientific truth.
