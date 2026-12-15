# Releases

## v0.1.0-alpha.1 — WITHDRAWN / acoustically rejected

**Date:** 2026-12-15  
**Source commit:** [721823aef942a68ecea86401bf9f4962c62a766e](https://github.com/udjd2772/Gameand/commit/721823aef942a68ecea86401bf9f4962c62a766e)  
**Build run:** [49528779208](https://github.com/udjd2772/Gameand/actions/runs/49528779208)

The runner reported compilation and completion of its original limited physics test. These are runner diagnostics only, not project success. After listening, the user reported only loud electronic noise and no recognizable string tone. The build is therefore **FAILED / WITHDRAWN**. Compilation and the earlier finite/nonzero test were inadequate evidence of a valid piano model.

Do not present this artifact as a working piano or recommend it for musical use. The old Actions artifact may remain available until GitHub expires it, but its existence does not change this rejection.

## Absolute policy: every pre-final build is failed\n\nNo intermediate build, test, prototype, or release is successful or valuable to the user. Runner-reported pass states are retained only as diagnostic metadata. Every release before the final, physically validated and user-accepted version must be labeled **FAILED — NOT FINAL — NOT FOR USE**.\n\n## Final release gate

A new listening build will not be published until all of the following are true:

- Windows Standalone and VST3 compile successfully in GitHub Actions.
- Physics tests verify analytical modal frequencies across multiple string lengths/registers, hammer-force transfer, finite/stable output, and decay behavior.
- Hammer excitation is spatially distributed and normalized rather than applied as an arbitrary point load.
- The output path is driven by a physically meaningful bridge/soundboard model, not merely a near-bridge string-velocity monitor.
- Listening confirms a recognizable pitched string tone, a controlled attack, stable decay/release, and no harsh electronic-noise failure.

No recorded piano samples, SoundFonts, prerecorded wavetables, or convolution impulse responses are permitted as tone sources.
