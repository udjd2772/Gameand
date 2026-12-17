# Windows candidate #543 and next coupling gate — 2026-12-17

## Source and runner evidence

- Branch: `physics/soundboard-modal-redesign`
- Source commit: `7425db9e73675a4f45c3675378e564d565b72a06`
- Windows Build and Test: [Actions run 49942020431](https://github.com/udjd2772/Gameand/actions/runs/49942020431), completed successfully.
- Documentation policy: [run 49942020415](https://github.com/udjd2772/Gameand/actions/runs/49942020415), completed successfully.
- Windows job: MSVC x64; Standalone and VST3 build succeeded; CTest **9/9**; all diagnostic executables completed.
- Versioned diagnostic release: [candidate-build-543](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-543).
- Artifact: [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49942020431/artifacts/17065702209), 71,565,039 bytes, SHA-256 `43b9ea75baf0e86893178a3b723edb852eab88bc5d5fe5f37ce404c96a4ec0d0`, expires 2026-12-31.

The immediately preceding source head `a358078474e3952d1d00dcda20bbdc3eee544162` failed the physics test step in runs [49940529247](https://github.com/udjd2772/Gameand/actions/runs/49940529247) and its duplicate [49940521507](https://github.com/udjd2772/Gameand/actions/runs/49940521507). The next commit `7425db9` fixes hammer-separation detection from the contact-force transition; its Windows run above passed. The failed intermediate runs remain part of the history and are not represented as successful builds.

## Measurements from the successful run

- Actual JUCE A4 render: peak 0.280964, RMS 0.0296588, estimated pitch 441.785 Hz, periodicity 0.998846; render time 229.316 ms for the one-second test segment (RTF 0.229316).
- Six-note actual processor render: RTF 0.601545; twelve-note render: RTF 0.818438.
- Six-voice component profile: course 427.13 ms and board 287.697 ms per 48,000 output samples. Twelve-voice component profile: course 863.268 ms and board 483.038 ms. Component-isolated measurements are not the same as the actual processor render.
- Soundboard port projection for 0/1/4/8 requested zones: 6.87457/7.26565/8.36788/9.92844 microseconds per output sample.
- All 1,083 soundboard modes remain active. Internal mechanical and DSP calculations remain FP64.

These are hosted-runner engineering measurements, not hardware guarantees, measured-piano calibration, or evidence of listening quality. The test output explicitly continues to label lossless coupled-course validation, damped physical calibration, two-way bridge/soundboard calibration, moving-bridge full-piano validation, and final JUCE MIDI acceptance as failed/pending.

## Source-level finding retained

The production shared-board path is still a staggered, sample-held interface: each course consumes a held board displacement/velocity during its internal substeps; the board receives accumulated reaction forces after course advancement and updates once per output sample. Reciprocal force signs alone do not prove discrete-time energy conservation. The recurrence-specific board ledger is opt-in and disabled on the normal audio path; it is not a course-plus-board global ledger.

The contact-transition fix is a mechanics correctness change, not a solution to the global coupling defect or acoustic calibration. Do not increase gain, add artificial damping, remove modes, lower precision, or label the sound as a validated piano to compensate.

## Next implementation gate

1. Add allocation-free, read-only per-step ledger snapshots for the production course and board paths, without changing their integrators.
2. Define one force/velocity sign convention and record force impulse, power-conjugate port velocity quadrature, course storage, recurrence-consistent board storage, input work, modeled dissipation, and the scale-aware residual at every shared-port communication step.
3. Establish a synchronized one-course/one-board reference step on a common substep grid. First validate a lossless single course, then two spatially separated courses, then multi-note loads.
4. Compare the existing sample-held production path against the synchronized reference at multiple substep counts and supported output rates. Do not choose a production solver until residual, conditioning, convergence and runtime have been measured.
5. Keep the reference implementation as a numerical oracle. Retain FP64 and every active soundboard mode.

## Acceptance classification

**Windows CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.** The build is a versioned diagnostic candidate only. Global course/board passivity, measured piano parameter calibration, full-piano validation and explicit user listening approval remain outstanding.
