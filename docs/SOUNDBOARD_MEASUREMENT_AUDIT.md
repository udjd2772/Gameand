# Soundboard measurement and calibration audit

## Experimental reference

Hideo Suzuki, “Vibration and sound radiation of a piano soundboard,” *Journal of the Acoustical Society of America*, 80(6), December 1986, pp. 1573–1582. The study examined a Steinway Model L grand soundboard with rim and brace, without strings and cast-iron plate. It measured acceleration and pressure transfer functions at multiple surface points, extracted modal frequencies and damping, and examined surface intensity, radiated power and radiation efficiency.

The paper reports low-order resonances near 49.7, 76.5, 85.3, 116.1, 135.6 and 161.1 Hz. The 85.3 Hz mode was strongly associated with a rim resonance and changed when the rim was damped. Loss factors were reported around 0.064 for the first mode and approximately 0.02–0.03 for higher modes.

These values are specific to the tested board, rim, brace, measurement area and excitation locations. They are reference measurements, not universal coefficients and not a direct target spectrum for the current Gameand rectangle.

## Current production plate

The active board uses a generic 1.70 m × 1.30 m orthotropic rectangular plate with clamped perimeter constraints and a generic spruce material set. It is assembled using a two-dimensional C1 Hermite finite-element formulation and uses 48 FP64 generalized modes. Eight bridge ports provide spatial force and response coupling. Radiation is currently estimated with a baffled front-face surface-velocity model and a far-field propagation delay.

The model has not been fitted to Suzuki's measured mode shapes, mobility or acoustic transfer. No measured rim, bridge, rib or crown geometry has been incorporated into the production parameters.

## Required calibration data

For a named target instrument, obtain:
- modal frequencies, mode shapes and damping from measured board accelerance or mobility;
- complex bridge-point mobility/admittance at each relevant bridge section;
- board geometry, thickness, crown, rim/frame restraints and rib layout;
- bridge location, width, downbearing and attachment compliance;
- front- and rear-face radiation transfer and the relevant case/lid geometry;
- synchronized microphone and bridge-acceleration recordings for selected notes and registers.

Fit the structural and radiation models to one internally consistent dataset. Keep fitted, measured and assumed parameters explicitly distinguished. A scalar output gain or global frequency multiplier is not a substitute for spatial mobility and mode-shape calibration.

## Acceptance

Numerical eigenpair closure and finite output are necessary but insufficient. Before listening approval, compare measured and predicted modal frequencies, mode shapes, point mobility magnitude/phase, decay, radiated pressure and register-dependent note spectra. Listening remains a separate final gate.
