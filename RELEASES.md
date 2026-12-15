# Releases

## v0.1.0-alpha.1 — Windows listening prototype

**Date:** 2026-12-15  
**Channel:** Pre-release / test build  
**Source commit:** [721823aef942a68ecea86401bf9f4962c62a766e](https://github.com/udjd2772/Gameand/commit/721823aef942a68ecea86401bf9f4962c62a766e)

### Downloads

- [Windows x64 test binaries (Standalone + VST3)](https://github.com/udjd2772/Gameand/actions/runs/49528779208) — open the run and download the `Gameand-Windows-x64` artifact.
- [Build and test result](https://github.com/udjd2772/Gameand/actions/runs/49528779208)

The artifact was produced by the Windows 2022 / MSVC workflow. Standalone and VST3 compilation succeeded, and the physics unit-test step passed. The Actions artifact is temporary and expires on **2026-12-29**; this is not yet a permanent GitHub Release asset.

### Included

- Sample-free stiff-string FDTD prototype with nonlinear felt-hammer contact.
- Adaptive spatial grid and internal substeps.
- Implicit frequency-dependent string loss.
- Six-voice MIDI-connected listening prototype.
- Windows standalone application and VST3 plugin.

### Known limitations

This is an early listening build, not a finished or acoustically validated piano. Bridge-proximal string velocity is currently mapped to audio with provisional gain/soft clipping. Soundboard/radiation, realistic damper and sustain-pedal mechanics, sympathetic coupling, multi-string courses, calibrated 88-key parameters, and full polyphony remain future work. Listen and report pitch, attack, release, velocity response, loudness, CPU use, and dropouts before treating this prototype as musically validated.
