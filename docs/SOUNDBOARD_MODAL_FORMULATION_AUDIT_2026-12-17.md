# Soundboard modal formulation audit — 2026-12-17

## Finding

The production soundboard currently evaluates 1,083 independent second-order modal recurrences using frequencies formed from a diagonal, separable clamped-beam product approximation. The basis functions enforce zero displacement and zero slope at the four rectangular edges. They are useful spatial trial functions, but the current frequency formula is **not the solution of the full two-dimensional orthotropic plate Ritz eigenproblem**.

The implementation must not describe the resulting frequencies as full Ritz eigenfrequencies or treat the 1,083 entries as validated physical eigenmodes.

## Why the distinction matters

For a Kirchhoff–Love orthotropic plate with displacement expansion

\[
w(x,y,t)=\sum_i q_i(t)\,\phi_i(x,y),\qquad
\phi_i(x,y)=X_{m_i}(x)Y_{n_i}(y),
\]

the generalized eigenproblem is

\[
\mathbf K\mathbf q=\omega^2\mathbf M\mathbf q.
\]

The mass matrix is

\[
M_{ij}=\int_A \rho h\,\phi_i\phi_j\,dA.
\]

For the conventional orthotropic bending energy, the stiffness bilinear form contains contributions proportional to

\[
D_{11}\int_A \phi_{i,xx}\phi_{j,xx}\,dA,
\quad
D_{22}\int_A \phi_{i,yy}\phi_{j,yy}\,dA,
\]

\[
D_{12}\int_A
(\phi_{i,xx}\phi_{j,yy}+\phi_{i,yy}\phi_{j,xx})\,dA,
\quad
4D_{66}\int_A \phi_{i,xy}\phi_{j,xy}\,dA.
\]

The product basis does not make every cross-bending integral diagonal. In particular, the first-derivative Gram matrices of clamped-beam functions generally have off-diagonal terms; the orthotropic cross-bending terms therefore couple distinct product functions. Computing a separate scalar frequency from effective wave numbers discards those off-diagonal couplings.

For the spruce material values currently cited (\(E_L=15.8\) GPa, \(E_R=0.85\) GPa, \(G_{LR}=0.84\) GPa, \(\nu_{LR}=0.3\)), plane-stress reciprocity gives \(\nu_{RL}=\nu_{LR}E_R/E_L\). The plate constants are separately

\[
D_{11}=\frac{E_Lh^3}{12(1-\nu_{LR}\nu_{RL})},\quad
D_{22}=\frac{E_Rh^3}{12(1-\nu_{LR}\nu_{RL})},
\]
\[
D_{12}=\frac{\nu_{LR}E_Rh^3}{12(1-\nu_{LR}\nu_{RL})},\quad
D_{66}=\frac{G_{LR}h^3}{12}.
\]

The current diagonal dispersion expression sees only the combined coefficient \(D_{12}+2D_{66}\). Its ratio to \(\sqrt{D_{11}D_{22}}\) is 0.5257913865833348 for those material values, matching the existing scalar coefficient. That arithmetic is internally consistent for the **diagonal dispersion approximation**; it does not mean that the full stiffness operator can be represented by that single combined scalar. The off-diagonal generalized stiffness entries depend on the separate \(D_{12}\) and \(D_{66}\) integrals.

This is a model-form limitation, not a numerical tolerance issue. Adjusting the existing rigidity constants cannot recover the missing coupled eigenvectors or their correct bridge residues.

## Correct classification of current implementation

- 1,083 retained **diagonal product-mode states**, selected by the current approximate frequency formula below the configured ceiling.
- FP64 modal state and recurrence coefficients remain in use.
- Product shapes enforce clamped rectangular boundary displacement and slope.
- Spatial bridge-force and radiation projections use those same product shapes.
- No full generalized 2-D plate eigenproblem is currently solved.
- Rib, bridge, cutoff-corner and rim heterogeneity are not represented as geometry-resolved stiffness/mass operators.
- Current modal frequencies, modal masses, bridge residues and radiation weights are provisional model outputs, not measured instrument calibration.

## Required redesign path

1. Define an explicit plate geometry and material field, including thickness, orthotropic elastic constants, density, rib geometry, bridge topology, cutoff regions and boundary/rim conditions.
2. Assemble consistent FP64 generalized mass and stiffness operators from a documented weak form. Retain the full coupling terms; do not silently diagonalize them by assuming product-function orthogonality.
3. Solve for the lowest required eigenpairs with a numerically verified sparse/generalized eigensolver, or use a documented model reduction whose error is bounded against the full operator.
4. Normalize eigenvectors by generalized modal mass and calculate bridge-point residues from those eigenvectors. Validate reciprocity and positive modal mass.
5. Derive radiation transfer from the same physical mode shapes and radiating surface; do not reuse the diagonal approximation's radiation factors as if the eigenvectors were unchanged.
6. Compare frequencies, mode shapes, mobility/admittance and bridge residues against instrument-specific measured data. Published frequency lists from different pianos or manufacturing stages are contextual references, not interchangeable fitting targets.
7. Keep the existing diagonal product model as a named baseline for regression until the coupled model passes numerical and physical comparisons. Do not replace it with an unvalidated new solver.

## Production coupling remains a separate unresolved issue

The successful synchronized eight-course/full-board reference demonstrates that a force-conjugate discrete port solve is numerically achievable in a test. The real-time production path still uses a staggered sample-held interface. Its measured partitioned work residual is explained by the difference between the held geometric board velocity consumed by the course and the force-conjugate discrete-gradient velocity of the board recurrence. This must not be reported as a conservation pass or hidden by a tolerance.

The board-formulation redesign and the production port-coupling redesign are related but distinct workstreams. Solving the plate eigenproblem does not by itself close the current interface work gap.

## Source changes in this audit

- `source/physics/ModalPiano.cpp`: comments now identify the separable clamped-beam product basis as a diagonal modal approximation and explicitly state that off-diagonal 2-D cross-bending coupling is not solved.
- `tests/physics/ModalPianoTests.cpp`: diagnostics no longer label the first frequency or current bank as a full Ritz result.
- No modal equations, coefficients, precision, active mode count or audio output were changed in this terminology correction.

## References

- H. Suzuki, “Vibration and sound radiation of a piano soundboard,” *JASA* 80(6), 1573–1582 (1986), DOI: 10.1121/1.394321.
- F. Boutillon and K. Ege, “Vibroacoustics of the piano soundboard: Reduced models, mobility synthesis, and acoustical radiation regime,” *Journal of Sound and Vibration* 332(18), 4261–4279 (2013), DOI: 10.1016/j.jsv.2013.03.015.
- Corradi et al., “The soundboard of the piano: ...” *Applied Acoustics* 125 (2017), 113–127, DOI: 10.1016/j.apacoust.2017.04.010. Its Fazioli manufacturing-stage modal data must remain distinct from Suzuki's Steinway Model L data.
