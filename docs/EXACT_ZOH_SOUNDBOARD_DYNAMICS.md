# Exact zero-order-hold soundboard dynamics

## Two-state modal update

A bridge load is held over one audio interval. Each mass-normalized plate mode follows

\[
\ddot q+2\sigma\dot q+\omega_0^2q=F_n,
\qquad t_n\leq t<t_{n+1}.
\]

With \(\omega_d=\sqrt{\omega_0^2-\sigma^2}\), \(r=e^{-\sigma\Delta t}\),
\(c=\cos(\omega_d\Delta t)\), and \(s=\sin(\omega_d\Delta t)/\omega_d\),
the exact ZOH transition is

\[
\begin{bmatrix}q_{n+1}\\v_{n+1}\end{bmatrix}
=
r\begin{bmatrix}c+\sigma s&s\\-\omega_0^2s&c-\sigma s\end{bmatrix}
\begin{bmatrix}q_n\\v_n\end{bmatrix}
+
\begin{bmatrix}(1-r(c+\sigma s))/\omega_0^2\\rs\end{bmatrix}F_n.
\]

This advances displacement and velocity together. It preserves the force history of successive interval-held loads; a position-only recurrence with one force coefficient does not.

## Bridge power and energy

The production course/board interface uses the next-sample midpoint displacement
\((q_n+q_{n+1})/2\) and interval-average velocity
\((q_{n+1}-q_n)/\Delta t\). Therefore constant interval force work is exactly
\(F_n(q_{n+1}-q_n)\). The eight-port affine displacement and velocity maps use the same transition coefficients as audio rendering.

For mass-normalized modes, physical stored energy is
\(E=\tfrac12(v^2+\omega_0^2q^2)\). Interval dissipation is calculated from
\(D=E_n+W_n-E_{n+1}\), including damping during forced intervals.

## Per-key tension solve

The pitch-tuning helper uses the exact sampled two-state transfer. Its displacement numerator contains the current-interval force term and the preceding-interval force term; its denominator is the trace/determinant polynomial of the same ZOH state matrix. The midpoint output uses the same \((1+z)/2\) operator as the course/board interface. The 48-mode residues and eight-zone interpolation are unchanged. No empirical pitch offset or test relaxation is used.

The realization and state are FP64. Numerical validation does not constitute listening approval or calibrated-piano validation.


## Velocity observations

The public bridge kinematics now project the propagated modal velocity state
at the current sample boundary. This is the physical endpoint velocity of the
continuous damped-oscillator state, not a backward-difference estimate.
The separate power-conjugate port value remains the interval-average velocity
\((q_{n+1}-q_n)/\Delta t\); it is the quantity used in the discrete work
identity. These two values are intentionally distinct for a damped oscillator
under interval-held force and must not be substituted for one another.
