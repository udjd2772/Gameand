# Gameand documentation index

**Canonical knowledge base:** this directory. Current engineering branch: `physics/soundboard-modal-redesign`; active PR [#4](https://github.com/udjd2772/Gameand/pull/4). CI success is not acoustic acceptance.

## Start here
1. [Current status](STATUS.md)
2. [Engine architecture](ARCHITECTURE.md)
3. [Chronological development log](DEVELOPMENT_LOG.md)
4. [Research bibliography](RESEARCH.md)
5. [Research-to-code traceability](RESEARCH_TRACEABILITY.md)
6. [Recording and build policy](RECORDING_AND_BUILD_POLICY.md)
7. [Listening protocol](LISTENING_TEST.md)
8. [Historical reconciliation](REPOSITORY_HISTORY.md)
9. [Immutable build/release history](RELEASES.md)

## Specialist records
- [Engineering retrospective](ENGINEERING_REPORT_2026-12-16.md)
- [Real-time modal engine research](REALTIME_MODAL_ENGINE_RESEARCH.md)
- [Piano scale data](PIANO_SCALE_DATA.md)
- [Production course integration audit](PRODUCTION_COURSE_INTEGRATION_AUDIT.md)
- [Soundboard measurement audit](SOUNDBOARD_MEASUREMENT_AUDIT.md)
- [Bridge/board port audit](BRIDGE_PORT_AUDIT_2026-12-16.md)
- [Research audit](RESEARCH_AUDIT_2026-12-16.md)

## Canonical ownership
- Every experiment, change, correction, failed attempt and build: `DEVELOPMENT_LOG.md`.
- Current verified state, defects and next gates: `STATUS.md`.
- Equations, units, data flow, thread boundaries: `ARCHITECTURE.md`.
- Citations and actual research findings: `RESEARCH.md`.
- Source → design → code → test mapping: `RESEARCH_TRACEABILITY.md`.
- Builds, Actions, artifacts, hashes and rejection labels: `RELEASES.md`.
- Detailed subsystem evidence: the specialist audits above.
- Human listening observations: `LISTENING_TEST.md`.

## Repository entry points
[Mandatory agent/contributor rules](../AGENTS.md) · [PR template](../.github/PULL_REQUEST_TEMPLATE.md) · [Automated policy workflow](../.github/workflows/documentation-policy.yml) · [Policy checker](../scripts/check_docs_policy.py) · [Front page](../README.md).

The root README remains the GitHub landing page. Root RELEASES.md is a compatibility pointer; its complete history is copied to this directory. Code, tests, workflows, licences and machine configuration remain in their functional directories.

GitHub metadata says Wiki is enabled, but the expected `Gameand.wiki` repository and `Home.md` returned 404 on 2026-12-16. No wiki pages were accessible to migrate. Historical specialist records are retained and indexed, not destructively merged into a single file.
