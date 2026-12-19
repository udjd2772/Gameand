# Current research-to-code traceability

This document maps current physical-model components to their research basis and to the tests that exercise them. References provide equations and design constraints; they do not imply that the present generic parameter set reproduces a measured named piano.

## String and course mechanics

- **Stiff-string dispersion and loss:** Bensa, Bilbao, Kronland-Martinet and Smith (2003), “The simulation of piano string vibration,” *JASA* 114(2), 1095–1107, DOI 10.1121/1.1587146. Code: `source/physics/CoupledPianoCourse.cpp`, `StiffString.cpp`. Tests: `CoupledPianoCourseTests.cpp`, `StiffStringTests.cpp`.
- **Finite-difference struck-string model:** Chaigne and Askenfelt (1994), “Numerical simulations of piano strings. I,” *JASA* 95(2), 1112–1118, DOI 10.1121/1.408459; and part II, DOI 10.1121/1.408549. These support the struck-string/contact model and measurable validation variables.
- **Hammer felt:** Boutillon (1988), “Model for piano hammers,” *JASA* 83(2), 746–754, DOI 10.1121/1.396117; Stulov (1995), “Hysteretic model of the grand piano hammer felt,” *JASA* 97(4), 2577–2585, DOI 10.1121/1.411912. Code: `PianoHammerFeltCalibration.cpp`, `CoupledPianoCourse.cpp`. The current implementation remains a provisional parameterization pending measured force/compression data.
- **Coupled piano model and energy methods:** Chabassier, Chaigne and Joly (2014), *ESAIM: M2AN* 48, 1241–1278, DOI 10.1051/m2an/2013136; Chabassier, Duruflé and Joly (2016), numerical aspects. Code: `CoupledPianoCourse.cpp`, `PluginProcessor.cpp`. The current port's local work identities do not prove a complete measured-piano energy balance.

## Scale and inharmonicity

- **Active mensura:** `PianoScale.cpp` stores the 88-note Estonia-Minion design scale. The published values are a design scale for that piano, not measured per-string tolerances for the current target.
- **Effective tension:** `PianoScale::tensionForFundamental` inverts the stiff-string continuum fundamental while retaining the published nominal tension as provenance. The processor computes core bending stiffness from the listed steel-core diameter and a steel modulus assumption.
- **Unison tuning:** `PianoUnisonTuning.cpp` applies a synthetic register-dependent spread. It is not a transcription of measured unison offsets.
- **Reference inharmonicity:** Engelbrecht, Mägi and Stulov (1999), DOI 10.3176/eng.1999.2.06, provides a detailed Parlour mensura; its (sigma) column is relative stress, not inharmonicity (B). Anthony Willey's PTG 2020 88-key series contains generic average (B) values gathered from multiple pianos. The CSV is a reference prior only and is not automatically used by the renderer.

## Two-dimensional orthotropic soundboard

- **Material model:** Boutillon and Ege (2013), *Journal of Sound and Vibration* 332, 4261–4279, DOI 10.1016/j.jsv.2013.03.015. Code: `OrthotropicPlateMaterial.h`, `OrthotropicKirchhoffPlateElement.h`.
- **C1 plate interpolation and assembly:** code in `OrthotropicKirchhoffPlateElement.h`, `OrthotropicPlateMesh.h`, and `CoupledOrthotropicPlateEigenmodes.h`. The element has four Hermite degrees of freedom at each corner and retains the complete orthotropic bending tensor.
- **Generalized eigenbasis:** (K\phi=\lambda M\phi), with mass normalization and direct residual evaluation. Code: `GeneralizedSymmetricEigen.cpp`, `CoupledOrthotropicPlateEigenmodes.h`. The current production setup uses 48 modes.
- **Sampled dynamics and port power:** `CoupledOrthotropicPlateSoundboard.h`, `ModalPiano.cpp`, and `PluginProcessor.cpp`. The physical endpoint velocity and interval-average force-conjugate velocity are separately represented and tested.
- **Measured board/radiation reference:** Suzuki (1986), “Vibration and sound radiation of a piano soundboard,” *JASA* 80(6), 1573–1582. The measurements are specific to the tested board/rim/brace and are not copied as universal preset coefficients.
- **Soundboard modelling comparison:** Miranda Valiente, Squicciarini and Thompson (2024), *JASA* 155(5), 3213–3232, DOI 10.1121/10.0025925. The study motivates comparing structural-model choices through string vibration and measured mobility, not by matching a single global gain.

## Current regression mapping

- `CoupledOrthotropicPlateEigenmodesTests.cpp`: coupled generalized eigenpairs, residuals, mass normalization and orthogonality.
- `CoupledOrthotropicPlateSoundboardTests.cpp`: ZOH state response, midpoint and port maps, exact input work and energy balance.
- `ModalPianoTests.cpp`: production soundboard port response and independent physical endpoint-velocity reference.
- `CoupledPianoCourseTests.cpp`: string/hammer/course dynamics and external bridge work diagnostics.
- `ProcessorRenderTests.cpp`: actual JUCE MIDI path, output finiteness and source-side pitch acceptance.

## Calibration boundaries

The current plate dimensions, edge support, material orientation, damping and radiation observation setup are generic inputs. The model is not fitted to a measured instrument's complete rim/rib/bridge geometry, complex bridge mobility, mode shapes, modal residues, both-face radiation, case/lid response or room transfer. Those remain required before acoustic or listening acceptance.
