# Mandatory agent and contributor instructions

Read `docs/INDEX.md`, `docs/STATUS.md`, `docs/ARCHITECTURE.md` and `docs/RECORDING_AND_BUILD_POLICY.md` before making changes.

## Mandatory documentation behavior
- All project research, design records, historical reports, test evidence, build records and release history belong under `docs/`. Keep root README as the landing page; root RELEASES.md is a compatibility pointer. Keep code/tests/workflows/licences/configuration in functional locations.
- Every engineering task must append to `docs/DEVELOPMENT_LOG.md` and update `docs/STATUS.md`. Update ARCHITECTURE for architecture/dataflow/threading changes; RESEARCH and RESEARCH_TRACEABILITY for literature; relevant subsystem audits; RELEASES for every build; README announcement when a candidate changes.
- Preserve failures, rejected approaches and corrections. Never silently overwrite history.
- Cite sources with DOI/stable URL and relevant page/equation/figure/table; state actual finding, assumptions, transfer limits and the exact code/test consequence. Never invent research provenance.
- For each model change record equations, units, boundary/initial conditions, parameter provenance and calibration status, numerical method, stability/passivity/energy effects and real-time cost/thread behavior.
- For every build attempt including failed/cancelled runs record run/build ID, source SHA, Windows toolchain, step/test outcomes, raw metrics with units, artifacts and SHA-256 when available. Pending means pending.
- CI green is not acoustic approval. Until the user explicitly approves listening, no intermediate build is accepted for musical use.
- Mark unavailable external files/wiki pages as unavailable; do not fabricate missing history.

Before finishing, confirm DEVELOPMENT_LOG and STATUS were both updated. The workflow `.github/workflows/documentation-policy.yml` enforces this minimum for source, tests, CMake, automation and script changes.
