# Production orthotropic plate generalized eigenbasis

## Model and discretization

The production soundboard is a two-dimensional orthotropic Kirchhoff–Love plate. The structured mesh uses four C1 Hermite degrees of freedom at each node: transverse displacement (w), slopes (w_x,w_y), and mixed derivative (w_{xy}). Element stiffness retains the complete orthotropic bending tensor, including mixed bending terms. Consistent mass is assembled from the configured areal density.

The current production setup is an 8×6 element rectangular plate, 1.70 m × 1.30 m, with 7.0 kg/m² areal density, generic spruce elastic inputs, uniform material-axis angle, and explicit clamped-perimeter degrees of freedom. The full matrix dimension is 252 and the free dimension is 140.

## Generalized problem

The offline solver constructs symmetric stiffness and mass matrices and solves

[
K\phi_m=\lambda_m M\phi_m,\qquad f_m=\frac{\sqrt{\lambda_m}}{2\pi}.
]

Returned eigenvectors are mass-normalized. The production request is 48 lowest modes. A dense FP64 Cholesky-whitened symmetric solve is used for supported small systems; the sparse generalized eigensolver remains available for larger systems. The solver computes direct residuals against the assembled sparse operators.

## Windows verification

Push #1013 and PR #1014 both passed the Windows x64/MSVC build and CTest 19/19. The production basis had:
- maximum relative generalized eigenpair residual: 3.42941e-10;
- maximum mass-normalization error: 3.64153e-14;
- maximum off-diagonal mass-orthogonality error: 3.02964e-15.

The soundboard state transition and bridge-port maps consume this same eigenbasis. No separate modal frequency or mode-shape bank is used for radiation.

## Limitations

The present rectangular geometry and clamped edge condition are generic. The production material/geometry is not fitted to a named piano. Instrument-specific rim/rib/frame/bridge geometry, modal shapes, modal residues, measured point mobility, damping and acoustic radiation remain to be identified and validated.
