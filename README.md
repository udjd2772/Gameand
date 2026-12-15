# Gameand — Physical Modeling Piano

A Windows-first, sample-free acoustic grand piano synthesizer. All audible piano tones are generated from physical models; the project must not ship or load recorded piano samples, sample banks, or wavetable instruments.

## Targets
- Windows standalone piano application
- VST3 instrument plugin
- Real-time physical-model synthesis, MIDI input, sustain pedal, velocity response, and configurable piano parameters
- All build, test, and packaging work runs on GitHub-hosted Windows runners only. No local builds are part of acceptance.

## Research foundation
See [docs/RESEARCH.md](docs/RESEARCH.md) and [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Status
Initial repository bootstrap. A passing CI build is required before any feature is described as complete. Physical fidelity requires later calibration against measured acoustic-piano data and listening/measurement comparisons; the code alone cannot certify that it reproduces a particular grand piano exactly.

## License
The project is intended to use GPL-3.0-or-later with JUCE under its compatible open-source terms. Third-party notices must be maintained.