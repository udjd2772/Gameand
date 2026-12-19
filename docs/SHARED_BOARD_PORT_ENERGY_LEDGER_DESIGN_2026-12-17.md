# Shared board port — current sampled dynamics and work variables

## Production boundary

The shared soundboard is prepared from the same 48-mode, two-dimensional orthotropic plate eigenbasis used by its radiation renderer. Eight bridge zones map note positions to spatial board ports. The processor solves for the sample's course reactions and the board's next-sample port response before advancing the shared board state once.

## Exact ZOH state transition

For each mass-normalized plate mode,

[
\ddot q+2\sigma\dot q+\omega_0^2q=F_n
]

with force held constant over one sample interval. The exact transition advances both displacement and velocity. The matrices and input vectors are derived from the damped oscillator's exponential/trigonometric state transition and used consistently by rendering, port compliance, energy accounting and the key-tension transfer.

## Three distinct port quantities

- Physical endpoint velocity: projection of the propagated modal velocity state at the current sample boundary.
- Interval-average force-conjugate velocity: ((q_{n+1}-q_n)/\Delta t). This is used for exact work pairing with force held over the interval.
- Midpoint displacement: ((q_n+q_{n+1})/2). This is the displacement supplied to the sample-domain course/board interface.

Do not substitute physical endpoint velocity for interval-average power velocity.

## Board energy ledger

For a unit modal mass, (E_n=\tfrac12(v_n^2+\omega_0^2q_n^2)). The interval input work is (W_n=F_n(q_{n+1}-q_n)). The interval loss is (D_n=E_n+W_n-E_{n+1}). The eight-port affine velocity and midpoint maps are assembled from the same state transition as the renderer.

The ledger verifies the soundboard mode bank's sampled work identity. It does not, by itself, prove complete energy conservation of the nonlinear hammer/string/course, bridge contact, soundboard and radiated acoustic system as one calibrated instrument.

## Verification

Windows Push #1013 and PR #1014 passed CTest 19/19. The single-note board port-work relative residual was 4.78155e-16. The current model remains generic and is not listening-approved.
