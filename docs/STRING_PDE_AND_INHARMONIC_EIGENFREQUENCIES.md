# Complete stiff-string PDE and inharmonic eigenfrequencies

**Date:** 2026-12-19  
**Scope:** governing equations and source-to-code documentation only. No runtime physics or audio code is changed.

See also [PIANO_SCALING_AND_WILLEY_INHARMONICITY_DATA.md](PIANO_SCALING_AND_WILLEY_INHARMONICITY_DATA.md) for the Engelbrecht–Mägi–Stulov Parlour scale and the 88-key Anthony Willey average-B reference series. The Willey coefficients are generic priors rather than a measured current-instrument fit.

## 1. Variables

Let \(y(x,t)\) be transverse displacement (m), \(x\in[0,L]\) the speaking-length coordinate (m), \(L\) the speaking length (m), \(\mu\) mass per unit length (kg m\(^{-1}\)), \(T\) axial tension (N), \(E\) Young's modulus (Pa), \(A\) cross-sectional area (m\(^2\)), \(I_A\) the second moment of area (m\(^4\)), and \(EI_A\) the bending rigidity (N m\(^2\)). For a circular monofilament core of radius \(r\),
\[
A=\pi r^2,\qquad I_A=\frac{\pi r^4}{4},\qquad EI_A=\frac{E\pi r^4}{4}.
\]
For wound strings, \(\mu\) includes winding mass, while \(EI_A\) is an effective core/winding bending rigidity; the monofilament formula must not be evaluated using the string's outside winding diameter.

## 2. Full damped transverse PDE

The uniform Euler-Bernoulli stiff-string equation with frequency-independent and frequency-dependent losses is
\[
\boxed{
\mu\frac{\partial^2 y}{\partial t^2}
=
T\frac{\partial^2 y}{\partial x^2}
-EI_A\frac{\partial^4 y}{\partial x^4}
-2\mu\sigma_0\frac{\partial y}{\partial t}
+2\mu\sigma_1\frac{\partial^3 y}{\partial x^2\partial t}
+p_{\rm ext}(x,t)
}
\tag{1}
\]
or equivalently
\[
\boxed{
\mu y_{tt}+2\mu\sigma_0y_t-2\mu\sigma_1y_{xxt}
-Ty_{xx}+EI_Ay_{xxxx}=p_{\rm ext}(x,t).
}
\tag{2}
\]
Here \(\sigma_0\) has units s\(^{-1}\), \(\sigma_1\) has units m\(^2\) s\(^{-1}\), and \(p_{\rm ext}\) is transverse force per unit length (N m\(^{-1}\)). The mixed loss term has the sign shown: for a sine mode \(y_{xxt}=-k_n^2\dot q_n\), so it adds positive modal damping. A distributed hammer patch can be represented by \(p_h(x,t)\), with \(\int_0^L p_h\,dx=F_h(t)\). A spatial damper term can be included in \(p_{\rm ext}\) as \(-c_d(x,t)y_t\); the production course instead uses a finite-pad, mode-dependent damper approximation.

### Pinned endpoint conditions and initial data

For an ideal pinned (simply-supported) stiff string,
\[
\boxed{
y(0,t)=y(L,t)=0,\qquad y_{xx}(0,t)=y_{xx}(L,t)=0.
}
\tag{3}
\]
The first pair fixes transverse displacement; the second pair sets bending moment \(M=-EI_Ay_{xx}\) to zero. Initial conditions are
\[
y(x,0)=\phi(x),\qquad y_t(x,0)=\psi(x).
\tag{4}
\]
These are not clamped conditions. A clamped fourth-order model instead imposes
\[
y(0,t)=y(L,t)=0,\qquad y_x(0,t)=y_x(L,t)=0.
\tag{5}
\]
The clamped problem has a different characteristic equation and does not share the same \(k_n=n\pi/L\) closed form. Real piano terminations are not universally perfect pins or perfect clamps; bridge/agraffe compliance, friction, downbearing and support asymmetry matter.

### Moving bridge coordinate in the production course

The active course represents the bridge termination by a moving generalized coordinate \(x_b(t)\). Its kinematic basis is
\[
\boxed{
y(x,t)=\frac{x}{L}x_b(t)+
\sum_{n=1}^{N}q_n(t)\sin\left(\frac{n\pi x}{L}\right).
}
\tag{6}
\]
Thus \(y(0,t)=0\) and \(y(L,t)=x_b(t)\); setting \(x_b=0\) recovers the pinned eigenproblem. The modal inertial coupling of the linear bridge shape to sine mode \(n\) is
\[
C_n=\mu\int_0^L\frac{x}{L}\sin\left(\frac{n\pi x}{L}\right)dx
=\frac{\mu L(-1)^{n+1}}{n\pi}.
\tag{7}
\]
This is the coefficient used by the production course bridge/string generalized-coordinate coupling. It is not an eigenfrequency correction; the complete moving bridge and soundboard can shift the poles of the assembled system.

## 3. Complete pinned-string inharmonic eigenfrequency formula

Let
\[
k_n=\frac{n\pi}{L},\qquad n=1,2,\ldots.
\tag{8}
\]
For the undamped homogeneous PDE, use \(y=q_n(t)\sin(k_nx)\). The resulting modal equation is
\[
\boxed{
\omega_n^2=\frac{T}{\mu}k_n^2+\frac{EI_A}{\mu}k_n^4.
}
\tag{9}
\]
Define the dimensionless inharmonicity coefficient
\[
\boxed{
B=\frac{\pi^2EI_A}{TL^2}.
}
\tag{10}
\]
The flexible-string limiting fundamental (the fundamental when \(EI_A=0\)) is
\[
f_\circ=\frac{1}{2L}\sqrt{\frac{T}{\mu}}.
\tag{11}
\]
Combining (8)–(11) gives the full pinned stiff-string partial series
\[
\boxed{
f_n=\frac{\omega_n}{2\pi}
=n f_\circ\sqrt{1+Bn^2},\qquad n=1,2,\ldots.
}
\tag{12}
\]
The distinction between \(f_\circ\) and the actual stiff-string fundamental is essential:
\[
\boxed{f_1=f_\circ\sqrt{1+B}.}
\tag{13}
\]
If a measured or prescribed actual fundamental \(f_1\) is the reference, the same spectrum must be written
\[
\boxed{
f_n=n f_1\sqrt{\frac{1+Bn^2}{1+B}}.
}
\tag{14}
\]
Equation (14), not \(nf_1\sqrt{1+Bn^2}\), preserves the specified first partial. The partial inharmonicity ratio and cents relative to the harmonic partial \(nf_1\) are
\[
I_n=\frac{f_n}{nf_1}=\sqrt{\frac{1+Bn^2}{1+B}},
\tag{15}
\]
\[
\boxed{
I_{n,\mathrm{cents}}
=1200\log_2 I_n
=600\log_2\left(\frac{1+Bn^2}{1+B}\right).
}
\tag{16}
\]
For a circular solid core,
\[
\boxed{B=\frac{\pi^3Er^4}{4TL^2}.}
\tag{17}
\]
For a wound piano string, use an effective bending rigidity and total linear density; the solid-cylinder expression is not a winding model.

The tension required to produce an actual fundamental \(f_1\) follows by rearranging (9) for \(n=1\):
\[
\boxed{
T=\frac{\mu(2\pi f_1)^2}{(\pi/L)^2}
-EI_A\left(\frac{\pi}{L}\right)^2.
}
\tag{18}
\]
A non-positive value is inadmissible for this model.

## 4. Modal damping and nonlinear geometric stretching

With the two PDE loss terms and an additional mode-specific damper, the sine-basis equation is
\[
\boxed{
\ddot q_n+
2\left(\sigma_0+\sigma_1k_n^2+\sigma_{d,n}(t)\right)\dot q_n
+\omega_n^2q_n
=\frac{Q_n(t)}{m_n},
\qquad m_n=\frac{\mu L}{2},
}
\tag{19}
\]
where \(Q_n=\int_0^L p_{\rm ext}(x,t)\sin(k_nx)\,dx\). The production course uses the spatial-loss parameterization \(\sigma_0+\sigma_1k_n^2\). Do not confuse it with the separate ModalString parameterization \(\sigma_n=\sigma_0+\sigma_{1,\omega}\omega_n^2+\sigma_d\); the latter coefficient has units seconds and is a frequency-squared modal loss prior, not the \(\sigma_1\) of Eq. (1).

A separate small-slope extensible-string model with axially constrained endpoints may include amplitude-dependent geometric tension:
\[
\boxed{
\Delta T(t)=\frac{EA}{2L}\int_0^L y_x(x,t)^2\,dx,\qquad
T_{\rm eff}(t)=T_0+\Delta T(t).
}
\tag{20}
\]
Replace \(T\) by \(T_{\rm eff}(t)\) in the tension term of Eq. (1). With a sine expansion, orthogonality gives
\[
\boxed{
\Delta T(t)=\frac{EA}{4}\sum_n k_n^2q_n(t)^2.
}
\tag{21}
\]
This is a nonlinear stretching term, distinct from the linear bending inharmonicity \(B\). ModalString contains this term using its axial \(EA\) parameter. The active processor MIDI path uses CoupledPianoCourse, whose current string basis uses constant per-string \(T\) and does not include Eqs. (20)–(21).

## 5. Exact code correspondence

| Equation / term | Code location | Current meaning |
|---|---|---|
| \(k_n=n\pi/L\), Eq. 8 | CoupledPianoCourse::prepare | Pinned sine-mode wavenumbers |
| \(\omega_n^2=(T/\mu)k_n^2+(EI_A/\mu)k_n^4\), Eq. 9 | CoupledPianoCourse::prepare | Direct production modal-basis frequency calculation |
| \(\sigma_0+\sigma_1k_n^2\), Eq. 19 | CoupledPianoCourse::prepare | Production frequency-dependent modal loss |
| finite-pad \(\sigma_{d,n}\) | CoupledPianoCourse::prepare / evaluate | Mode-specific damper approximation |
| moving bridge shape / \(C_n\), Eqs. 6–7 | CoupledPianoCourse::stringAtStrike and bridge coupling arrays | Bridge generalized coordinate |
| tension inversion, Eq. 18 | PianoScale::tensionForFundamental | Actual \(f_1\) matched using the stiff-string formula |
| normalized spectrum, Eq. 14 | ModalString::prepare | B-normalized partials using actual fundamental input |
| \(EI_A=BTL^2/\pi^2\) | ModalString::prepare | Conversion from inharmonicity B to bending rigidity |
| geometric stretch, Eq. 21 | ModalString::renderBridgeForce | Present in ModalString, not in active CoupledPianoCourse |

The formula in Eqs. (12) and (14) is exact for a uniform Euler-Bernoulli string with ideal pinned ends. It is not an exact solution for a clamped string, a wound/stepped string, a compliant moving bridge, or the complete coupled string–bridge–soundboard system. The production frequencies are the uncoupled string basis frequencies; the assembled system can have shifted coupled poles. Effective string parameters and endpoint conditions still require measured calibration.

## 6. References

1. Xavier Gràcia and Tomás Sanz-Perela, “The wave equation for stiff strings and piano tuning,” *Reports@SCM*, 3(1), 1–16 (2017). [Institutional record](https://hdl.handle.net/2117/101752). The paper derives the stiff-string PDE, distinguishes pinned \(X=X''=0\) from clamped \(X=X'=0\), and derives the exact pinned spectrum in Eqs. (3), (8), and (14)–(16). [Open PDF](https://web.mat.upc.edu/tomas.sanz/static/assets/papers/GraciaSanz-pianotuning.pdf).
2. Jonathan A. Kemp, “On inharmonicity in bass guitar strings with application to tapered and lumped constructions,” *SN Applied Sciences*, 2, article 636 (2020), [DOI 10.1007/s42452-020-2391-2](https://doi.org/10.1007/s42452-020-2391-2). Equation 7 supplies the frequency-dependent PDE loss terms; its nonuniform/wound-string discussion bounds the uniform model's applicability.
3. Euphonics, “5.4.3 Natural frequencies of a stiff string,” [section 5.4.3](https://euphonics.org/5-4-3-natural-frequencies-of-a-stiff-string/), Eqs. 7 and 11; secondary cross-check for the modal frequency expression and circular-core rigidity.
4. C. Karp, “The Inharmonicity of Strung Keyboard Instruments,” *Acustica* 60 (1986), [author-hosted paper](https://loopholes.blog/wp-content/publications/Karp-Inharmonicity-1986.pdf), especially its pinned/clamped comparison and discussion of real keyboard-string supports.

This is an equation and code-mapping record. It does not copy source implementation code or certify acoustic calibration.
