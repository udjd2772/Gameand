# Windows listening test — physical piano candidate

<badge>Not yet approved for listening</badge>

The current engineering candidate is [candidate-build-1014](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1014). Its [Windows x64 ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1014/Gameand-1014-Windows-x64.zip) was produced by PR run #1014 after the Standalone/VST3 build and all 19 CTests passed. This is not evidence of acoustic realism or approval for musical use. A formal listening decision has not been recorded.

## Run the candidate

1. Extract the ZIP on Windows x64.
2. For Standalone, launch the Gameand executable and select the audio and MIDI devices.
3. For VST3, install the included VST3 bundle, rescan it in the DAW, and create an instrument track.
4. Use a stable audio interface and record the sample rate, buffer size, output path and MIDI source.

## Listening checklist

Test A0–C8 coverage, soft and strong velocities, single notes across bass/middle/treble registers, held notes and release, repeated notes, unison beating, two-to-six-note chords, sustain operation, attack consistency and decay. Note clicks, pitch instability, abrupt cut-off, metallic/plate-like ringing, excessive brightness, distortion, noise, dropped audio and uneven register balance.

## Evidence to submit

Record the exact release tag, Windows version, audio interface, sample rate, buffer size, DAW or Standalone path, MIDI source, notes and velocities tested, and the observations. Keep recorded audio and spectrograms with the test conditions. Numerical test results and subjective listening observations must remain separate.

## Interpretation

CI validates the build and specified regressions. It does not prove a calibrated soundboard, correct room radiation, or realistic piano timbre. The candidate remains **NOT APPROVED FOR LISTENING OR MUSICAL USE** until the listening assessment is explicitly completed and accepted.
