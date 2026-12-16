# Windows listening test — physical piano prototype

> **Current status (2026-12-16): diagnostic build only.** The latest Windows artifact is run #271 on source SHA `bc66ed6e6726455dc8a7abf625a68c169c6cdd3e`: [download artifact](https://github.com/udjd2772/Gameand/actions/runs/49701838913/artifacts/16955173724). The build contains the current 12-voice course and 1,083-mode board path. It is NOT APPROVED FOR LISTENING OR MUSICAL USE as a product; use only if intentionally performing an engineering audition and report the result. A green build or test suite is not acoustic approval.

# Windows listening test — physical piano prototype

## Build artifact
1. Open the latest successful [Windows Build and Test workflow](https://github.com/udjd2772/Gameand/actions/workflows/windows.yml).
2. Open the run for the latest commit on `main`.
3. Confirm **Configure**, **Build standalone and VST3**, **Run physics unit tests**, and **Upload Windows build** all succeeded.
4. Download the `Gameand-Windows-x64` artifact and extract it.

## Run
- Standalone: launch the generated Gameand standalone executable, select the audio device/output and MIDI input device in its device settings, then play from a MIDI keyboard.
- VST3: install/copy the generated `Gameand.vst3` bundle to a VST3 scan location, rescan in the DAW, create an instrument track, and route MIDI to Gameand.

## Review checklist
- Test low, middle, and high single notes.
- Test soft, medium, and strong MIDI velocities.
- Test short notes and held notes followed by note-off.
- Test two-, three-, and four-note chords.
- Listen for clicks, unstable pitches, abrupt truncation, excessive brightness, distortion, and uneven loudness.
- Monitor CPU use and any audio underruns/dropouts.

## Interpretation
This is an experimental six-voice string/hammer prototype. Its output is a provisionally scaled bridge-proximal string-velocity signal. It does not yet include coupled string courses, a physical bridge, soundboard, damper mechanism, sustain pedal, cabinet, or acoustic radiation model. It is intended for engineering review, not as a finished grand-piano instrument.

Please include the workflow run URL, Windows version, audio interface, sample rate, buffer size, notes/velocities tested, and subjective observations in the review.
