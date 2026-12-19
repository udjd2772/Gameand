# Windows candidate releases

## Current candidate — candidate-build-1014

- Source commit: `94e7146daf44722abb35db7279904aa2dde10017`
- Branch: `physics/soundboard-modal-redesign`
- Pull request: [#4](https://github.com/udjd2772/Gameand/pull/4), still open.
- Windows PR run: [#1014](https://github.com/udjd2772/Gameand/actions/runs/50512677732).
- Windows push run: [#1013](https://github.com/udjd2772/Gameand/actions/runs/50512673960).
- Both runs: Windows x64/MSVC Standalone/VST3 build passed; CTest 19/19 passed; artifact collection/upload passed.
- PR candidate release: [candidate-build-1014](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1014).
- ZIP: [Gameand-1014-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1014/Gameand-1014-Windows-x64.zip).

## Verified physical diagnostics

- 48-mode plate generalized-eigenpair maximum relative residual: 3.42941e-10.
- Maximum mass-normalization error: 3.64153e-14.
- Maximum mass-orthogonality error: 3.02964e-15.
- Actual JUCE MIDI source-side A4 course-bridge estimate: 440.285 Hz.
- Single-note soundboard discrete port-work relative residual: 4.78155e-16.
- Sixteen-note functional port-work relative residual: 1.362e-13.

A diagnostic candidate is not a finished or listening-approved piano instrument. The current build still needs instrument-specific physical/acoustic calibration and human listening assessment.
