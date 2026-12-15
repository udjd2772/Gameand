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


## Modal-engine redesign (2026-12-15; next Windows build pending)

The first modal-engine branch replaced the old near-bridge velocity pickup with analytic stiff-string modes and a shared soundboard modal bank. The next iteration now improves the attack mechanism:
- Each voice has 48 analytic stiff-string modes with frequency-dependent modal damping and a finite-width strike footprint.
- The hammer is a moving point mass. Contact is unilateral and finite in duration: felt force combines a compression^1.5 elastic law with a velocity-dependent dissipative term.
- The equal-and-opposite felt force drives the string modes at the hammer location; the hammer responds to the same force. This is a coupled hammer/string contact approximation, not an instantaneous modal impulse.
- Contact duration, maximum felt compression, velocity response, modal periodicity, and soundboard excitation are covered by the expanded physics test.
- All active strings still feed a shared 12-mode soundboard bank. Its frequencies, damping, coupling, and radiation weights remain provisional and need calibration against measured grand-piano data.
- This model still omits measured felt hysteresis/shank flex, three-string courses, dynamic bridge impedance, full spatial soundboard modes, dampers/pedals, longitudinal waves, and acoustic radiation directivity. It must not yet be described as a validated piano model.

## Latest verified build

- Windows Actions run [49537894067](https://github.com/udjd2772/Gameand/actions/runs/49537894067) succeeded for commit `0ef3f0c`. That run validated the test-target separation only; it predates the nonlinear hammer changes.
- The nonlinear hammer changes are committed after that run. A fresh Windows x64 build and both physics test executables are required before producing a test artifact.
- A successful CI build is not proof of piano sound quality. The next artifact, if tests pass, will be labelled experimental and not a release-ready listening version.
