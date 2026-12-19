# Current development status

**Status date:** 2026-12-20  
**Branch:** `physics/soundboard-modal-redesign`  
**Current source head:** `94e7146daf44722abb35db7279904aa2dde10017`  
**PR:** [#4](https://github.com/udjd2772/Gameand/pull/4), open against `main`.

## Latest Windows verification

| Check | Push #1013 | PR #1014 |
|---|---:|---:|
| Windows x64 / MSVC configure | Pass | Pass |
| Standalone and VST3 build | Pass | Pass |
| CTest | 19/19 passed | 19/19 passed |
| Windows artifact upload | Pass | Pass |
| PR candidate release | — | Published |

Runs: [Push #1013](https://github.com/udjd2772/Gameand/actions/runs/50512673960) · [PR #1014](https://github.com/udjd2772/Gameand/actions/runs/50512677732).

The PR release is [candidate-build-1014](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1014), with [Windows x64 ZIP](https://github.com/udjd2772/Gameand/releases/download/candidate-build-1014/Gameand-1014-Windows-x64.zip). It is an engineering candidate, not a listening-approved instrument.

## Active soundboard model

The production board is assembled as a two-dimensional orthotropic Kirchhoff–Love plate. The current generic setup uses an 8×6 structured rectangular mesh, four C1 Hermite degrees of freedom per node, explicit clamped-perimeter constraints, and a 48-mode mass-normalized generalized eigenbasis. At 48 kHz, the production basis has 252 full degrees of freedom and 140 free degrees of freedom.

The board's current parameter set is generic: 1.70 m × 1.30 m plate, 7.0 kg/m² areal density, spruce elastic inputs, and a uniform material-axis angle. Eight spatial bridge ports connect the course bank to the board. The board does not yet represent a measured named piano's rim, rib network, bridge geometry, or modal residues.

## ZOH dynamics and physical velocity

Every damped plate mode advances displacement and velocity with the exact FP64 zero-order-hold transition for force held over an output sample. The board exposes:
- physical endpoint velocity from its propagated modal velocity state;
- sample-average, force-conjugate velocity for discrete input-work accounting;
- next-sample midpoint displacement for the course/board coupling solve.

These quantities are distinct and are tested independently. The plate's discrete energy ledger uses (E=\tfrac12(v^2+\omega^2q^2)), interval work (W=F(q_{n+1}-q_n)), and interval loss (D=E_n+W-E_{n+1}).

## Latest measured numerical results

- A4 course-bridge source estimate: **440.285 Hz**; target 440 Hz with unchanged ±1% acceptance.
- Course-bridge periodicity: **0.993847**.
- Radiated-pressure dominant-periodicity diagnostic: **436.38 Hz**, with pressure periodicity 0.997006. This is an output diagnostic, not the source-side pitch measurement.
- Maximum relative plate eigenpair residual: **3.42941e-10**.
- Maximum modal mass-normalization error: **3.64153e-14**.
- Maximum mass-orthogonality error: **3.02964e-15**.
- Single-note soundboard discrete port-work relative residual: **4.78155e-16**.
- Sixteen-note functional discrete port-work relative residual: **1.362e-13**.

No performance timing acceptance gate is used in these runs. The 12- and 16-note tests are functionality/numerical checks.

## Open engineering gates

1. Fit geometry, support conditions, modal frequencies, mode shapes and bridge-point mobility to a named instrument's measurements.
2. Represent the actual rim, ribs, bridge line, crown and frame constraints in the structural model.
3. Validate bridge-force transfer, total course/board interface work, hammer/felt calibration and damping against measurement.
4. Improve front/rear radiation, case/lid scattering and room response using measured acoustic data.
5. Complete real-instrument listening assessment.

**Listening approval: NOT APPROVED.** CI success is not an acoustic acceptance decision.
