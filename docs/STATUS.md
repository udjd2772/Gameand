# Development status

## Current verdict

**The v0.1.0-alpha.1 listening prototype is rejected and withdrawn.** The user heard loud electronic noise rather than a recognizable string tone. The earlier build and its finite/nonzero-output test did not validate an acoustic string sound. No replacement listening build is currently approved.

## Completed engineering work
- [x] JUCE Windows standalone and VST3 project structure.
- [x] GitHub-hosted Windows 2022 / MSVC build workflow.
- [x] Fixed-size string state and scratch storage; solver render path avoids allocation and locking.
- [x] Stiff-string transverse finite-difference prototype with tension, bending stiffness, and frequency-dependent loss.
- [x] Corrected normalized hammer strike coordinate conversion to metres.
- [x] Removed arbitrary nonlinear tanh saturation from the provisional string-velocity output.
- [x] Added a normalized finite-width Gaussian hammer-force footprint, precomputed during prepare.
- [x] Corrected a missing closing brace in the physics test helper after Windows Actions exposed it.

## Latest Windows Actions findings
- Run [49532181008](https://github.com/udjd2772/Gameand/actions/runs/49532181008) failed during physics-test compilation. The exact MSVC error was C2601: normalizedAutocorrelation was parsed as a local function definition. The cause was a missing closing brace in require().
- The Standalone and VST3 targets did compile in that run; the physics test target did not.
- The test helper has since been corrected. The new finite-width hammer implementation is committed, but the newest complete Windows Actions result must be checked before claiming it builds or passes.
- Older run [49531951209](https://github.com/udjd2772/Gameand/actions/runs/49531951209) was cancelled when newer commits superseded it.

## Known physical-model limitations — still substantial
- The string ends are simplified fixed boundaries.
- Hammer felt is still a crude nonlinear spring/dashpot, not a calibrated hysteretic felt/shank model.
- The finite-width force kernel is a first improvement, not a validated hammer-contact model.
- Output is still a bridge-proximal string-velocity proxy, not bridge force, soundboard velocity, or radiated acoustic pressure.
- There is no dynamic bridge impedance, soundboard modal/radiation model, multi-string course coupling, sympathetic coupling, longitudinal-string modes, or physically complete damper/pedal mechanics.
- Per-note parameters are provisional and are not calibrated across all 88 keys.
- No evidence yet demonstrates convincing acoustic piano quality or acceptable real-time CPU load.

## Next gates
1. Confirm the latest Windows Actions build and tests. Fix any compiler/test failures before further modeling.
2. Expand modal-frequency and periodicity tests across multiple non-unit string lengths and registers.
3. Verify normalized hammer-force distribution and grid-convergence behavior.
4. Replace the output proxy with coupled bridge mobility and a reduced soundboard modal/radiation model.
5. Improve hammer felt hysteresis and energy-consistent string/hammer coupling.
6. Add coupled courses, dampers/pedals, longitudinal modes, and calibration only after the single-string/bridge path is quantitatively sound.

## Acceptance and release policy
All compilation, testing, and packaging are performed on GitHub-hosted Windows runners. A successful build proves compilation only; a successful test proves only its explicit assertions. A listening build requires quantitative model tests and user confirmation of a recognizable pitched string tone with plausible attack and decay.

No recorded piano audio, multisamples, SoundFonts, prerecorded wavetables, or convolution impulse responses may be used as musical tone sources.


## Modal-engine redesign (2026-12-15; awaiting Windows validation)

A new reduced-order path has been committed to replace the old noisy output route:
- `source/physics/ModalPiano.h/.cpp` implements 48 analytic stiff-string modes per voice, finite-width strike spatial filtering, a momentum-based hammer/string impact, and bridge-end force calculation from string tension and bending stiffness.
- One shared 12-mode soundboard bank is driven by the sum of all active string bridge forces. The processor no longer outputs the old 0.92L string-velocity pickup.
- The first regression test checks target fundamental, stiff-string inharmonicity, periodic bridge force, finite values, and non-zero shared soundboard response.
- Modal soundboard frequencies, damping, coupling, radiation weights, hammer restitution, and register scaling are provisional engineering values, not measured/calibrated piano data.
- The impact model is a reduced instantaneous momentum transfer, not the full nonlinear felt/shank/hysteresis contact model. Dampers, sustain pedal, coupled string courses, longitudinal waves, and measured spatial soundboard radiation remain absent.
- This is a major architectural experiment, not an approved listening build. Windows Actions and user listening must decide whether it improves the sound. The old FDTD code remains available for comparison and should not be represented as the active audio path.
