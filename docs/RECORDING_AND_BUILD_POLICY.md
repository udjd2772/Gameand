# Documentation, research provenance, build numbering and announcement policy

**Applies to every future change and every build in Gameand.** This policy is part of the engineering workflow, not optional release-note guidance.

## 1. Record everything that affects the engineering decision

Every investigation, implementation, experiment, correction, failed attempt, reverted approach, test, and build must be recorded in the repository. Never silently overwrite a previous conclusion. Correct an error with a dated correction entry that links to the original entry.

For each engineering change, record:

1. **Problem statement:** observed symptom, reproduction conditions, expected behavior, actual behavior, severity, and whether it is user-reported, measured, inferred, or still hypothetical.
2. **Evidence before the change:** source commit and branch, relevant source paths/symbols, logs, numerical measurements, screenshots or listening notes where available, and exact test/Actions run links.
3. **Research provenance:** complete bibliographic citation, DOI or stable URL, publication type (peer-reviewed paper, thesis, book, dataset, preprint, software, standard), relevant section/equation/figure/page, the actual finding used, assumptions and limits, and exactly how it informed the implementation. Distinguish primary measurements from secondary summaries. Never claim to have read or validated a source that was not actually examined.
4. **Design decision:** alternatives considered, selected model, governing equations and units, boundary/initial conditions, parameter source, calibration status, numerical method, stability/passivity/energy considerations, real-time cost, and why rejected alternatives were rejected.
5. **Implementation:** exact files and symbols changed, behavior before/after, configuration and constants, data structures, audio-thread allocation/locking constraints, compatibility effects, and any known omissions.
6. **Verification:** exact compiler/toolchain, runner OS, build configuration, commands, test names/counts, raw metrics with units, expected limits, pass/fail results, artifacts and SHA-256 where available. A test's green state must never be described as product/acoustic success.
7. **Outcome:** what the evidence establishes, what it does not establish, remaining risks, next action, and whether the change is retained, provisional, reverted, or rejected.
8. **User-facing result:** version/build number, Actions URL, release URL and artifact link if published, and the current acceptance label.

Update the appropriate specialist document as well as the chronological log:
- `DEVELOPMENT_LOG.md`: dated chronological record and every build.
- `RESEARCH.md`: source bibliography, findings, page/equation/figure references, and design implications.
- `RESEARCH_AUDIT_*.md`, `SOUNDBOARD_MEASUREMENT_AUDIT.md`, etc.: detailed subsystem evidence and comparisons.
- `ARCHITECTURE.md`: current code architecture and signal/energy paths.
- `STATUS.md`: current verified state, defects, gates, and next work.
- `RELEASES.md`: immutable build/release history and rejection status.
- `README.md`: repository-front-page announcement board and links.

Do not duplicate an unverified assertion across documents. Link to the detailed source record instead.

## 2. Research source register and interpretation

The research register in [RESEARCH.md](RESEARCH.md) is the canonical bibliography. Each source entry must carry enough detail to reproduce the research trail: author(s), exact title, publication/venue, year, volume/pages, DOI/stable URL, publication status, and the particular result used. Add page, equation, figure, table, or dataset identifiers whenever the paper provides them.

For every material source, write a short evidence note:
- what physical subsystem and quantity it studies;
- what was measured or derived, and under what boundary conditions;
- which assumptions are transferable to Gameand and which are not;
- what model/code decision changed because of it;
- what new test or measurement can falsify that decision.

Keep software provenance and licensing separate from scientific evidence. Do not copy source code or datasets until license, attribution, and compatibility are checked. A citation is not proof that the implementation reproduces the paper.

## 3. Mandatory build numbering

Every GitHub Actions build gets its immutable Actions run number as its candidate build number. Do not reuse, renumber, or skip recording a run because it failed or produced no artifact.

- PR diagnostics: `candidate-build-<run_number>`, with release title stating **NOT APPROVED FOR LISTENING OR MUSICAL USE**.
- Main branch engineering builds: `build-<run_number>`.
- Formal product versions: semantic version tags `vMAJOR.MINOR.PATCH`, only after all physical, acoustic, performance, and user-acceptance gates pass.
- The Actions run ID and run number are different identifiers; record both, plus source commit SHA and branch.
- Failed configure/build/test/package/release jobs still receive a log entry and front-page status. If the workflow fails before it can publish a GitHub Release, the run number remains the recorded candidate identifier; do not create a fake downloadable release.
- Never overwrite a previous tag, release, or artifact. Corrections create a new numbered build.
- The workflow's candidate Release is an engineering artifact, not a product approval. Its presence does not change the acceptance state.

The Windows workflow currently generates candidate tags and titles from `github.run_number`. Keep the release naming and ZIP filename aligned with that number. If a workflow change is required, test the workflow itself and document it.

## 4. Repository-front-page announcement for every build

After each build starts, update the README announcement board with a pending row. When it ends, replace that row's status with the final runner result and link:
- candidate version/build number;
- date/time (UTC);
- branch and source commit;
- Actions run;
- build/test/package outcome;
- GitHub Release and artifact, only if they actually exist;
- explicit **FAILED / NOT APPROVED / WITHDRAWN** or final accepted status.

Also append the full result to `DEVELOPMENT_LOG.md` and `RELEASES.md`. Add a PR/issue conversation comment linking the updated front-page record where the build belongs to a PR. The README is the repository's visible announcement board; GitHub Releases are the binary archive. Both must agree.

Documentation-only commits are not builds. The workflow currently ignores Markdown-only changes, so recording documentation must not be misreported as a new binary build.

## 5. Acceptance language

Until the user explicitly accepts a final listening build after independent validation, all outputs are engineering candidates and must be marked **FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**. A green compile, passing unit tests, finite/nonzero samples, correct MIDI pitch, or real-time benchmark is only evidence for that narrow test. It cannot prove realistic piano tone, correct sound pressure, attack/decay quality, or user satisfaction.

Record contradictory evidence rather than smoothing it over. Preserve rejected builds and their failure descriptions so the same mistake is not repeated.

## 6. Current documentation map

- [Development log](DEVELOPMENT_LOG.md)
- [Research bibliography](RESEARCH.md)
- [Architecture](ARCHITECTURE.md)
- [Current status](STATUS.md)
- [Release and rejection history](../RELEASES.md)
- [Soundboard measurement audit](SOUNDBOARD_MEASUREMENT_AUDIT.md)
- [2026-12-16 implementation research audit](RESEARCH_AUDIT_2026-12-16.md)

This policy requires the full research trail and build history to be cumulative. "No missing details" means retaining raw measurements and provenance where they are available; unknown or unavailable data must be explicitly marked unknown rather than invented.
