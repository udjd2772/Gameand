# Gameand — Physical Modeling Piano

A Windows-first, sample-free acoustic grand piano synthesizer. All audible piano tones are generated from physical models; the project must not ship or load recorded piano samples, sample banks, or wavetable instruments.

## Latest build

**v0.1.0-alpha.1 — Windows listening prototype (2026-12-15)**

- [Download Windows x64 test binaries (Standalone + VST3)](https://github.com/udjd2772/Gameand/actions/runs/49528779208) — download the `Gameand-Windows-x64` artifact from the run page.
- [Build/test report](https://github.com/udjd2772/Gameand/actions/runs/49528779208)
- [Versioned release notes](RELEASES.md)

This is a temporary Actions artifact (expires 2026-12-29), not yet a permanent GitHub Release asset. See the release notes for tested scope and limitations.

## Targets
- Windows standalone piano application
- VST3 instrument plugin
- Real-time physical-model synthesis, MIDI input, sustain pedal, velocity response, and configurable piano parameters
- All build, test, and packaging work runs on GitHub-hosted Windows runners only. No local builds are part of acceptance.

## Research foundation
See [docs/RESEARCH.md](docs/RESEARCH.md) and [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Development status
The current listening prototype is built and its physics unit-test step passed on GitHub Actions. Physical fidelity requires later calibration against measured acoustic-piano data and listening/measurement comparisons; the code alone cannot certify that it reproduces a particular grand piano exactly. See [docs/STATUS.md](docs/STATUS.md).

## License
The project is intended to use GPL-3.0-or-later with JUCE under its compatible open-source terms. Third-party notices must be maintained.
