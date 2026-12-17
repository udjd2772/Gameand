# FP64 generalized symmetric eigen-solver foundation — 2026-12-18

## Purpose

The production soundboard is still a diagonal product approximation. A geometry/material-dependent redesign requires

    K phi = lambda M phi,   omega = sqrt(lambda)

with one consistent set of eigenvectors used for modal mass normalization, bridge residues and radiation coupling. This commit adds an offline dense numerical foundation only; it does not implement a plate FEM or improve the current piano tone.

## Numerical method

- Validate finite, symmetric stiffness and mass matrices.
- Require symmetric positive-definite M and compute FP64 Cholesky factorization M=L*L^T.
- Whiten the generalized problem C=L^-1*K*L^-T.
- Solve the real symmetric standard problem using Jacobi rotations.
- Back-transform eigenvectors with phi=L^-T*y and sort eigenvalues ascending.
- The result contract is mass orthonormality Phi^T*M*Phi=I and eigenpair residual closure K*phi-lambda*M*phi approximately zero.

The solver allocates memory and is strictly offline. It is not called from processBlock, MIDI handling, or the audio callback. The dense dimension is bounded at 512; realistic plate meshes require sparse assembly and sparse eigensolving.

## Regression coverage

A coupled two-degree-of-freedom case with non-diagonal mass checks eigenpair residuals and mass orthogonality. A diagonal analytic case checks exact stiffness/mass ratios. Invalid tests reject indefinite mass, asymmetric stiffness, non-finite values and zero dimension.

## Limitations and next gates

1. Implement and verify Reissner-Mindlin/MITC4 plate elements with geometry, orthotropic laminate properties, thickness, ribs, bridge and rim constraints.
2. Assemble sparse symmetric K and M, including rigid-body constraints and conditioning checks.
3. Validate sparse eigensolving against dense reference cases before realistic meshes.
4. Derive bridge residues, modal masses and radiation from the same normalized eigenvectors.
5. Compare frequencies, mode shapes and point mobility against published and measured references before replacing production modes.

No production modal frequencies, coefficients, precision, integration step, or audio output changed.
