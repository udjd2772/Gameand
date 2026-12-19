> **2026-12-20 — Stage 31: exact spring/plate Schur condensation in key tuning (Windows verification pending):** A second derivation review corrected Stage 30's initial first-order contact-stiffness reduction. The physical contact spring contributes both the bridge/plate cross block and the rank-one term to the plate modal stiffness block. Exact condensation therefore gives the complex dynamic stiffness \(K_c/(1+K_c C_b(\omega))\), not \(K_c-K_c^2 C_b(\omega)\). The key-tension solver now computes the damped 48-mode complex plate compliance (real and imaginary parts) using the exact production eight-zone interpolated modal residue and uses the real part of the exact condensed interface stiffness. The 48-mode modal eigenbasis, string/bridge equations, contact spring value, A4 pitch acceptance, and all other test thresholds remain unchanged. Windows/MSVC validation is pending. Stage 30's first-order expression is superseded; no pitch result from that intermediate version is accepted. Listening status remains **NOT APPROVED**.

> **2026-12-20 — Stage 30: include production soundboard modal compliance in per-key tension solve (Windows verification pending):** Stage 29's direct FP64 solve passed the unchanged 48-mode production eigenpair gate (maximum relative residual 3.42941e-10, maximum mass-norm error 3.64e-14, maximum M-orthogonality error 3.03e-15). The same run exposed a separate functional failure: the actual A4 course-bridge source measured 445.264 Hz, outside the unchanged ±1% target. The key-tension solver had condensed the strings and local bridge but omitted the spring-coupled production soundboard, whose corrected modal basis now changes the bridge dynamic stiffness. The processor now prepares the production plate before key setup, evaluates the real interpolated eight-zone modal residue at each key's bridge position, and includes the damped plate's real displacement compliance in the bridge Schur complement together with the existing 4.8e5 N/m contact spring. The modal-shape interpolation follows the same zone mapping as the audio path; no empirical pitch multiplier, output resampling, test relaxation, or gain correction is introduced. Bridge/string mechanics and the full 48-mode plate remain active. Windows/MSVC build and 19 CTests are pending; listening status remains NOT APPROVED.

> **2026-12-20 — Stage 29: direct generalized eigensolve for the production coupled plate (Windows verification pending):** Stage 28's diagnostic review identified a structural weakness in the sparse Lanczos route for the current 140-free-DOF production plate: each Lanczos operator application uses an iterative approximate mass solve, while the implementation subsequently treats the fully reorthogonalized basis as if its projected operator were exactly tridiagonal. The direct production test already showed that mass normalization and mutual M-orthogonality alone do not guarantee a small assembled-equation residual. The production-size and other systems up to 512 free DOFs now use the existing FP64 Cholesky-whitened dense generalized symmetric eigensolver, retaining the lowest requested modes and computing each returned mode's true sparse-operator residual. The sparse path remains for dimensions above 512. No residual threshold is relaxed; the 48-mode count, orthotropic plate formulation, material/geometry inputs, and audio-thread architecture are unchanged. Windows build and all 19 CTests are pending for this source commit. This is a numerical solver correction, not acoustic calibration or listening approval; status remains **NOT APPROVED FOR LISTENING**.

> **2026-12-20 — Stage 28: 48-mode generalized eigenpair residual diagnostics (Windows verification pending):** The Windows x64/MSVC run [#998 / 50500825465](https://github.com/udjd2772/Gameand/actions/runs/50500825465) for source `5c9d5d722299db68ac17d0b6b0aa2abf7c3954a2` configured and built Standalone/VST3 successfully, then CTest finished **18/19**. The sole failure was `gameand_coupled_orthotropic_plate_eigenmodes_tests`: the production 48-mode basis failed the direct `K phi = lambda M phi` relative-residual limit of `2e-6`. The preceding checks for all 48 modal mass norms and pairwise M-orthogonality passed. The processor-render test also passed; six-/twelve-/sixteen-note output in this run was functional-only, with no timing gate. Artifact collection and upload were skipped, so this run produced no Windows ZIP or Release.

> The previous test aborted at the final residual assertion without printing the direct residual values. The diagnostic update stores and, only when the 48-mode residual gate fails, prints every mode's frequency, eigenvalue, direct absolute residual, `||K phi||`, `||lambda M phi||`, normalized direct residual and solver-reported Lanczos residual estimate. Mass normalization and orthogonality maxima are printed with that table. The physical model, sparse solver, FP64 operations, 48-mode request, CG/Lanczos settings, denominator definition and all acceptance thresholds remain unchanged. This is instrumentation only; it neither repairs nor accepts the eigenbasis.

> Documentation policy runs [Push #972 / 50500819316](https://github.com/udjd2772/Gameand/actions/runs/50500819316) and [PR #973 / 50500825437](https://github.com/udjd2772/Gameand/actions/runs/50500825437) passed for the preceding documentation commit; they do not validate this test change. A fresh Windows Actions run is required. Listening approval remains **NOT APPROVED**.

> **2026-12-18 — Stage 16: 작은 보드 속도 포트 일률 상쇄 수정 및 실제 모드 컷오프 회귀검사 (Windows 검증 대기):** Stage 15 source `af54dc9ea15fbc1abdd4ce6e5fd3a02983a904ce`의 Windows Push candidate #935 (run 50312400721)은 Standalone/VST3 빌드 성공 후 CTest 20개 중 18개 통과로 종료했다. 실패 중 저주파 모드 검사는 실제 production board에서 요청된 최저 48개 고유모드가 모두 9,922.5 Hz 미만이었음에도 테스트가 반드시 48개 미만이어야 한다고 잘못 가정한 것이다. 물리적으로 컷오프 아래에 있는 모든 요청 모드를 유지하는 것이 올바르므로 production 경로에서 모드 수를 강제로 줄이지 않았다. Processor test의 포트 일률 값은 절대 잔차 (1.23373\times10^{-22}) J로 매우 작았지만, 상대 잔차 (2.49772\times10^{-7})로 종료됐다. 원인은 코스 내부 work ledger가 외부 보드 속도를 (v_b=v_c-(v_c-v_b))로 역산해, 큰 브리지 속도와 거의 같은 값의 차에서 작은 보드 속도 유효숫자를 잃는 경로였다. Stage 16에서는 외부 포트의 저장 속도 값을 직접 읽고, 내부 보드 모드가 있는 경우에는 동일한 boardShape·boardVelocity 합을 evaluate와 같은 순서로 계산한다. 작은 보드 속도 (10^{-8}) m/s에서도 force-average × velocity × sample period의 일률을 보존하는 별도 회귀시험을 추가했다. 저주파 integration test는 active mode count가 반드시 줄어야 한다는 잘못된 조건을 제거하고, 실제 활성 모드의 최고 주파수가 계속 (0.45 f_s) 미만인지 확인한다. 별도의 짧은 판 형상 회귀시험은 요청 고유모드가 실제로 컷오프를 가로지르는 경우 위쪽 모드가 제거되고 남은 고유벡터 열이 올바르게 압축되는지 검사한다. 변경 커밋: `04cad490daa8b1bdcf0120cfbc138eee34236f5d`, `3fe7f5f7cfd1ba4e4b2cea9f28d1f643e88573d3`, `1f29201bb7bbd883e18f5e16b98ce5c01373e8d9`, `cf924add0268616fa8620216db4a37ccf8fe99e7`. Windows Push candidate #951 (run ID 50315637012)은 Configure 단계 진행 중이며 C++ 빌드와 CTest는 아직 시작되지 않았다. 문서 정책 Push #908 및 PR #909는 통과했지만 바이너리 검증은 아니다. 청음 승인: **NOT APPROVED**.

> **2026-12-18 — Stage 15 sample-rate mode cutoff 및 포트 일 잔차 진단 (Windows 검증 대기):** Stage 14 source commit `6b7f4048`의 Windows Push run 50305879809 및 PR run 50305889404는 Standalone/VST3 빌드까지 성공했으나 CTest 20개 중 18개만 통과했다. 실패 2건은 22.05 kHz에서 향판 48개 모드가 그대로 남는 모드 컷오프 누락과 단일 음 course/board 이산 포트 일 상대 잔차 검사였다. Stage 15에서는 전체 요청 고유치 계산 후 (0.45 f_s) 이상인 모드를 고유벡터의 DOF-major 행렬에서 함께 제거하고, 이에 맞춰 row-major 고유벡터 열을 압축한다. 48 kHz는 기존 48모드 예산을 유지하고, 22.05 kHz는 9,922.5 Hz 미만의 모드만 활성화한다. Soundboard wrapper도 고정 48개 동일성 대신 실제 활성 개수와 컷오프를 검사한다. 단일 음 및 16음 실제 JUCE 렌더 테스트에는 포트 일의 최대 절대 잔차(J)와 상대 잔차를 함께 출력하도록 보강했으며 (10^{-8}) 통과 기준은 완화하지 않았다. Stage 15 source commit `af54dc9ea15fbc1abdd4ce6e5fd3a02983a904ce`; Windows Push candidate #935 (run ID 50312400721)은 현재 Standalone/VST3 컴파일 중이다. PR candidate #936 (run ID 50312412199)은 PR 브랜치가 문서 커밋으로 갱신되면서 취소되어 검증 증거가 아니다. 중간 커밋에 대한 Windows runs #929–#934는 후속 커밋으로 취소되었으며 각 이력은 DEVELOPMENT_LOG/RELEASES에 기록한다. 이 시점에서 빌드 성공·전체 CTest 통과·청음 승인을 주장하지 않는다. 청음 승인: **NOT APPROVED**.

> **2026-12-18 — Stage 13 Windows 판정 및 Stage 14 검증 확장:** Stage 13 source 9e006f73의 Windows x64/MSVC Push run 50303738039 및 PR run 50303747733은 Standalone/VST3 빌드 성공, CTest 20개 중 18개 통과/2개 실패로 종료했다. 실패는 근거 없는 평균 모빌리티 구간 검사(계산된 값 0.00136209 s/kg)와 향판 압력 자기상관을 현 기본주파수로 간주한 A4 추정(447.042 Hz)이다. A4 검사에서 중단되어 16음성 성능 게이트는 실행되지 않았다. Stage 14에서는 문헌/실측이 없는 scalar 범위만 제거하고 주파수별 유한성·수동성 검사를 유지한다. A4는 출력 압력의 지배 주기와 구별하여 실제 생산 코스의 브리지 속도를 선택적으로 캡처하고 해당 소스 신호로 피치를 검사한다. 생산 경로는 매 오디오 블록의 고정점 실패 샘플 수와 현/향판 이산 포트 일률 잔차를 기록하며 1음/16음 렌더 테스트에 잔차 조건을 추가한다. 새 Windows 검증 전까지 Stage 14는 검증 대기다. 청음 승인: **NOT APPROVED**.

> **2026-12-18 — 생산 현–향판 포트를 동기식 이산 힘-켤레 결합으로 교체 (검증 대기):** 실제 processBlock 경로가 이전 샘플의 순간 판 변위/속도를 현 코스에 고정하던 스태거드 연결을 제거하고, 8개 브리지 구역의 다음 샘플 중점 변위 및 힘-켤레 이산 속도 affine map을 이용해 모든 활성 코스의 반작용력을 하나의 FP64 고정점 시스템으로 풀이하도록 변경했다. 각 반복은 pre-sample 코스 상태의 작업 복사본에서 수행하고, 마지막 작업 상태만 실제 코스에 한 번 반영한 뒤 동일 힘 벡터를 향판에 적용한다. 오디오 스레드의 동적 할당/잠금은 추가하지 않았으며 최대 32회 반복과 수렴 잔차 진단을 둔다. 단일 음 및 16음 실제 JUCE 렌더 테스트에 수렴 조건을 추가했다. 이는 샘플 단위 power-port 속도 동기화 시도이며, 전체 인터페이스 스프링 저장에너지와 hammer/bridge 내부 서브스텝의 완전한 에너지 보존을 증명한 것은 아니다. Actions run 50302684212는 이전 stage-12 소스 검증이며 새 코드의 Windows Configure/Build/CTest는 아직 대기다. 청음 승인: **NOT APPROVED**.

> **2026-12-18 — FEM 전역 초기응력 조립 추가 (검증 대기):** `StructuredOrthotropicPlateMesh::assemble`가 요소별 `[Nxx,Nyy,Nxy]` 막응력 결과를 받아 Kirchhoff 향판 요소의 기하강성을 굽힘 강성과 합산한 뒤 전역 CSR 강성행렬을 구성한다. 인장/압축 부호를 보존하고 질량행렬은 변경하지 않는다. 두 요소 혼합 응력의 독립 dense 기준 비교, 전역 대칭성, 질량 불변성, 응력 배열 크기 및 비유한 입력 거부 회귀검사를 추가했다. 이는 전역 tangent operator 통합이지 실제 피아노의 장력·크라운·다운베어링 평형을 푼 결과가 아니며, sparse 고유치 해석이나 생산 오디오 경로에도 아직 연결되지 않았다. Windows Actions 검증 대기. 청음 승인: **NOT APPROVED**.

> **2026-12-18 — 최신 Windows Actions 판정 (commit b0bb65f, run 50239459832):** Windows x64/MSVC Configure 및 Standalone/VST3 빌드는 성공했으나 CTest는 18개 중 17개 통과로 종료되었다. 직전 커밋에서 수정한 `gameand_orthotropic_plate_rib_assembly_tests`는 통과하여 CSR nonzero-count 회귀 검사는 해소되었다. 유일한 실패는 `gameand_processor_render_tests`의 16음성 실시간 성능 게이트로, 48 kHz 약 1초 구간을 1067.84 ms에 렌더해 RTF=1.065였다. 6음성 RTF=0.661029, 12음성은 기능 진단만 수행되었다. 컴파일 실패나 리브 조립 기능 실패가 아니다. 사용자의 개발 우선순위에 따라 물리 모델 완성 전에는 FP64/물리 정확도를 희생하는 최적화를 하지 않고, 16음성 게이트도 비활성화하지 않는다. 따라서 이번 run은 실패이며 Windows artifact는 생성되지 않았다. Documentation policy run 50239459847은 성공했다. **청음 승인: NOT APPROVED.**

> **2026-12-18 — Sparse generalized eigenanalysis candidate and coupled-mass regression added (source `c20a5bd4`):** Added an offline FP64 generalized Lanczos solver operating directly on CSR stiffness and mass matrices. It uses preconditioned conjugate gradients for the mass solve, full M-inner-product reorthogonalization, and a small projected symmetric eigensolve to return the lowest requested modes and residual estimates. Added deterministic diagonal and non-diagonal generalized-eigenpair regressions, including direct residual and M-orthogonality checks. This is a new numerical foundation only: it is not yet connected to the assembled plate mesh, actual piano boundary/rib/bridge geometry, or production audio. Windows Actions for the final source head are pending; the configure/build/test stages have not yet completed. The previous Windows run `50235569190` completed Standalone/VST3 build, CTest, and artifact upload successfully for commit `4a275381`; it predates this sparse solver. Acoustic/listening approval remains **NOT APPROVED**.

> **2026-12-18 — Windows compile failure correction (source `fb5e1f44` → `4a275381`):** The latest Windows run `50224812414` completed CMake configuration and compiled the Standalone/VST3 targets, but the aggregate build failed while compiling `tests/physics/OrthotropicPlateMeshTests.cpp`: `invalidK` and `invalidM` were referenced in the per-element orientation rejection checks before declaration (MSVC C2065 at line 121/124). Moved the local sparse-matrix declarations before their first use; no solver, material, element, production audio, precision, or test tolerance was changed. New Windows run `50235569190` is queued for commit `4a275381`; tests and artifacts have not yet run. The source failure is corrected, not yet build-verified. Acoustic approval remains **NOT APPROVED**.

> **2026-12-18 — 16음 병목 분리:** Windows Push run 50216202083은 Standalone/VST3 컴파일 성공, CTest 14/15 실패. 16음 RTF=1.48044, 6음 RTF=0.828874, 12음은 functional-only. 별도 16-voice 프로파일에서 course=1250.01 ms/48,000 sample, board=881.355 ms/48,000 sample로 코스 적분이 가장 큰 단일 비용이었다. 1,083개 모드와 FP64를 유지하면서 free-string 선형 구간의 modal acceleration 계수를 prepare 단계에서 미리 나누고, 런타임에서 mass 역수 곱셈을 반복하지 않도록 대수적으로 재배열했다. 접촉/해머/댐퍼 경로는 그대로 유지. 이는 새 최적화 후보이며 Windows 재검증 전 성능 개선이나 수치 동등성을 주장하지 않는다. 청음 승인: **NOT APPROVED**.

> **2026-12-18 — 16음 RTF 실패 원인 및 다음 측정:** Windows PR run #791 (50214648464, source 7208be25)에서 Standalone/VST3 빌드는 성공했으나 CTest 14/15로 실패했다. 실패는 복원한 16음 JUCE processBlock 게이트 하나이며 RTF=1.23863 (render-time 1241.93 ms/약 1초); 6음 RTF=0.775591. 12음은 functional-only로 시간/RTF를 출력하지 않았다. 동일 로그의 1,083모드 board 8-zone 독립 프로파일은 729.358 ms/s, 1-zone은 358.896 ms/s, 0-zone은 305.002 ms/s였다. 이 결과만으로 16음 전체 경로의 course/board 기여도를 분리할 수 없으므로 PhysicsComponentProfileTests에 16-voice 분리 프로파일을 추가했다. 이는 진단 출력이며 합격 기준이 아니다. 16음 RTF<1.0 게이트는 유지한다. FP64, 1,083모드, 적분 정확도는 줄이지 않는다. 청음 승인: **NOT APPROVED**.

> **2026-12-18 — 16음 성능 게이트 복원:** `tests/processor/ProcessorRenderTests.cpp`에 16개 동시 MIDI 음의 약 1초 실제 JUCE `processBlock` 렌더를 추가했다. FP32 출력의 유한성·비클리핑·비무음과 RTF(<1.0)를 검사한다. RTF는 실제 렌더 샘플 수/48 kHz로 정규화한다. 기존 6음 성능 게이트는 유지한다. 12음은 사용자 지시에 따라 성능 계측 없이 기능 검증만 유지한다. 이 커밋은 테스트 복원이며 아직 Windows Actions 결과가 없어 성능 통과를 주장하지 않는다. 청음 승인: **NOT APPROVED**.

> **2026-12-18 — 사용자 결정: 기존 분리형 향판 모델 폐기 지시.** 현재 생산 경로 `Soundboard::prepare()`는 X/Y clamped-beam product mode를 독립 후보로 생성하고 대각 모달 recurrence로 구동한다. 이 모델은 완전 결합 2-D 해석이 아니므로 새 생산 모델의 대체 경로 또는 자동 폴백으로 유지하지 않는다. 저장소에는 4-DOF/node C1 cubic-Hermite Kirchhoff 직교이방성 요소, sparse CSR K/M 조립, 경계 foundation, DOF reduction, 소규모 dense generalized eigensolver가 이미 존재하지만, 이 구성요소들은 아직 생산 Soundboard에 연결되지 않았고 1,083개 모드를 처리하는 sparse generalized eigensolver도 없다. 따라서 현 시점에서 '교체 완료'라고 표시할 수 없다. 다음 구현은 이 FEM 기초를 실제 2-D 결합 고유치 경로로 연결하고, 검증 완료 전에는 product-mode 경로를 복귀/폴백시키지 않는 것이다. **청음 승인: NOT APPROVED.**

> **2026-12-18 latest Windows diagnostic — run #767 (`50159515112`, source `4b1ca3a5f63e71f4454d70ee153ed42ef4bc12c4`):** Standalone/VST3 compilation succeeded. CTest ran 14 cases: 12 passed, 2 failed. The mesh test had an incorrect expectation: its fixture contains five unique fixed DOFs, not four; corrected in the next source commit. The JUCE 12-note processBlock test measured RTF 1.09449 (1.09449 s to render 1 s), while six-note RTF was 0.739091. The existing <1.0 gate is unchanged. No artifact was uploaded because CTest failed. Sparse constraint unit tests passed. Acoustic approval: **NOT APPROVED**.
>
> **2026-12-18 regression fixture correction:** Windows run #740 built successfully and passed 8/9 tests. The single-port synchronized fixture omitted the explicit affine-map request, leaving the next-sample free-state offset stale; its force solve converged (`7.12e-11 N`) but the work comparison failed (`1.738e-06 J`). The fixture now requests the affine map before each board render. Production physics and tolerances are unchanged. Validation pending.

> **2026-12-18 numerical foundation:** Added an offline FP64 generalized symmetric eigen-solver (Kx=lambda*M*x) with Cholesky whitening and Jacobi diagonalization, plus residual and mass-orthogonality regressions. It is not yet a plate FEM and is not connected to production audio. Sparse FEM assembly, verified plate elements, and measurement validation remain mandatory. Windows Actions validation is pending.

> **Current source change — 2026-12-18:** The discrete-gradient affine bridge-port maps are now explicitly opt-in via `requestDiscretePortAffineMapAtBridgeZone()`. Ordinary production MIDI port reads still project all active soundboard modes in FP64 but skip the extra unused affine-map calculations. The affine-map regressions now request those maps explicitly. This is a cost-isolation change only; no performance improvement is claimed until Windows Actions reports the twelve-note RTF and the full test suite. The earlier fixture correction is also awaiting its Windows result.

> **Current source diagnostic — 2026-12-18:** PR Windows run #731 (`50023018440`, source `84af129c50dc412cdf8ce57b1268eac1512bf531`) compiled Standalone/VST3 but failed CTest 2/9. One failure is an eight-zone test-fixture omission: the test applied forces without requesting all ports, so next-sample affine offsets were stale. The fixture is corrected in the current source; validation is pending. The other failure is the twelve-note realtime gate: RTF `1.1146` (six-note `0.732361`). No build is accepted. The last passing candidate #698 predates the current 24-commit source delta and does not validate it. Performance profiling found 12-voice course 901.04 ms + board 1109.76 ms over 48,000 samples, with eight-zone board projection at 21.1885 us/sample. Optimize only with FP64, all 1,083 modes, and integration accuracy intact.

# Development status

> **Latest validated Windows diagnostic: candidate-build-698 (2026-12-17).** Validated source `383b13b74da7dc680cea80e6d4d7075bd350089f`; Windows x64/MSVC Standalone/VST3 build and CTest **9/9 passed**. [PR Actions #698](https://github.com/udjd2772/Gameand/actions/runs/50016778537) · [Artifact 17099267970](https://github.com/udjd2772/Gameand/actions/runs/50016778537/artifacts/17099267970) · [Release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-698). Artifact SHA-256 `0f0ec8de962cf278b1c66596a65e28e0611c5e3ca4ccc57a8edcdcfc04d36118`.
>
> Actual JUCE processBlock diagnostics: 1-note RTF 0.29328; 6-note RTF 0.62561; 12-note RTF 0.918429. A4 estimate 442.659 Hz, periodicity 0.999165; MIDI output peak 0.391575, RMS 0.0630456. These are hosted-runner measurements, not device guarantees or acoustic acceptance. The artifact is **NOT APPROVED FOR LISTENING OR MUSICAL USE**.
>
> Subsequent source terminology corrections at `4d132fd` and `4306671` explicitly identify the soundboard as a diagonal clamped-beam product approximation, not a fully coupled 2-D Ritz eigensolution. These comment/diagnostic-label changes have not yet been validated by a new Windows run.

## Unresolved production coupling defect

The latest validated partitioned course/board diagnostic reports a work residual of **1.91005185e-05 J** at 1x, essentially unchanged at 2x/4x. Its decomposition attributes the gap to the difference between the held geometric board velocity consumed by the course and the force-conjugate discrete-gradient velocity of the board recurrence. The synchronized eight-course/full-board reference reports max force residual 9.98585103e-11 N and max port-work residual 1.65594941e-19 J over its diagnostic window, but remains test-only. It does not prove production energy conservation or close the complete interface-spring ledger.

**Next physical-model gate:** replace the diagonal product-frequency approximation with a geometry-dependent FP64 generalized plate eigenproblem. Build a documented mesh/material/bridge/rim model, solve coupled eigenpairs, and validate modal mass, mode shapes, bridge residues and multiport mobility before switching production. The current partitioned coupling defect remains a separate mandatory gate; its force-conjugate solve must be addressed without relaxing integration accuracy or precision.

## Unresolved production coupling defect

The production sample-held course/board interface still has a 1x work residual of **2.64140803e-05 J**, essentially unchanged at 2x/4x. The diagnostic identifies the cause as using held geometric board velocity where the soundboard recurrence requires its force-conjugate discrete-gradient velocity. The synchronized 8-course/full-board fixed-point reference proves the 8-port force/work solve is numerically achievable in a test, but it remains test-only: max force residual 9.9919184e-11 N and max port-work residual 3.12555158e-19 J over its diagnostic window. It does not prove production energy conservation or close the complete interface-spring ledger.

**Next engineering gate:** evaluate a production fixed-point/discrete-gradient coupling path against the current sample-held baseline, with end-to-end CPU cost measured at 1/6/12/32/64/128 active notes. Do not adopt it if it consumes unacceptable real-time margin; optimize the coupling solve without reducing FP64, string modes, soundboard modes, or integration accuracy. Then close the interface-spring energy ledger before changing soundboard structure.

## Current source architecture

- Production processor: 12 voices, one shared-hammer `CoupledPianoCourse` per played key, 1/2/3 stiff-string modal banks, one course bridge coordinate.
- Shared body: 1,083-state diagonal clamped-beam product soundboard approximation (not a full 2-D Ritz eigenproblem), eight spatial bridge-force zones, complex baffled-front-face Rayleigh transfer to a reference receiver.
- Mechanical state and DSP calculations remain FP64; all 1,083 soundboard modes remain active.
- The production route is a staggered, sample-held two-way port, not a synchronized energy-conserving solve. The board state is held during each course's internal substeps and the board advances once after course updates.
- Latest actual JUCE diagnostics: A4 estimate 441.785 Hz, periodicity 0.998846; 6-note RTF 0.601545 and 12-note RTF 0.818438 on the hosted runner. These are not acoustic calibration or device guarantees.
- Global course/board energy balance, measured modal/acoustic calibration, moving-bridge full-piano validation and explicit listening approval remain open.

## Latest Windows gate

- Candidate #543 / run [49942020431](https://github.com/udjd2772/Gameand/actions/runs/49942020431): Windows build and CTest 9/9 PASS; diagnostic artifact uploaded; not listening-approved.
- Previous intermediate source `a358078474e3952d1d00dcda20bbdc3eee544162`: physics test failed in runs [49940529247](https://github.com/udjd2772/Gameand/actions/runs/49940529247) and [49940521507](https://github.com/udjd2772/Gameand/actions/runs/49940521507). The later `7425db9` commit fixes hammer separation detection from the contact-force transition.
- Keep failed intermediate results visible; do not retroactively label them as passes.

## Next implementation gate

Implement allocation-free production-interface energy snapshots, then a synchronized single-course/soundboard reference step with a shared substep grid. Measure force impulse, power-conjugate port work, separate subsystem storage, modeled dissipation and scale-aware residual. Validate single-course, two-zone and multi-note cases at multiple substep counts and sample rates before selecting a production solver. Do not alter precision, remove modes, or hide residuals with gain/damping changes.

---

## Current source architecture (supersedes older snapshots below)

- Production processor: 12 voices, one shared-hammer `CoupledPianoCourse` per played key, 1/2/3 stiff-string modal banks, one course bridge coordinate.
- Shared body: 1,083-state diagonal clamped-beam product soundboard approximation (not a full 2-D Ritz eigenproblem), eight spatial bridge-force zones, complex baffled-front-face Rayleigh transfer to a reference receiver.
- Latest source: `0b5fc60445307aa8ece7701d81290b4533d15a7c`; active PR #4.
- The production route now has a staggered two-way port: board displacement/velocity is fed to each active course, and course reaction force is fed back to the shared board on the next sample. The port includes all 1,083 retained board modes at active spatial zones, but its sample-held delay is not an energy-conserving simultaneous coupling scheme. Bridge/felt values, board geometry/modal residues and radiation pressure are not calibrated to a named piano.
- No measured unison detuning, full damper/pedal mechanism, sympathetic inter-note coupling, case/lid/rear radiation or room model.

## Recent Windows gate history

| Run | 6-note factor | 12-note factor | Result |
|---|---:|---:|---|
| #264 / 49697772857 | 0.827 | 1.142 | Failed 12-note real-time gate |
| #269 / 49700045956 | 0.738 | 1.073 | Failed 12-note real-time gate |
| #270 / 49701832585 | — | — | Cancelled intermediate commit |
| #271 / 49701838913 | 0.612 | 0.876 | Windows build/tests passed; acoustic status still rejected |

Run #271 artifact: [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49701838913/artifacts/16955173724). No Release was published. Do not equate the successful runner result with user acceptance.

---

# Development status

## Current verdict

**All current listening builds are rejected.** The user reports that the latest build has reverted to electronic noise rather than a recognizable piano tone. Windows CI run [49546025733](https://github.com/udjd2772/Gameand/actions/runs/49546025733) completed its runner steps, but this is diagnostic metadata only and has no project acceptance value. It does not validate acoustic quality. The associated modal-engine build [49543144055](https://github.com/udjd2772/Gameand/actions/runs/49543144055) is withdrawn as an instrument build and must not be recommended for listening use.

## Reset decision — 2026-12-15

The existing 48-mode analytic string plus 12-mode rectangular-plate prototype is no longer the accepted engine architecture. Do not attempt to fix its sound by raising gain, applying EQ, adding artificial harmonics, or increasing the number of arbitrary resonators.

Rebuild in physically testable layers:

1. **Single speaking string:** derive modal frequencies and damping from physical tension, linear density, bending stiffness, and length. Validate the actual string displacement/velocity waveform, frequency spectrum, inharmonicity, decay, and numerical energy behavior across bass, middle, and treble registers.
2. **Hammer/felt contact:** use a measured or literature-grounded nonlinear viscoelastic contact law, including contact separation and energy dissipation. Check momentum and energy exchange, not merely contact duration.
3. **Bridge coupling:** connect string termination to a dynamic bridge mobility/impedance. The bridge must feed motion/force back into the string; a one-way force injection into an unrelated resonator bank is insufficient.
4. **Soundboard:** use an orthotropic, spatially distributed model or a reduced model derived from measured/validated plate dynamics. Do not assign arbitrary plate constants and call them piano parameters.
5. **Radiation:** calculate or approximate radiated acoustic pressure from the soundboard velocity field with physically defensible frequency and spatial behavior. Output gain is calibration only, never a tone-generation mechanism.
6. **Piano structure:** only after the single-string path is credible, add unison string courses, detuning, longitudinal coupling, dampers, sustain/una-corda pedals, and sympathetic resonance.

## Known defects and reasons for rejecting the current modal prototype

- The current string frequencies are imposed from the requested MIDI pitch and only indirectly related to provisional physical parameters; this is not yet a complete per-key calibrated scale model.
- The hammer is a simplified compression-power/dashpot contact, without measured felt hysteresis, shank flexibility, or an energy audit.
- The string drives the soundboard one-way. There is no dynamic bridge mobility feedback, so the coupled decay and impedance interaction are absent.
- The soundboard is represented by only 12 simply-supported isotropic plate modes with provisional dimensions, material values, damping, and radiation weights. It omits rib/bridge heterogeneity, orthotropy, crown, residual stress, and measured modal shapes.
- The returned soundboard quantity is a radiation proxy multiplied by a provisional scalar. It is not a calibrated acoustic pressure at a microphone position.
- Existing tests mostly check finite values, nonzero response, approximate periodicity, and that different key positions produce different outputs. Those assertions can pass while the instrument sounds like electronic noise.
- The six-voice limit and lack of proper piano string courses are not acceptable for a final 88-key instrument.

## Research basis to follow

- Chaigne and Askenfelt (1994), *Numerical simulations of piano strings I & II*: derive the struck-string model and compare simulations with measured piano tones.
- Chabassier, Chaigne and Joly (2013/2014), *Modeling and simulation of a grand piano* / *Time domain simulation of a piano*: coupled nonlinear hammer/string, bridge, orthotropic Reissner–Mindlin soundboard, and acoustic field with energy-aware numerical schemes.
- Boutillon (1988) and Stulov (1995): experimental nonlinear and hysteretic hammer-felt models.
- Miranda Valiente et al. (2024): soundboard dynamics affect string vibration, bridge force, and decay; even reduced soundboard models must preserve coupling behavior.
- Chaigne, Cotté and Viggiano (2013): soundboard mode localization, bridge spatial filtering, and radiation directivity are strongly geometry-dependent.

References and links are maintained in [RESEARCH.md](RESEARCH.md). They are design evidence, not proof that this implementation already matches a piano.

## CI and release policy

- Windows x64 Standalone and VST3 only; build, tests, and packaging run on GitHub-hosted Windows Actions.
- Preserve all previous build records. Mark rejected artifacts WITHDRAWN; do not erase history or silently replace releases.
- Every new engine layer must have deterministic offline-render tests, frequency/spectrum/decay checks, stability and energy checks, and a Windows Actions build.
- A runner-reported completionful compile or generic unit-test pass is never sufficient to label a build a piano listening release.
- No recorded piano audio, multisamples, SoundFonts, prerecorded wavetables, or convolution impulse responses may be used as musical tone sources.


## Additional audit — 2026-12-15 (post-listening failure)

A source-level audit of commit `7ac0da0840485ef4d90c37933d5e26e09f340f23` found that the current audio path still cannot be treated as a calibrated piano model:

- `PluginProcessor.cpp` fixes string tension at 700 N, invents speaking length from a MIDI-note exponential, then solves linear density backward from the equal-tempered MIDI frequency. This makes pitch the input constraint and the supposed physical scale parameters dependent outputs; it is not a measured piano scale design.
- The current note path outputs a bridge-proximal transverse string-velocity proxy directly. There is no coupled bridge mobility, soundboard, or acoustic-radiation subsystem in the active processor path.
- The felt contact uses a memoryless compression power law plus a one-sided damping term. It has no hysteresis state, measured force/compression fit, or complete hammer/string energy ledger.
- The unit tests validate periodicity against the same model's analytical target and validate finite/nonzero output. They do not compare spectral envelopes, decay curves, hammer contact data, or radiated pressure against an independent acoustic reference. A passing test therefore cannot approve the sound.

The Windows Actions run `49546025733` on this commit completed its runner steps (configure, MSVC build, physics tests, artifact collection and upload). This is an engineering build only. Its success is not evidence of piano timbre; the listening failure remains the controlling acceptance result.

### Next implementation gate — calibrated single-string scale

Do not derive linear density from the requested MIDI frequency. Introduce a documented per-register/per-key scale parameter source containing speaking length, tension, linear density, and bending stiffness (including wound/unwound string transitions and the appropriate one/two/three-string courses). Derive modal frequencies from those parameters and report the resulting tuning error and inharmonicity against a declared reference scale. Missing values must remain explicitly uncalibrated rather than being silently synthesized from MIDI pitch. Add independent regression tests for the parameter table, modal frequency, inharmonicity, and frequency-dependent decay before reconnecting the hammer or soundboard.

No new listening release is approved by this audit.

## Hammer-contact implementation update — 2026-12-15

The active `StiffString` audio path no longer uses a compression-only damping term. It now evaluates the signed rate-dependent contact law

`F = k(δ^p + α d(δ^p)/dt)`

with unilateral contact clamping, so the felt resists both loading and unloading instead of adding damping only while the hammer moves inward. The processor supplies a provisional `alpha = 0.25 ms`. This follows Stulov's experimentally motivated model-II approximation (A. Stulov, *Two Nonlinear Hysteretic Models of Piano Hammer*, ISNA 2016, pp. 1–3; https://www.ioc.ee/~stulov/ISNA16.pdf). The cited work reports that model parameters are fitted against measured hammer force/compression histories; our current alpha and stiffness are not yet fitted to a specific piano hammer.

This is a meaningful correction to the active contact force law, but it is **not** the full hereditary convolution model and does not yet establish a calibrated piano tone. The single-string scale, bridge feedback, soundboard and radiation remain separate acceptance gates. The existing unit tests were updated to validate the renamed relaxation-time parameter, but no Windows Actions run has yet been returned for commit `80f5adf11900fee18fb28aa80da491b80cc5e3cb`; do not claim CI success until a run is visible.

## Independent scale-to-pitch audit — 2026-12-15

An independent calculation across all 88 Estonia-Minion scale rows used only speaking length, per-string tension, published linear density, and the steel-core bending-stiffness approximation (`E = 200 GPa`). Fundamental frequency was derived from the stiff-string dispersion relation; MIDI pitch was not used to back-solve physical parameters.

- All 88 notes produce a finite positive predicted fundamental.
- RMS relative error against the published frequency column: **0.554%**.
- Worst absolute error: **1.318%** (MIDI 103).
- A4 predicts 442.94 Hz against 440 Hz; C8 predicts 4229.90 Hz against 4186 Hz.

The residual includes table rounding and the limitation that wound-string composite bending stiffness is represented by steel-core EI only. The all-note regression now enforces a 1.6% per-note tolerance. This is a scale-consistency test, not proof of a finished acoustic piano tone.


## Listening failure — build-107 (2026-12-15)

The user rejected the build: the output is extremely quiet and subjectively resembles an old FM synthesizer rather than an acoustic piano. This is a valid acoustic rejection despite successful CI. Source audit of the exact active processor path confirms:

- `PluginProcessor::noteOn` prepares `StiffString` instances from the 88-key scale and triggers their nonlinear hammer contact. It does not call `ModalString`, `Soundboard`, an FM oscillator, or an FM operator bank. The FM-like impression is therefore not evidence that FM synthesis is active; it indicates that the current physical-string output lacks the coupled body/radiation behavior and has an incorrect/unfinished output transfer.
- `renderVoiceMix()` was multiplying the sum of string velocity outputs by `0.01` (an arbitrary -40 dB attenuation). This has been removed in commit `9a6ac156a51172124d650661794fff6b5a251e02`. Unity mapping is only a temporary electrical reference; it is not claimed as calibrated acoustic loudness and must be measured for clipping/peak/RMS before a listening build is approved.
- `ModalPiano.cpp` is compiled into the project but is not used by the active processor. The editor had misleadingly claimed the 48-mode string/shared soundboard path was connected; the UI has been corrected to describe the actual active finite-difference string path and explicitly state that bridge feedback, soundboard and radiation are missing.

Build-107 is rejected for listening. Do not describe it as a piano-quality release. Next gate: deterministic offline renders measuring peak/RMS, spectral partials, decay and hammer-contact duration for low/middle/high notes; then implement a passive bridge-admittance feedback path and a validated soundboard/radiation transfer. Do not add FM synthesis, artificial harmonic oscillators, or simply raise gain again as a substitute for those physical subsystems.


## Physical redesign — passive bridge-coupling foundation (2026-12-16)

The prior listening engine remains rejected. A new isolated mechanics primitive, `PassiveStringBridge`, has been added. It couples a string modal coordinate and a bridge modal coordinate through one shared spring/damper force with equal-and-opposite signs. Its stored-energy function includes both modal energies and the coupling spring energy. The new test checks bounded energy drift in the lossless case, dissipation with non-negative losses, finite bridge velocity, and rejection of negative damping.

This is a foundation for a reduced coupled model, **not yet a calibrated piano bridge, not connected to the active MIDI output, and not an approved listening build**. Its provisional test parameters exist only to test the numerical coupling and energy bookkeeping. No acoustic tone or loudness claim is made. Next work must replace these test-only values with sourced/calibrated bridge mobility data, generalize coupling across the string's spatial modes and multiple strings, then connect a physically defensible soundboard/radiation model. A successful CI run will establish compilation and the new mechanical invariants only.


## MIDI-path bridge-coupling integration — 2026-12-16

The passive bridge primitive has now been refactored into a bridge modal subsystem that accepts the active FDTD string's pickup displacement and velocity. Each active MIDI string course owns a bridge mode. At each audio sample, the processor:

1. Reads the string displacement and velocity near the bridge coordinate.
2. Computes the spring/damper interaction force from relative string/bridge motion.
3. Applies the equal-and-opposite reaction force back into the distributed string solver through a normalized spatial force footprint.
4. Uses bridge modal velocity as the current mechanical diagnostic output.

This is a genuine two-way mechanical connection in the active MIDI path, rather than mixing independent oscillators. However, the modal mass, frequency, coupling stiffness and losses are provisional stability/test values, not fitted measurements from a piano. The output is bridge-mode velocity, not soundboard surface velocity or calibrated acoustic pressure. The soundboard, ribs, spatial bridge mobility, radiation, unison detuning, damper and pedal models remain absent. Do not advertise this as a piano-quality listening release. The next gate is Windows CI plus deterministic MIDI renders measuring stability, peak/RMS, spectra, decay, and CPU load; listening acceptance remains separate.


## MIDI output-path correction — 2026-12-16

The listening rejection exposed a structural output error: the previous processor sent the velocity of a single provisional bridge oscillator directly to the audio output. That signal is a mechanical coordinate, not soundboard radiation, and its arbitrary modal frequency could dominate the perceived pitch. This path is withdrawn.

The active processor has now been changed so that all active MIDI string courses:
1. compute the string/bridge coupling force,
2. apply the equal-and-opposite force back into the FDTD string,
3. transfer the string-on-bridge load to one shared spatial soundboard modal model, and
4. render the shared soundboard once per output sample.

A new MidiSoundboardIntegrationTests target exercises the string → bridge → soundboard path and records bridge-force peak, output peak, and RMS. It is an integration/connectivity regression, not a timbre or loudness acceptance test.

Important limitations remain:
- the current bridge is still only one provisional mode per string, and the soundboard model still uses 12 provisional rectangular-plate modes;
- soundboard mobility is not yet fed back into the bridge, so the complete string/bridge/soundboard system is not bidirectionally coupled;
- the radiation weighting is a relative modal proxy, not calibrated acoustic pressure/SPL at a defined microphone position;
- no measured piano bridge/soundboard mobility dataset has yet been fitted.

The new Windows build must pass before this source change is considered build-verified. Even after CI passes, do not issue a listening-quality release until the output spectrum, register balance, decay, velocity response and energy transfer are independently validated against a reference piano recording/measurement set. No gain multiplier is to be used as a substitute for missing physical radiation calibration.


## Continuous engineering log — 2026-12-16

A cumulative project ledger has been added at [docs/DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md). It records the project constraints, staged physical-model acceptance gates, core research references, implementation decisions, rejected approaches, known numerical risks, and the Windows Actions/listening history through build #144.

### Listening-build verdict

- Builds #138 and #141 are explicitly rejected by the user: only very quiet bouncing/ticking sound; intermittent noise also reported.
- Build #142 reported as passed by CI (not a project success) Windows CI but changed only a test-code declaration and did not change the audio engine. It is not a listening-quality build and must not be recommended for acoustic evaluation.
- Build #143 passed its Windows build and five physics tests, but its passing-test stdout suppressed the numerical diagnostics. It is not a listening-quality build.
- Build #144 adds a workflow step to print A4 hammer/bridge diagnostics. At the latest recorded check, Configure had completed and Standalone/VST3 build was in progress; no final conclusion is recorded yet. The run must be checked again before reporting its outcome.

The log distinguishes test/compile success from acoustic acceptance and preserves failures rather than overwriting them. Every future implementation or research step must append its evidence, run ID, measurements, and unresolved issues to the ledger.


## Absolute failure classification policy — 2026-12-16

**Until the final version is complete and accepted by the user, every build, implementation attempt, test case, prototype, and intermediate engineering result is classified as FAILED. There are no successful intermediate cases.**

GitHub Actions may report a job or test as completed/passed; that wording describes only the automation runner's local result and must never be used as the project's verdict. Record it as diagnostic telemetry under a failed build entry. A compile, test, package, artifact upload, or release publication has no standalone user value and does not earn a success label.

Only the final Windows Standalone/VST3 product, after physical-model validation and explicit listening acceptance, may ever be marked successful. Until then, use FAILED / NOT ACCEPTED / DIAGNOSTIC ONLY labels consistently.


## 실제 MIDI 프로세서 경로 시험 — 2026-12-16

기존 A4 통합 시험은 물리 객체를 직접 호출했으며, 실제 JUCE `GameandAudioProcessor::processBlock()`에 MIDI note-on/off를 넣지 않았다. 따라서 현재까지 실제 플러그인 MIDI 렌더 경로는 직접 검증되지 않았다.

`tests/processor/ProcessorRenderTests.cpp`와 CMake 타깃 `gameand_processor_render_tests` 추가를 시도했다. 이 시험은 MIDI 이벤트 오프셋, note-on 이전 무음, 스테레오 채널 출력, 비정상 부동소수 값, peak/RMS 및 샘플 간 변화량을 계측한다. 20 µPa는 단순 진단 하한일 뿐 피아노 음질 기준이 아니다.

상태: **FAILED / 검증 대기**. Windows Actions 결과와 계측치는 아직 없다. 이 테스트가 실행되더라도 최종 음질 승인으로 해석하지 않는다.


## Bridge/string time-integration audit — 2026-12-16

**Verified source fact:** the string may run multiple internal substeps per output sample, while PassiveStringBridge::reactionForce() is called once per output sample and its returned force is held over all string substeps. This is a coupling update-rate mismatch whenever the string's selected substep count exceeds one.

**Not established:** that this mismatch alone caused the user's ticking/noise. It remains a testable hypothesis, not a diagnosis.

The current bridge oscillator parameters and the 12-mode plate parameters are provisional and not fitted to measured bridge admittance or soundboard modal data. Newly added references in docs/RESEARCH.md identify measured-admittance extraction (Girard et al., 2026), measured mobility coupling (Chaigne, 2010), energy-preserving piano-string discretization (Chabassier & Joly, 2010), and reduced soundboard comparisons (Miranda Valiente et al., 2024).

Next engineering gate: implement an offline coupled-string/bridge energy and convergence sweep across sample rates and internal substep counts; then replace the provisional bridge oscillator with a passive mobility fit derived from measured or published admittance. Do not change gain or add artificial tone sources.


## 현-브리지 서브스텝 동기화 수정 시도 — 2026-12-16

현재 소스에서 A4 / 48 kHz / 129 node 조건은 CFL 기준상 6개 내부 서브스텝을 사용한다(5단계는 0.90 기준 초과, 6단계는 0.8953). 기존 구현은 현을 6회 진행하면서 브리지를 한 번만 갱신했다.

수정 시도에서는 StiffString이 PassiveStringBridge를 직접 받아 매 내부 서브스텝마다 동일한 dt로 반작용력과 브리지 상태를 갱신하도록 바꿨다. 향판에는 서브스텝 평균 브리지 힘을 전달한다. 활성 프로세서와 A4 직접 통합 시험이 이 경로를 사용한다.

상태: **FAILED / Windows 검증 대기**. 이 변경이 에너지 안정성이나 청취 음질을 확보했다는 근거는 없다.

미해결 구조 문제: 현의 양 끝은 여전히 고정 경계이고 브리지 힘은 0.92L 내부에 가해진다. 실제 브리지 이동 종단 경계가 아니므로 다음 단계에서 브리지 어드미턴스 경계조건으로 재설계해야 한다. 결합 에너지 수지와 샘플레이트/서브스텝 수렴 검증 전에는 음질 관련 주장을 하지 않는다.


## 현재 Windows Actions 실행
[Run 49603835618](https://github.com/udjd2772/Gameand/actions/runs/49603835618) — head commit 3bcdb1ea6968560a050f3894bba28dd61e3edec8. 최신 확인에서 Checkout은 끝났고 Configure 단계가 진행 중이며, 빌드/테스트/진단 출력은 아직 시작하지 않았다. 프로젝트 판정은 **FAILED / 검증 대기**다. 실제 MIDI 프로세서 경로 시험과 서브스텝 동기화 변경의 Windows 컴파일 및 실행 결과가 확보되면 이 문서에 수치를 추가한다.


## Windows compile/link failure — 2026-12-16

[Run 49603835618](https://github.com/udjd2772/Gameand/actions/runs/49603835618) is **FAILED**. MSVC built the plugin sources but the aggregate build failed linking `gameand_stiff_string_tests` and `gameand_piano_scale_tests`: both compiled `StiffString.cpp` without linking its new dependency `PassiveStringBridge.cpp` (LNK2019/LNK1120). CTest and processor render execution were skipped.

CMakeLists.txt was corrected to add `PassiveStringBridge.cpp` to both test targets. A new run is pending for `f4ea75ceb9a1b359600fd51bf5927c8d2a10e2a2`. The A4 diagnostic now feeds the averaged substep bridge load to the soundboard, matching production, and checks finite bridge energy; this remains a failed intermediate test.


## Actual MIDI processor test / CI output capture — 2026-12-16

Confirmed `gameand_processor_render_tests` exists in CMake and calls the real JUCE `GameandAudioProcessor::processBlock()` with scheduled note-on/note-off events. It reports peak, RMS and max adjacent-sample delta, but only checks a minimal 20 µPa floor and cannot judge timbre.

Windows workflow now runs the processor test executable directly after CTest to expose its measurements in the job log.

Latest run state:
- [49605101341](https://github.com/udjd2772/Gameand/actions/runs/49605101341), commit `f4ea75ceb9a1b359600fd51bf5927c8d2a10e2a2`: in progress at Configure; no build/test result.
- [49605351842](https://github.com/udjd2772/Gameand/actions/runs/49605351842), commit `8bf02daa81d40d78835e21daa6812c18d1de859e`: pending; adds direct processor-render diagnostic output.


## Actions queue handoff — 2026-12-16 02:42 KST

Run 49605101341 was cancelled during Configure before compilation/tests; FAILED. The newer [run 49605351842](https://github.com/udjd2772/Gameand/actions/runs/49605351842) has completed Checkout and is currently at Configure. Build, CTest, A4 diagnostics and actual JUCE processBlock MIDI metrics have not run yet. All intermediate attempts remain FAILED.


## Latest Windows test build — 169 — 2026-12-16

[Actions run 49605351842](https://github.com/udjd2772/Gameand/actions/runs/49605351842), commit `8bf02daa81d40d78835e21daa6812c18d1de859e`: the runner reported Windows x64 Configure/build, six CTest targets, direct A4 diagnostics, actual JUCE processor MIDI render, artifact upload and Release publication as technically completed. **Project verdict: FAILED / NOT ACCEPTED.** CI completion and generic tests do not establish a piano instrument.

Measured diagnostics from the runner:
- A4 integration: bridge-force peak 0.715946 N; internal string substeps 1; bridge-energy peak 7.97337e-05 J; hammer-force peak 29.8144 N; pressure peak 0.0211509 Pa and RMS 0.00175845 Pa from the provisional radiation model.
- Actual `processBlock()` MIDI render: peak 0.0613265, RMS 0.00511013, max adjacent-sample delta 0.00527895 at 48 kHz.
- The current processor test still validates only finite/nonzero output, event consumption and channel equality. It has no spectral, pitch, decay-envelope or listening-identity acceptance criteria.

The diagnostic artifact is [build-169](https://github.com/udjd2772/Gameand/releases/tag/build-169) (70,414,747-byte ZIP). It is not an approved listening build and must not be recommended as a finished instrument.

Correction: an earlier engineering estimate said A4 required six internal substeps assuming 129 spatial nodes. Actual run 49605351842 reports one substep because the solver dynamically reduces the spatial grid to meet its CFL criterion. Future logs must include both active node count and substep count; the previous estimate must not be used as a runtime fact.

Next gate: correct the string/bridge boundary formulation, add spectral and decay diagnostics with independent physical expectations, and verify energy behavior. The current fixed-end string plus interior 0.92L coupling and provisional plate/radiation model remain rejected.


## Latest engineering audit — 2026-12-16

**Project verdict: FAILED / NOT ACCEPTED.** The latest built diagnostic is build 169; its runner metadata and measured output do not establish a piano tone.

A source audit corrected an earlier grid assumption. `StiffString::prepare()` searches for the finest spatial grid satisfying its CFL bound and may reduce the active node count. Thus the six-substep estimate based on a full 129-node grid was not the actual A4 runtime setting; run 49605351842 reported one substep. The A4 diagnostic test was changed to print both active spatial nodes and internal substeps so future results identify the actual grid.

The active boundary model remains physically incomplete:
- fixed displacement at both ends;
- bridge force distributed around 0.92 of speaking length instead of a moving bridge-side termination;
- provisional explicit bridge oscillator without measured input-admittance fit;
- no demonstrated discrete energy balance for the active coupled string/bridge update.

The next implementation must derive the bridge-side boundary and bridge mobility as one coupled system, including discrete energy/work exchange, before changing the solver. Ege & Chaigne (2012) and Chabassier et al. (2014, 2016) are the principal references; see [RESEARCH.md](RESEARCH.md). The node-count diagnostic change is **FAILED / diagnostic-only / Windows Actions validation pending**. No intermediate binary is approved for listening.


## Full acoustic rejection and engine redesign — 2026-12-16

The user again rejected the audible result: an extremely weak bouncing/ticking sound, almost inaudible. **The active engine is a complete failure and is not an acceptable starting point for further gain/EQ adjustment.** Build 170 is only diagnostic instrumentation; it repeats the build-169 output measurements.

The source/research audit found the structural defects listed in RESEARCH.md:
- fixed-fixed string with a distributed interior spring near 0.92L instead of a moving bridge endpoint;
- unmeasured provisional bridge oscillator and one-way board loading;
- arbitrary 12-mode isotropic plate and uncalibrated monopole radiation;
- cloned hammer state per string rather than one shared hammer for a string course;
- no complete discrete energy balance or acoustic spectral/decay acceptance tests.

A replacement mechanics prototype has been created in MovingBridgeString.h and MovingBridgeString.cpp. It uses a sine modal basis plus a moving bridge endpoint coordinate, with the string/bridge inertial cross terms derived from the reduced Lagrangian. It includes a hammer coordinate and a structured Schur mass solve. It is isolated from the active processor until energy regression and Windows compilation are examined. Its one-mode bridge impedance and felt stiffness remain provisional test values, so it is not yet a piano sound generator.

Research basis:
- Chabassier, Chaigne & Joly 2014 full coupled PDE model, including moving endpoint and string/soundboard kinematic continuity.
- Chabassier, Duruflé & Joly 2016 energy-aware numerical scheme and complete system discrete energy identity.
- Boutillon & Ege 2013 measured/reduced soundboard point mobility and frequency-dependent radiation regimes.
- Chaigne, Cotté & Viggiano 2013 measured board localization and bridge spatial filtering.
- Stulov 1995 history-dependent hammer felt model.

Current project verdict: **FAILED / NOT ACCEPTED**. The replacement prototype's energy and Windows build results are pending. No intermediate artifact is approved for listening.


## Windows build-181 mechanics prototype result — 2026-12-15

Run [49620606801](https://github.com/udjd2772/Gameand/actions/runs/49620606801), commit `1186dc74a62cdd9d9da86ebcd16cf4501915d84f`, produced a Windows x64 Standalone/VST3 artifact and published [build-181](https://github.com/udjd2772/Gameand/releases/tag/build-181). MSVC compilation completed and all 7 CTest targets, including `gameand_moving_bridge_string_tests`, returned runner-level pass results. This remains an engineering prototype and is **FAILED / NOT ACCEPTED** as a piano instrument.

The actual active JUCE MIDI render diagnostic remains peak 0.0613265, RMS 0.00511013, maximum adjacent-sample delta 0.00527895 at 48 kHz. The existing integration diagnostic still reports pressure peak 0.0211509 Pa and RMS 0.00175845 Pa at 1 m using the provisional reduced far-field monopole model. These values do not demonstrate a realistic acoustic piano output and are consistent with the user's continued report of nearly inaudible sound. The new `MovingBridgeString` model is compiled and its CTest target passes, but it is **not connected to the active processor**. No listening release is approved.

The previous workflow only ran this mechanics test through CTest, which suppresses its stdout when passing. Add an explicit Windows step to execute `gameand_moving_bridge_string_tests.exe` so the next run records the modal count, integration substeps, lossless energy range, hammer contact peak, bridge velocity and damped final energy in the Actions log. This is diagnostic visibility only; it does not upgrade the acceptance verdict.


## Build-182 diagnostic and redesign reset — 2026-12-15

Run [49622335382](https://github.com/udjd2772/Gameand/actions/runs/49622335382), commit `82ac516908084bfc2440c06c8d41f14da36df1a2`, produced [build-182](https://github.com/udjd2772/Gameand/releases/tag/build-182) and Windows x64 artifact [16919233051](https://github.com/udjd2772/Gameand/actions/runs/49622335382/artifacts/16919233051), SHA-256 `f7f876b417de81a75e024ec717aa3c8c8f76e291853a6cdb8d32eaf55c3f6920`, 70,529,014 bytes. MSVC Standalone/VST3 compilation and 7 CTest targets completed at runner level. This build still uses the rejected legacy processor path and is **FAILED / NOT ACCEPTED**.

The explicit diagnostics prove why it must not be treated as a new instrument:
- Isolated one-string moving-boundary mechanics: f1=442.783 Hz, 34 modes, 5 substeps, lossless energy range (3.75775\times10^{-6}), peak hammer force 15.0286 N, peak bridge velocity 0.0342323 m/s, damped final energy 0.01591 J. This only validates a small isolated numerical fixture.
- Existing active MIDI-to-board diagnostic remains bridge force peak 0.715946 N, pressure peak 0.0211509 Pa, pressure RMS 0.00175845 Pa at the provisional 1 m monopole reference.
- Actual JUCE processor MIDI output remains peak 0.0613265, RMS 0.00511013, maximum adjacent-sample delta 0.00527895 at 48 kHz.

The crucial mistake is confirmed in source: `PluginProcessor.cpp` still constructs `StiffString` and `PassiveStringBridge`, then drives the legacy 12-mode `Soundboard`. `MovingBridgeString` is only compiled and tested; it is not used by the audio processor. Therefore build 182 repeats the same active audio engine as build 181. No more build will be represented as a redesigned engine until the new course model is actually connected to the active processor and the processor-level tests exercise that exact path.

### New course-level foundation — 2026-12-15

Added `CoupledPianoCourse` as a new independent mechanics implementation:
- One hammer coordinate is shared by the whole one/two/three-string course.
- Each string has its own physical length, tension, linear density, bending stiffness, damping and detuning ratio.
- All strings share a moving bridge coordinate with a coupled generalized mass matrix and Schur-complement acceleration solve.
- Hammer contact force is distributed to each string and the common bridge; string/bridge inertial cross terms are included.
- A stored-energy diagnostic includes hammer kinetic energy, string modal kinetic/potential energy, cross kinetic energy, bridge energy and conservative felt compression energy.

This is not yet a complete piano engine: the hammer contact is currently conservative power-law felt (no calibrated hysteresis), bridge is still a single provisional coordinate, and no soundboard/radiation is present. It must pass Windows energy, pitch/inharmonicity and convergence tests before processor integration. The previous isolated `MovingBridgeString` is not a production engine and must not be wired directly into the processor as a shortcut.

The next required architectural layers are a shared measured/validated bridge/soundboard mobility state-space, physically spatial radiation transfer, then processor integration and deterministic A0/C4/A4/C8 MIDI tests. The active processor must never fall back to the retired StiffString/PassiveStringBridge/12-mode-plate chain.


## Coupled-course regression failure and test correction — 2026-12-16

Windows Actions run [49624113404](https://github.com/udjd2772/Gameand/actions/runs/49624113404) compiled Standalone and VST3, but CTest failed in `gameand_coupled_piano_course_tests`. The reported course energy range was 4.465% against a 2% threshold; peak hammer force was 23.5232 N and peak bridge velocity was 0.067218 m/s. The other seven CTest targets passed, but later diagnostics and artifact publication were skipped. This run is **FAILED / NOT ACCEPTED** and produced no distributable artifact.

Audit found that the test incorrectly applied a lossless energy-range threshold while the model parameters included positive string damping (`sigma0=0.2 s^-1`) and bridge damping (`0.5 s^-1`). A damped system is expected to lose stored energy, so its min/max range cannot be used as a conservative-energy drift metric. The regression was corrected to run two separate cases: (1) zero string and bridge damping with a 2% bounded-energy-range criterion, and (2) positive damping with finite/nonnegative energy, bounded transient growth, and lower final than initial energy. This changes the test's physical meaning rather than merely relaxing its threshold.
The corrected regression is committed in `51284bdd4524144234e0355f83dbd6145aab13b2`. It has **not yet been validated by a subsequent Windows Actions run**. Even if the corrected test passes, it will only validate this reduced course model's numerical energy bookkeeping; the prototype still has a provisional single bridge oscillator, conservative uncalibrated felt contact, no soundboard/radiation, and is not connected to the active MIDI processor. All project builds remain failed until the complete Windows piano instrument passes physical, acoustic, and user listening acceptance.


## Independent modal-frequency regression — 2026-12-16

The course mechanics API now exposes read-only modal frequencies for diagnostics. The Windows physics test independently recomputes the stiff-string dispersion relation from each string's length, tension, linear density, bending stiffness, and detuning ratio, then compares the first eight modes of all three strings at a tight numerical tolerance. Invalid string/mode indices must return zero. This prevents the model from silently returning MIDI-tuned or incorrectly indexed modal frequencies while the mechanics test only checks finite output.

Source commits: `00908d162ac2ff6088f55a928a2d4d181755ae5e` (header), `7e36f4213a0a63ec3efa4319c0130d584495eb31` (implementation), `4d2a6e0544ef257fd427f9fcce6a76cd81d0d6c2` and `537153e2e5103a09e29f1ec0c6dabee819fe94ee` (test). The GitHub connector currently reports no Actions run or status check for these commits, so no Windows compile/test result is claimed. The new checks remain unverified until Windows Actions actually executes them.


## Windows course regression and independent source audit — 2026-12-16

Run [49628295290](https://github.com/udjd2772/Gameand/actions/runs/49628295290) built Windows x64 Standalone/VST3 and executed all eight CTest targets, including the corrected coupled-course energy test, modal-frequency regression, and one/two/three-string topology checks. The Actions job and tests returned runner-level success; this remains **FAILED / NOT ACCEPTED** as a project build. The diagnostic explicitly reports the new course as mechanics-only and the active JUCE MIDI render still uses the legacy FDTD string → provisional bridge → 12-mode soundboard path. The processor diagnostic remains peak 0.0613265, RMS 0.00511013, max adjacent-sample delta 0.00527895 at 48 kHz; the pressure diagnostic remains 0.0211509 Pa peak and 0.00175845 Pa RMS at a provisional 1 m reference. No acoustic improvement or listening readiness is established.

The test log confirms:
- lossless coupled-course energy range: 3.57998005e-06 relative to initial stored energy;
- damped coupled-course final energy: 0.0152855208 J from 0.016 J initial;
- isolated moving-bridge diagnostic: f1=442.783 Hz, 34 modes, 5 substeps, energy range 3.75775e-06;
- active MIDI output metrics remain unchanged from the previously rejected engine.

A new temporal-refinement control and trajectory-convergence regression were added on branch `physics/course-time-convergence`. It compares bridge-velocity trajectories at 1x and 2x internal integration rates against a 4x reference. The latest PR run is still pending/in progress and has not produced a Windows test result. This regression is intended to catch time-discretization error; it does not validate the physical parameters or timbre.

A separate measured-soundboard audit was added in `docs/SOUNDBOARD_MEASUREMENT_AUDIT.md`. Suzuki (1986) reports low-order resonances at 49.7, 76.5, 85.3, 116.1, 135.6, and 161.1 Hz, and strongly frequency-/position-dependent radiation efficiency. The current provisional rectangular-plate formula yields approximately 46.2, 86.2, 144.9, 152.8, 184.9, and 309.5 Hz for its first six retained mode shapes. This is not a direct apples-to-apples validation because geometry and boundary conditions differ, but it demonstrates that the generic 12-mode plate is not a fitted representation of the measured board. Its highest retained mode is only about 540 Hz, leaving almost all upper piano partials without explicit board modes. The current monopole radiation proxy is therefore not suitable for acoustic acceptance.

A Pianolib licensing/research note was added in `docs/RESEARCH_AUDIT_2026-12-16.md`. The cited Pianolib paper states GPLv3 for its C++ toolbox; no source code has been copied or linked into Gameand. The bridge redesign must be fitted to measured mobility/admittance data, not the current arbitrary mass/frequency/damping values. Girard and Chatziioannou (2026) describe extracting passive bridge modal parameters from measured impulse responses and using them as moving boundaries.

Current verdict remains **FAILED / NOT ACCEPTED**. No listening binary is approved. The new mechanics prototype remains disconnected from the active processor until bridge passivity, felt hysteresis/energy balance, soundboard modes and radiation are independently validated.


## 2026-12-16 — soundboard basis consistency and pitch-constrained active string scale

The active development PR now includes two corrective changes:

1. **Soundboard basis consistency**
   - The previous implementation mixed half-integer frequency estimates with integer sine mode shapes. That meant the frequency, modal mass, bridge drive, mobility, and radiation did not describe the same spatial modes.
   - The redesign uses numerically solved clamped-clamped beam roots and the corresponding clamped beam eigenfunctions as a separable Ritz basis for the orthotropic plate.
   - The same shape functions now drive bridge-zone forcing, integrated modal mass, driving-point mobility, and Rayleigh radiation.
   - Modal mass is computed from the squared shape integral. Regressions check edge displacement, edge slope, centre normalization, and passive modal mobility.

2. **Pitch-constrained effective string tension**
   - The published 88-note scale has small discrepancies between its nominal tension/linear-density/length values and its declared equal-tempered note frequencies. The A4 row predicted approximately 442.78 Hz when the nominal tension was used directly.
   - The active FDTD processor now derives an effective model tension from the declared note frequency and the same stiff-string bending term used by the engine.
   - The original table tension is retained as source provenance. The effective value remains within 3% of the nominal tension for all 88 keys.
   - The Windows integration regression measures A4 bridge-force periodicity and requires it to remain within 0.5% of 440 Hz.

The UI no longer claims that soundboard/radiation are missing; it correctly identifies the reduced-order soundboard, one-way bridge loading, and incomplete measured calibration. The microphone reference is corrected to 1.5 m.

**Acceptance status: pending Windows MSVC build and all tests.** Even if CI passes, this only establishes compile/regression status. The current soundboard remains a separable reduced Ritz model, bridge-to-soundboard loading is still one-way, and there is no measured instrument calibration or user listening approval. No release is approved.


## Pending processor-output and radiation quadrature validation — 2026-12-16

A separate follow-on branch adds:
- an adaptive Rayleigh-integral grid with at least eight integration intervals per modal half-wave, rather than reusing the fixed 114 × 87 grid for every high-order mode;
- a processor-level A4 periodicity diagnostic that captures the real JUCE `processBlock()` output and estimates its fundamental after the attack transient.

These changes are not yet on the active PR head and have not been Windows-compiled. The processor pitch gate is intentionally not treated as a timbre or loudness test. The adaptive quadrature is a numerical accuracy improvement only; it does not replace measured soundboard mode shapes, bridge mobility, or acoustic calibration.


## Processor-level pitch gate and adaptive radiation quadrature — 2026-12-16

The active PR now also contains:
- mode-adaptive Rayleigh quadrature, using at least eight spatial integration intervals per half-wave for each soundboard mode instead of applying the fixed 114 × 87 grid to every high-order mode;
- a new processor-level A4 regression that captures the real JUCE `processBlock()` output, estimates its steady-state periodicity and pitch, and requires a measurable A4 fundamental within 1% of 440 Hz.

The adaptive integration runs only during `Soundboard::prepare`; vectors are reused per mode and no allocation is added to the audio callback. The total midpoint integration work is estimated at approximately 23.4 million surface points across the 1,083 retained modes, compared with about 10.7 million for the previous fixed grid. Windows preparation-time profiling is still required.

These are numerical and regression improvements, not evidence of realistic timbre or loudness. The processor pitch test is a minimal fundamental-frequency gate. The board remains a reduced separable Ritz approximation with one-way bridge loading and no measured instrument-specific calibration.

**Acceptance remains pending Windows MSVC build, all physics tests, processor pitch regression, and subsequent listening validation.**


## Latest Windows build status — 2026-12-16

- Run 49640781848 (PR #4, build sequence 171): **FAILED** at MSVC compilation. The first actionable error was missing `<vector>` in `source/physics/ModalPiano.cpp`; all tests and artifact/release steps were skipped.
- Corrective commit: `459c8059841171ce5177902c7530299008c24aa6` adds the missing include. Its Windows verification is pending; do not infer that it compiles until a subsequent Actions result is observed.
- No artifact from run 49640781848 exists. No release is approved by this run.
- Product verdict remains **FAILED / not approved for listening**. The user's listening approval remains mandatory regardless of future CI status.



## Active engine audit and candidate build #227 — 2026-12-16

- Production `PluginProcessor.cpp` still uses `StiffString + PassiveStringBridge + Soundboard`. It does **not** use the new `CoupledPianoCourse` prototype. The latter is isolated for mechanics testing only; no claim that the new course engine is already in the plugin is valid.
- Production path remains one-way at the bridge/soundboard boundary, with provisional bridge parameters and an uncalibrated reduced soundboard/radiation model. It is not approved as a piano-quality instrument.
- `CoupledPianoCourse` adds a shared hammer, 1/2/3 string course, and moving bridge generalized coordinate. Its contact law, physical parameters, independent energy validation, and soundboard/radiation interface remain incomplete. Do not integrate until its mechanics and convergence gates are satisfied.
- Latest observed candidate workflow: [run #227](https://github.com/udjd2772/Gameand/actions/runs/49643824250), commit `d1b3d5bc0229063aa6e34e4bf591cf5a758a9abf`. Configure completed; Windows Standalone/VST3 build was in progress at last observation. Tests and artifact/release steps had not started. No artifact verified.
- Previous run #222 failed MSVC compilation due to a missing `<vector>`; corrective include was added in commit `459c8059841171ce5177902c7530299008c24aa6`. Superseded concurrent runs were cancelled. Do not treat the compile correction as acoustic improvement.
- Workflow versioning now provides uniquely numbered candidate prereleases after all runner stages complete. Candidate releases are explicitly marked FAILED / NOT APPROVED. User listening approval is still required before any product-success verdict.

**Current verdict: NOT APPROVED.** No Windows build or sound quality claim has been accepted by the user.



## Windows candidate #228 runner results and next verification — 2026-12-16

- Actions run #228 (https://github.com/udjd2772/Gameand/actions/runs/49644829742), commit 330a0f93760286db3b0e7549b6b2c31128b7360c, completed on Windows 2022 / MSVC. Standalone/VST3 build and all eight CTest suites completed; direct diagnostics also completed. CI status only, not acoustic acceptance.
- Actual JUCE A4 render measured peak 0.110356, RMS 0.00836665, estimated pitch 440.367 Hz, periodicity 0.884274, and 356.539 ms per nominal second of single-note rendering. No polyphonic real-time benchmark was present in this run.
- Coupled-course and moving-bridge diagnostics remain mechanics-only. Production still does not use CoupledPianoCourse; its current path is one-way string/bridge-to-soundboard, with provisional and uncalibrated parameters.
- Candidate release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-228 ; Windows ZIP SHA-256 51150887db077feec06b5fc99be758a797aeaf596bfc8f4dfe1b48923766dd67. Not approved for listening.
- Corrected the A4 integration test EI/tension initialization order. Added a six-simultaneous-note processor render check requiring finite, non-clipping, non-silent output and real-time factor below 1.0. Awaiting next Windows run.
- Added literature references and design implications for the Chabassier–Chaigne–Joly whole-piano model (2013/2014), numerical aspects (2016), and the ISMA 2014 real-time physical model. Two-way passive bridge/soundboard coupling and hysteretic felt are not yet implemented.
- Future workflow release title wording is corrected; no existing release is silently rewritten.

Current product status: NOT APPROVED FOR LISTENING. User listening approval remains mandatory.


## Windows candidate #230 — verified diagnostics and remaining failure gates — 2026-12-16

- [Actions #230](https://github.com/udjd2772/Gameand/actions/runs/49646751279) completed on Windows 2022 / MSVC at commit `e6ba81e71165a01119b3701a309412598cd16e52`. Standalone/VST3 compilation, all 8 CTest suites, direct physics diagnostics, actual JUCE processBlock renders, artifact upload and PR candidate release completed.
- Actual A4 render: 440.367 Hz estimate, 0.884274 periodicity, 244.602 ms per nominal second. Six-note chord: peak 0.601709, RMS 0.0962997, 867.375 ms per nominal second. The six-note render is below real time but only has 13.3% nominal headroom in this runner and one test pattern; it is not a polyphony guarantee.
- Candidate [#230 release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-230), asset `Gameand-230-Windows-x64.zip`, artifact SHA-256 `01949856da05f4e6315465a8dbcc12bc67dd60048270dd75eb4075b7f79d2284`. The published release is explicitly marked NOT APPROVED FOR LISTENING OR MUSICAL USE.
- Active engine audit remains unchanged: production uses fixed-endpoint FDTD `StiffString`, independently advanced provisional `PassiveStringBridge`, and one-way-loaded 1083-mode approximate board. No measured soundboard calibration, two-way board mobility feedback, fitted felt hysteresis, or acoustic reference comparison exists. The course mechanics prototype is not connected to production.
- Immediate engineering action: reduce needless per-sample modal work without altering the physical force sum. The renderer previously multiplied all eight bridge-zone force slots for every active mode even when only a few zones were nonzero. A set-bit iteration optimization is committed separately and must pass Windows regression/performance comparison before being retained.
- **Current product verdict: NOT APPROVED.** CI completion and performance diagnostics do not prove an audible or realistic piano.


## Candidates #233–#234 — physics tests pass; six-note render gate remains failed — 2026-12-16
- #233 Windows build compiled, but CTest failed at the actual six-note processor render gate: A4 312.173 ms per simulated second; six-note chord 1393.37 ms (real-time factor 1.39337). Seven physics suites passed.
- #234 Windows build compiled; all seven physics suites passed, including reciprocal bridge/soundboard contact-energy tests. The actual JUCE render gate still failed: A4 279.025 ms; six-note 1207.77 ms (real-time factor 1.20777). No candidate ZIP or Release was published for either failed run.
- The active-zone-index-list optimization improved #234 versus #233 by about 10.6% for A4 and 13.3% for the six-note chord, but did not meet the six-note real-time threshold.
- A further hot-path change precomputes each soundboard mode's force-to-displacement scale to eliminate a per-mode division on every sample. Its Windows result is pending.
- The reciprocal bridge/board modal-port prototype passes its physics suite, but modal masses and spatial point residues are synthetic. It is not integrated into the production processor and does not establish realistic piano tone.
- Product verdict remains NOT APPROVED. Production string/bridge/soundboard remains one-way and acoustically uncalibrated.


## Candidates #236–#237 — physics prototype passes; six-note performance still fails — 2026-12-16

- #236: Windows compile passed; seven physics suites passed; six-note processBlock timing failed at 1193.01 ms per simulated second. A4 was 264.826 ms. No release/artifact.
- #237: Windows compile passed; seven physics suites passed. The reciprocal modal-port energy test reported relative energy range 3.58454072e-6, peak board-point velocity 0.0550538261 m/s and peak contact force 3.33299657 N; damped energy fell from 0.016 to 0.0157326542 J. Actual JUCE A4 was 245.496 ms and six-note was 1106.18 ms per simulated second. No release/artifact.
- Zone-major soundboard drive accumulation improved six-note wall time by about 7.3%, but it remains 10.6% slower than real time. The production string solver is now the main optimization target.
- Product verdict remains NOT APPROVED. Reciprocal board-port tests are synthetic and not integrated; the production acoustic model is not calibrated.


## Candidate #240 — build passes, six-note timing narrowly fails — 2026-12-16

- Windows standalone/VST3 compilation passed; seven physics/regression suites passed. Actual JUCE A4: 222.981 ms per nominal second; six-note chord: 1023.38 ms (real-time factor 1.02338). No candidate artifact/release.
- Precomputed tridiagonal factors, pointer buffer rotation and prepared interpolation taps improved six-note time about 7.5% versus #237, but remain 2.3% over the hard gate. The next change specializes boundary stencils and fuses RHS generation with forward substitution.
- Product verdict remains NOT APPROVED pending a repeatable real-time margin and user listening.


## Candidate #241 — first six-note real-time candidate — 2026-12-16

- Windows standalone/VST3 build and all 8 CTest suites passed. Six-note chord processBlock time: 675.443 ms per simulated second (real-time factor 0.675443); A4: 168.249 ms, estimated 440.367 Hz and periodicity 0.884274.
- Candidate release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-241. Windows ZIP SHA-256: f77230c1d373a36996465381bf22b09e7140d34bd33a6e06394581667f6557b4. Release is NOT APPROVED FOR LISTENING OR MUSICAL USE.
- This is a promising engineering candidate, not a finished piano. The next test adds a 12-note real-time gate. Physical modal parameters remain uncalibrated and explicit user listening approval is still required.


## Candidate #242 — test harness failure, no product build — 2026-12-16

- Windows plugin compilation passed and seven physics suites passed. Processor render test segfaulted before reaching the 12-note diagnostic because three large processor objects were alive in one Windows test stack frame. No artifact/release was published.
- The test now reuses the six-note processor object for the 12-note case after reinitialization. This fixes test stack usage; #243 must validate it.


## Candidate #244 — Windows real-time engineering gate

- Latest candidate: [#244 Windows x64 release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-244) (Gameand-244-Windows-x64.zip). SHA-256: 45690f4c8f39d2bb8a89fa905df4d572e5ecb35494a563847f361be8b1244f80.
- Windows standalone/VST3 build: passed. CTest: 8/8 passed.
- Actual JUCE render diagnostics: A4 128.221 ms per simulated second (factor 0.128221); six-note chord 520.113 ms (factor 0.520113); twelve-note chord 383.825 ms (factor 0.383825). All three are below real time in this runner's short render harness.
- The new #244 hot-loop specialization retains the finite-difference equations while separating boundary stencils from the branch-free interior pass. The default hammer exponent path also avoids general pow calls.
- PRODUCT STATUS: NOT APPROVED. These measurements prove only compilation, regression-test completion and short-horizon rendering speed. They do not establish realistic piano timbre, calibrated SPL, sustained polyphony, physical parameter calibration, or listening acceptance. Production soundboard mobility feedback remains absent.


## Candidate #246 — soundboard radiation boundary correction

- The previous rear-face antiphase subtraction used an arbitrary rear depth and amplitude in the front-side Rayleigh integral. This has been removed. The receiver is in the front half-space, so the mode-to-microphone calculation now uses the baffled-front-face Rayleigh integral only.
- An independent complex-transfer regression reconstructs the first-mode Rayleigh quadrature and checks it against the prepared coefficient at 1e-9 relative tolerance.
- This is a boundary-condition correction, not a gain boost. Rear-hemisphere radiation, piano case diffraction, room acoustics and measured grand-piano calibration remain unmodeled. Candidate #246 is not approved pending Windows validation and listening.


## Candidate #246 validation result

- Windows Standalone/VST3 compilation passed. CTest: 7/8 passed; the modal-piano suite failed because the new independent Rayleigh-integral test oracle had the wrong sign for the real component under the existing outgoing-wave convention. The production source compiled. No artifact or Release was published.
- Candidate #247 corrects the test oracle and the stale diagnostic label. The radiation correction remains unapproved pending a full Windows rerun and listening validation.


## Latest candidate #247 — 2026-12-16

**Engineering CI: PASS. Product/acoustic acceptance: FAIL / NOT APPROVED.**

- Actions run #247 (run ID 49677145339): https://github.com/udjd2772/Gameand/actions/runs/49677145339
- Tested source commit: `3fdf3d785d87bcdd7ae093beb0dddd0d149ba5dc`, branch `physics/soundboard-modal-redesign`.
- Versioned candidate release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-247
- Package: [Gameand-247-Windows-x64.zip](https://github.com/udjd2772/Gameand/releases/download/candidate-build-247/Gameand-247-Windows-x64.zip)
- SHA-256: `d9e8b3960da4066d75395e1ec252d83f3b30885f26b11f39e59352d45e39a692`.
- Windows 2022 / MSVC Standalone and VST3 compile succeeded; CTest 8/8 passed; four diagnostic executables completed; package upload and versioned release succeeded.
- Actual JUCE 48 kHz A4 render: peak 0.101517, RMS 0.00807025, estimated pitch 440.367 Hz, periodicity 0.927252, render factor approximately 0.192.
- Six-note render factor approximately 0.749; twelve-note render factor approximately 0.567.
- MIDI→soundboard diagnostic pressure at 1.5 m: peak 0.0336644 Pa, RMS 0.00267748 Pa. These are model estimates with provisional geometry, not calibrated SPL or microphone measurements.

**Important interpretation:** the successful CI result verifies the current compiler/build and test harness only. Several diagnostic executables explicitly label their mechanics/render measurements as pending full piano validation. The soundboard's modal/radiation parameters are not fitted to a named piano, pressure is not calibrated, and the model has not passed user listening review. No claim of realistic piano tone or acceptable loudness is made.

### Correction carried by #247

Candidate #246 failed 1/8 tests because the independent Rayleigh-integral test oracle had the wrong sign for its real component. #247 corrects the expected sign under the outgoing-wave convention and passes the regression. This fixes the test oracle; it does not certify the entire soundboard model.

### Next required work

1. Check the Rayleigh quadrature by grid refinement and against an independent reference implementation.
2. Fit or validate modal frequencies, damping and spatial residues against a provenance-tracked soundboard dataset with matched boundary conditions.
3. Obtain measured bridge admittance and validate the complete string/bridge/soundboard transfer.
4. Calibrate radiated pressure against independent microphone/sound-power data and measure bass/mid/treble spectrum and decay.
5. Run sustained polyphony and audio-thread safety tests.
6. Keep the candidate rejected until physical validation and user listening acceptance.

Full immutable measurements and source provenance: [DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md), [RESEARCH.md](RESEARCH.md), [SOUNDBOARD_MEASUREMENT_AUDIT.md](SOUNDBOARD_MEASUREMENT_AUDIT.md), [RESEARCH_AUDIT_2026-12-16.md](RESEARCH_AUDIT_2026-12-16.md), [RECORDING_AND_BUILD_POLICY.md](RECORDING_AND_BUILD_POLICY.md).


## Candidate #248–#252 — cancelled PR builds

Runs #248–#252 (IDs 49678530672, 49678589347, 49678628679, 49678650597, 49678681731) were cancelled in sequence because each documentation commit superseded the previous PR head before Windows build/test completion. No artifacts/releases were produced. Future documentation changes are batched to prevent this waste.

## Candidate #253 — documentation-only Windows rebuild

- Actions #253: https://github.com/udjd2772/Gameand/actions/runs/49678695241 ; source SHA 7f01147979424fae230e88b2b52dc7215bc73891.
- Windows Standalone/VST3 passed; CTest 8/8 passed. The source commit changed README.md only, so the engine was unchanged from #247.
- Release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-253 ; ZIP SHA-256 68fffe7f696a17bda5ace85e7783ef609b442cd87ea541208792c60fe9aa9b1b.
- Repeated render factors: A4 0.218744; six-note 0.732146; twelve-note 0.566781. No acoustic improvement. Verdict remains FAILED / NOT APPROVED.


## Unbuilt production MIDI course integration — 2026-12-16

- Source SHA: `9472d9dc0233f07b8715110e5e199fc4bc26ece5`; full audit: [PRODUCTION_COURSE_INTEGRATION_AUDIT.md](PRODUCTION_COURSE_INTEGRATION_AUDIT.md).
- Production MIDI path now uses a 1/2/3-string shared-hammer course model per note, one course-level bridge coordinate, 12 voice slots, a rate-dependent felt term, and a note-off damping proxy.
- Course bridge drive is routed to the shared soundboard, but coupling remains one-way. The bridge parameters, felt values, unison tuning, soundboard modal residues and radiation remain uncalibrated.
- Regression tests were added for bridge-force transfer, note-off damping, felt dissipation, and invalid relaxation parameters.
- **NOT COMPILED / NOT TESTED:** no Actions run is associated with this SHA. No candidate build number has been assigned. Do not call it candidate-build-254.
- Latest compiled package is still candidate-build-253; its engine source was unchanged from #247. Product/acoustic acceptance remains FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE.


## Documentation standard going forward

Every implementation stage must update the source-to-code research ledger, active architecture, chronological development log and build/validation record. Every substantive change must state prior behavior, new behavior, reason, source files, equations/parameters affected, test evidence, measured outcome and unresolved limitations. Literature entries must include traceable bibliographic details and links; unverified sources or parameter fits must be labelled as such. See [RESEARCH_TRACEABILITY.md](RESEARCH_TRACEABILITY.md) and [ARCHITECTURE.md](ARCHITECTURE.md).


## 2026-12-16 — Real-time event-path correction

The latest source commit moves the per-key coupled-course tension/eigenfrequency solve from `noteOn()` into `prepareToPlay()`, caching all 88 values for the current sample rate. This removes a 56-iteration bisection with repeated modal-compliance evaluation from the real-time MIDI callback. The physical tension model is unchanged. Remaining course preparation still occurs in `noteOn()`; this is not yet a fully real-time-safe voice-start path. The exact commit must pass Windows Actions before its build status is marked verified. Acoustic acceptance remains failed/unapproved.

## Windows verification of efficient bridge-port tests — Actions #606 — 2026-12-17

- Source/test head `7a1d594b25c841700efee0092c0d61fda9e5971a` passed Windows Server 2022 x64/MSVC Standalone/VST3 build and CTest **9/9** in [Actions #606](https://github.com/udjd2772/Gameand/actions/runs/49960185054). CTest ran once with `--parallel 2`; total registered test time was 28.03 s.
- The 256-sample all-eight-zone discrete-port regression passed: aggregate input work = 3.8698e-05 J, sum of zone work = 3.8698e-05 J, port reconstruction residual = -3.38813e-20 J; recurrence ledger residual = 5.42101e-20 J. These are board-side recurrence/algebra checks, not course/board conservation.
- The processor MIDI diagnostic estimated A4 at 441.785 Hz with periodicity 0.998846. JUCE 12-note render RTF was 0.655097 on this hosted runner. The 12-voice component profile measured course 654.517 ms and board 344.779 ms for 48,000 samples; the full 1,083-mode board remained active. These measurements are runner diagnostics, not universal hardware performance or acoustic validation.
- The partitioned co-simulation probe still reports a nearly oversampling-independent work gap: course 0.000628457 J vs board 0.000654868 J at 4x, residual 2.64108e-05 J (1x residual 2.64141e-05 J). The test explicitly labels this **not a conservation pass**. It compares different discrete work definitions under the production staggered/sample-held interface; do not interpret it as a proven physical loss or hide it with a tolerance.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49960185054/artifacts/17073732415), 71,570,655 bytes, SHA-256 `841647c36004c0cdd83d1201b85bdb6ce5216562de0fbd7e55139d3aec61626d`.
- Classification: **Windows build/test PASS; board-side discrete recurrence and port algebra PASS; global course/board energy balance NOT PROVEN; acoustic/listening acceptance NOT APPROVED.**
- Next engineering step: formulate and test a genuinely synchronized power-conjugate course/board reference map, with matched discrete force impulse and work variables. First prove it on a reduced analytical fixture, then compare against the 1,083-mode board without changing the production path until the reference is validated. Preserve FP64, all modes, and temporal fidelity.


## Synchronized reference test added — 2026-12-17

- Added a 4,096-step analytical two-coordinate course/board reference regression to CoupledPianoCourseTests. It uses a lossless interface spring and implicit-midpoint integration with one shared midpoint force and equal/opposite impulse.
- The fixture checks discrete interface work against both the potential-energy increment and the opposite kinetic-energy increment, plus bounded total-energy drift. It is an isolated mathematical reference; it does not modify production coupling and does not yet exercise production course or soundboard state updates.
- The preceding source/docs snapshot passed Windows x64/MSVC Actions [#607](https://github.com/udjd2772/Gameand/actions/runs/49961366907), CTest 9/9, total 41.24 s. The new synchronized fixture is in a later commit and still awaits its own Windows verification.
- #607 MIDI render diagnostics: A4 estimate 441.785 Hz, periodicity 0.998846; six-note RTF 0.643738; twelve-note RTF 0.965565. Twelve-note rendering is close to real time on this hosted runner and has little measured headroom. The 12-voice component profile reports 951.167 ms course + 532.809 ms board for 48,000 samples; these are runner-specific diagnostics, not universal performance guarantees.
- #607 also reproduced the partitioned work residual at 1x/2x/4x (approximately 2.6414e-05 J). The production staggered port therefore remains unresolved; this discrepancy is not relabelled as dissipation or accepted as a conservation pass.
- Artifact: [Gameand-Windows-x64, run #607](https://github.com/udjd2772/Gameand/actions/runs/49961366907/artifacts/17075077641), 71,570,701 bytes, SHA-256 `dcc2ae778bc7b1e4fa38dccbc6f0806112e53c20cc71126f3c7a1b8159d625fe`. Candidate release: [candidate-build-608](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-608), explicitly not approved for listening.
- Classification: prior snapshot build/test PASS; synchronized reference fixture added but pending CI; production global energy balance NOT PROVEN; acoustic/listening acceptance NOT APPROVED.


## Windows #612 failure analysis and isolated realtime benchmark — 2026-12-17

- Windows Actions [#612](https://github.com/udjd2772/Gameand/actions/runs/49964362057), source head `a43efa67220eccb87cd369232428b1f2d8d9cb28`, built the Standalone/VST3 targets successfully and passed the new synchronized two-coordinate reference plus the other physics/MIDI diagnostics. CTest failed 8/9 only at `gameand_processor_render_tests`: six-note RTF 0.703999, twelve-note RTF 1.16658. The 12-note output remained finite and non-silent (peak 0.389043, RMS 0.0634513); A4 estimate was 441.785 Hz with periodicity 0.998846.
- Log ordering shows the wall-clock processor benchmark overlapped the full 1,083-mode ModalPiano test and the physics component profile test while CTest used `--parallel 2`. The 12-note absolute timing therefore included contention from other CPU-heavy tests; this is not a clean isolated measurement and does not establish a production performance regression by itself.
- The synchronized analytical reference fixture itself passed: 4,096 samples, initial energy 0.0024 J, maximum total-energy drift 2.01227923213e-16 J, maximum port-work residual 1.16551733542e-18 J. It remains a standalone reference, not production course/board validation.
- Corrective source commit [`712a0d7`](https://github.com/udjd2772/Gameand/commit/712a0d79404cba0a1b41ec98f9b53b8c2761c4ff) marks `gameand_processor_render_tests` as CTest `RUN_SERIAL`. The six-note and twelve-note hard real-time thresholds remain unchanged (<1.0 RTF); only scheduling is isolated so the benchmark no longer runs concurrently with other registered tests.
- Windows verification of the isolated benchmark is pending in Actions [run #618](https://github.com/udjd2772/Gameand/actions/runs/49968040420). The previous failed run produced no artifact/release. Do not mark this source revision as a successful build until the isolated Windows run completes.
- Classification: #612 build PASS; physics/reference tests PASS; processor real-time gate FAIL under concurrent runner load; isolated serial rerun PENDING; acoustic/listening acceptance remains NOT APPROVED.


## Windows candidate #619 — isolated real-time gate and port-velocity investigation — 2026-12-17

- Source head: `1830e046c6297d206091a56f341dce3a31ba1631`; Windows x64/MSVC Actions [#619](https://github.com/udjd2772/Gameand/actions/runs/49968180719) completed successfully. Standalone and VST3 built; CTest passed 9/9 in 60.28 s; a 71,570,557-byte Windows artifact (SHA-256 `394e0f970968d80e32f583b8482fa457736e69c4162ba449d7db6a9ff3d5e30f`) was uploaded as artifact `17077941155` and published as [candidate-build-619](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-619). This is a diagnostic candidate, not listening-approved.
- The serialized JUCE processBlock benchmark now meets the unchanged absolute gates on this runner: six-note RTF 0.624745; twelve-note RTF 0.921349. A4 estimate 441.785 Hz and periodicity 0.998846. These are single-run hosted Windows timings and pitch-periodicity diagnostics, not acoustic acceptance.
- Twelve-voice isolated component profile over 48,000 samples: course 1,069.7 ms, board 621.26 ms, isolated sum 1,690.96 ms; 1,083 board modes and 3 course substeps. This profile is a component microbenchmark, not the processBlock wall-clock RTF. Requested-port projection profile: 0/1/4/8 zones = 7.54782/7.90060/9.02813/10.4723 microseconds per output sample on this runner.
- The production loop is staggered: each course consumes the last projected board displacement/velocity, renders one output sample using its internal substeps, submits sample-average contact force, then the shared board advances once after all voices. The board's exact recurrence ledger instead defines a discrete-gradient velocity by `W/(F*dt)`; that quantity is not the same as the instantaneous modal velocity projection fed to the next course step. Existing partitioned residuals at 1x/2x/4x remain approximately `2.6414e-05` J and are explicitly not a conservation pass.
- The new regression adds a direct same-sample comparison between the projected modal port velocity and the recurrence's power-conjugate discrete-gradient velocity under the real `CoupledPianoCourse` + full `Soundboard` APIs. It reports RMS and maximum differences at 1x/2x/4x without asserting they are equal, without feeding the derived velocity back into the physical course, and without changing the production audio path. This is intended to characterize the discrete interface mismatch before any coupling redesign.
- Classification: Windows build PASS; CTest 9/9 PASS; isolated six-/twelve-note real-time gates PASS on this runner; 1,083-mode FP64 recurrence retained; coupled production-port energy conservation NOT ESTABLISHED; physical calibration and listening acceptance NOT APPROVED.

## Windows #622 — observed production port-velocity comparison — 2026-12-17

- Source head `f8e887b588b29a0eeb3e4dbcec2757705e51d891` passed Windows x64/MSVC Standalone/VST3 build and CTest **9/9** in [Actions #622](https://github.com/udjd2772/Gameand/actions/runs/49969724782). Documentation policy run [#474](https://github.com/udjd2772/Gameand/actions/runs/49969724763) also passed.
- The production-API observational comparison reported projected-modal-velocity RMS / discrete-gradient-velocity RMS / RMS difference / maximum absolute difference (m/s): 1x = 0.00514539285 / 0.00535045172 / 0.000305858788 / 0.000891750419; 2x = 0.00514471714 / 0.00534976017 / 0.000305847515 / 0.000891742422; 4x = 0.00514470819 / 0.00534975364 / 0.000305854210 / 0.000891740435. The mismatch is stable across the tested course substep factors. This is an observation, not a criterion that either velocity should equal the other.
- The production partitioned work residual remains 2.64140803e-05 J (1x), 2.64114386e-05 J (2x), and 2.64107791e-05 J (4x). It is still a difference between the staggered course-side and board recurrence discrete-work definitions, not a conservation pass and not evidence of a quantified physical leak.
- Processor render diagnostics: actual JUCE processBlock 12-note RTF = 0.920712; six-note RTF = 0.623111; A4 estimate = 441.785 Hz, periodicity = 0.998846. CTest total was 9/9. These are hosted-runner measurements, not universal hardware guarantees or acoustic acceptance. The MIDI processor diagnostic remains labelled pending final acceptance.
- Board-side eight-zone recurrence regression: aggregate input work and sum of zone work both 3.8698e-05 J; port reconstruction residual -3.38813e-20 J; recurrence ledger residual 5.42101e-20 J. This remains a board-side discrete identity check, not global course/board conservation.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49969724782/artifacts/17077672873), 71,570,582 bytes, SHA-256 `2ec96617a368971aa7f2ea286a353f5f9dda672328de0e6e85b87314111f2470`, expires 2026-12-31. No listening-approved release was published.
- Classification: Windows build PASS; CTest 9/9 PASS; observed port-velocity comparison recorded; global course/board energy balance NOT PROVEN; physical/acoustic calibration and listening acceptance NOT APPROVED.

## Windows #628 — eight-zone fixed-state force-affinity regression — 2026-12-17

- Source head 87b3ecefa55ffbc47b64c6be7b07b4644356fa0c passed Windows x64/MSVC Standalone/VST3 build and CTest **9/9** in [PR diagnostic Actions #628](https://github.com/udjd2772/Gameand/actions/runs/49971348002). Documentation policy workflow also passed for the same PR revision.
- Added an eight-zone fixed-state test using the full 1,083-mode Soundboard recurrence. Three identical pre-step states are driven with all eight simultaneous zone forces scaled uniformly by 1x, 2x, and 3x. For each zone, the test checks that the returned discrete-gradient port velocity is affine in the common force scale. Maximum second-difference residual: **8.23994e-18 m/s**. This validates the expected algebraic force-affinity property under the tested fixed-state recurrence; it does not prove the multi-zone course/board coupled solve or global energy conservation.
- Existing modal piano regression remains: f1=110 Hz, periodicity=0.999099, contactSamples=229, maxCompression=0.000771917 m, bridge peak=9.65375, soundboard peak=0.406813. CTest reported 100% tests passed, 0 failed (9/9).
- Actual JUCE processBlock diagnostics: single-note render RTF=0.289591, six-note RTF=0.622351, twelve-note RTF=0.926914; A4 estimate=441.785 Hz, periodicity=0.998846. These are hosted Windows runner measurements; processor diagnostic output explicitly remains pending final acceptance. Other physical diagnostic lines retain their explicit FAILED-pending-calibration/validation labels despite CTest passing.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49971348002/artifacts/17079197101), 71,570,695 bytes; SHA-256 d03cd59327a645c91f35f4256c383c1276e934e6571d7adc50a6ce8d20c07bd2; expires 2026-12-31.
- No production render-path change was made by this test. FP64 mechanics and all 1,083 soundboard modes remain intact. Global course/board energy balance and acoustic/listening acceptance remain unproven/not approved.


## Windows #636 — synchronized eight-port course/board energy reference — 2026-12-17

- Source head 5eeee80c3c3018508f6e8a97741c14c243e3ea5d passed Windows x64/MSVC Standalone/VST3 build and CTest **9/9** in [Actions #636](https://github.com/udjd2772/Gameand/actions/runs/49977866366). This run includes the new next-sample affine-offset API and eight-port synchronized energy reference.
- The reference uses all 1,083 soundboard modes and all eight bridge-force zones over 512 output samples. It solves the simultaneous 8x8 force system from the board's exact discrete-gradient affine map and eight independent reduced course bridge coordinates. Maximum board port-work residual: **3.64806502471e-19 J**; maximum coupled course+board storage/dissipation step residual: **4.91279109407e-19 J**; maximum spring equation residual: **2.6645352591e-15 N**. Predicted/measured total board work: **8.99293303166e-05 / 8.99293303166e-05 J**.
- The test uses a discrete-gradient port velocity and a reduced point-mass/spring course model. It is an independent mathematical reference, not the full CoupledPianoCourse state update, not a production audio coupling change, and not a proof of physical calibration. The production staggered course/board residual remains 2.64140803e-05 J / 2.64114386e-05 J / 2.64107791e-05 J at 1x/2x/4x and remains unresolved.
- Actual JUCE processBlock diagnostics: six-note RTF **0.644824**, twelve-note RTF **0.944874**, single-note RTF **0.293085**; A4 estimate 441.785 Hz and periodicity 0.998846. Twelve-note output was finite/non-silent (peak 0.389043, RMS 0.0634513). These are hosted Windows runner results, not acoustic approval or a guarantee for other CPUs. The processor diagnostic remains explicitly pending final acceptance.
- Full 1,083-mode profile over 48,000 samples: 12 voices course 1,087.98 ms, board 665.311 ms; board-only profile 8 requested zones 10.6987 microseconds/output sample. Keep these as hosted-runner measurements; do not infer user-device real-time performance.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49977866366/artifacts/17082430516), **71,580,974 bytes**, SHA-256 d1b83ed10d3c105b54a7aec9bedf555eedff6ba39cb90e7f21499ca7dadd0f94.
- Classification: Windows build PASS; CTest 9/9 PASS; reduced eight-port synchronized reference energy closure PASS; production course/board energy conservation NOT ESTABLISHED; physical calibration and listening acceptance NOT APPROVED.


## Windows #639 — full-course internal board-port spring-work refinement baseline — 2026-12-17

- Source head `08a7260ac5c4b865afccbdfe7bf3e0ecf3f801ee` passed Windows x64/MSVC Standalone/VST3 build and CTest **9/9** in [Actions #639](https://github.com/udjd2772/Gameand/actions/runs/49979959763). Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49979959763/artifacts/17082382589), 71,580,976 bytes, SHA-256 `19c187b76005e5b47ec2d861dd5f3791384eed8a5a48b0659f60e29db57ec236`.
- New full-course internal board-port diagnostic used the actual three-string `CoupledPianoCourse` internal board coordinates, zero contact damping, 4.8e5 N/m interface spring, and 12,000 post-hammer free-flight samples. Maximum / accumulated absolute spring-potential-versus-relative-port-work residuals (J): 1x `8.14137634e-07 / 0.0023469815`; 2x `4.07042939e-07 / 0.00117342626`; 4x `2.03512973e-07 / 0.000586708445`. Both measures halve approximately with each doubling of the course substep count.
- This is a local discrete-work refinement observation for the course's internal spring port. It does not include the production shared 1,083-mode soundboard and is not a global course/board energy-conservation result. Existing production staggered-port residuals remain unresolved: approximately `2.6414e-05 J` across 1x/2x/4x.
- JUCE processBlock diagnostics: single-note RTF `0.252682`; six-note `0.502344`; twelve-note `0.728874`; A4 estimate `441.785 Hz`, periodicity `0.998846`; twelve-note peak `0.389043`, RMS `0.0634513`. Hosted-runner timings only; no listening approval.
- Follow-up source change adds an explicit refinement gate requiring both maximum and accumulated absolute residual ratios to remain below 0.65 at 2x/1x and 4x/2x. The gate is intentionally diagnostic and leaves production audio unchanged. Windows verification for corrected source head `a72bd84a2924594371bfe579dc964b99d721cf62` is pending in Actions #643/#644; do not mark that test change verified until the run completes.
- Classification: #639 Windows build PASS; CTest 9/9 PASS; local internal spring-work refinement trend OBSERVED; global production course/board conservation NOT ESTABLISHED; acoustic/listening acceptance NOT APPROVED.


## Windows #643 — internal spring-port refinement regression passed — 2026-12-17

- Corrected test source `a72bd84a2924594371bfe579dc964b99d721cf62` built successfully with Windows x64/MSVC Standalone/VST3 and CTest **9/9** in [Actions #643](https://github.com/udjd2772/Gameand/actions/runs/49982003551). The follow-up PR run #644 was cancelled by a newer push before compilation; #643 is the completed verification for this exact source head.
- The new internal course spring-work refinement gate passed. Maximum-residual ratios (2x/1x, 4x/2x): `0.499968214 / 0.499979127`; accumulated-absolute-residual ratios: `0.499972523 / 0.499996007`. All are below the test's 0.65 threshold.
- CTest: **100% tests passed, 0 tests failed out of 9**. Twelve-note JUCE processBlock RTF `0.94311`, peak `0.389043`, RMS `0.0634513`; A4 estimate `441.785 Hz`, periodicity `0.998846`. This is a narrow hosted-runner timing result, not user-device performance or acoustic approval.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49982003551/artifacts/17083307845), 71,580,942 bytes; SHA-256 `8b322df842321dbe449cd035907332cdd1de699a2ab40c857244e0bf12d8a3ed`.
- Classification: Windows build PASS; CTest 9/9 PASS; internal spring-port refinement gate PASS; production course/board energy conservation NOT ESTABLISHED; acoustic/listening acceptance NOT APPROVED.


## Actual-course discrete power-port solve experiment — 2026-12-17

- Test source commit `f2a41da105f0ce1dae41710b97012c4a9d565751` adds a decomposition of the existing production-style work gap. It compares measured `board discrete input work - course board-port work` with the predicted `sum(F_avg * (v_discrete - v_held) * dt)`; the remainder is asserted below `1e-12 J`. This isolates the mismatch between the held geometric velocity supplied to the course and the soundboard recurrence's exact force-conjugate discrete-gradient velocity. Windows verification of this source was superseded before its PR build completed.
- Test source commit `ef88466d85c2363a3e3b2cf78465133444d54864` adds a scalar fixed-point reference using an actual `CoupledPianoCourse` and the full 1,083-mode `Soundboard`. It solves `F = F_course(v_d)` with `v_d = offset + compliance * F` by replaying a copy of the course from the same pre-sample state; after convergence the real course advances once and the board receives the resulting sample-average force. Interface damping is enabled (`2.5 Ns/m`).
- The reference tests synchronized power-port work exchange only. It intentionally retains sample-held board displacement, so it does not establish interface-spring potential closure, total global energy conservation, or a production-ready algorithm. It does not modify the processor render path.
- A follow-up correction in `40930796579432307baa4151376fb48affb8d3fb` measures only the converged fixed-point force residual rather than the largest transient residual encountered during iteration. Windows verification is pending in Actions #654 (PR) / #653 (push).
- Next gate: first validate the measured work-gap decomposition; then validate fixed-point convergence and per-sample port-work closure. Only after both pass should a multi-voice/multi-zone real-course solver be prototyped, with interface-spring storage independently audited before any production integration.


## Windows #655 rerun — actual-course synchronized power-port reference and timing recheck — 2026-12-17

- The first attempt of Actions #655 failed only the hosted-runner processor timing gate (twelve-note RTF 1.1172). The same workflow/job was rerun without source changes; attempt 2 completed successfully on the same source head `2cf81867f1084695ca0ddf8a5f4730b5241d8cf9`: [Actions #655, attempt 2](https://github.com/udjd2772/Gameand/actions/runs/49984878394).
- Windows x64/MSVC Standalone and VST3 builds succeeded. CTest **9/9 passed**. The rerun's actual JUCE processBlock measurements were single-note RTF **0.200696**, six-note **0.435783**, twelve-note **0.59261**. Twelve-note output was finite/non-silent (peak 0.389043, RMS 0.0634513); A4 estimate **441.785 Hz**, periodicity **0.998846**.
- The full-course synchronized discrete power-port reference passed: maximum converged fixed-point force residual **7.29665217e-11 N**, maximum board/course port-work residual **2.57286258e-19 J**, maximum iterations 6. This closes the tested one-course power-port exchange only; sample-held displacement, interface-spring potential closure, multi-course/multi-zone full-state coupling, and production global energy conservation remain open.
- The runner also reported a 12-voice component profile of **592.61 ms course + 844 ms board per 48,000 samples** in the separate profile diagnostic. Do not add these figures as if they were a single end-to-end timing; the processBlock RTF is the independent processor measurement. The large difference between attempt 1 and attempt 2 confirms hosted-runner timing variability; retain the serialized benchmark and repeat measurements rather than tuning against one noisy sample.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49984878394/artifacts/17085569483), **71,580,957 bytes**, SHA-256 `80c4962d15ffcd09a6aeb974720cef75b5d00a199cf5ea0c99958da075644b0d`; candidate release [candidate-build-655](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-655).
- Classification: Windows build PASS; CTest 9/9 PASS; actual-course synchronized power-port work exchange PASS within stated tolerances; processor timing gate PASS on this hosted rerun but runner-variable; complete production energy conservation NOT ESTABLISHED; acoustic calibration/listening acceptance NOT APPROVED.


## 2026-12-17 — Eight actual piano courses with synchronized full soundboard

- Source under validation: `21663aab5ef6aa4678a7ce7417ba3ee65d9d5fd1` (eight-course diagnostic and newline-literal correction).
- Windows Actions #660 (`49992426199`) and #661 (`49992433029`) both completed successfully; each built Standalone/VST3 and reported CTest 9/9 passing.
- New regression uses eight actual `CoupledPianoCourse` instances, each retaining three stiff-string modal states, against the complete 1,083-mode `Soundboard`. Eight spatial bridge zones are solved simultaneously using the board's next-sample discrete-gradient velocity offset and 8×8 compliance map. The Jacobi fixed-point reference runs 512 samples, up to 32 iterations/sample, with integration oversampling 2 and bridge-contact damping 2.5 Ns/m. It does not modify the production audio path.
- Windows measurements: maximum fixed-point force residual = 9.9919184e-11 N; maximum course/board port-work residual = 3.12555158e-19 J; maximum iterations = 7. The 8-port reduced analytical reference also remains at board work residual 3.64806502471e-19 J, coupled-step residual 4.91279109407e-19 J, and spring-solve residual 2.6645352591e-15 N.
- Existing partitioned production-path course/board work residual remains approximately 2.6411e-05 J. This is still a known staggered/sample-held coupling discrepancy, not a conservation pass. The synchronized reference still holds bridge displacement over the sample and does not close the complete interface spring-potential/global course-plus-board energy ledger.
- The JUCE MIDI render diagnostic on both Windows runs measured 48 kHz, estimated A4 441.785 Hz, periodicity 0.998846, peak 0.280964, RMS 0.0296588, and realtime factor about 0.252. Its log explicitly labels acoustic acceptance as pending. Build/test success is not listening approval or proof of realistic piano timbre.
- Windows artifacts: #660 artifact 17088490146 (71,580,971 bytes; ZIP SHA-256 `499c47153a5b4690042b6e07b2005ee3b41fce3314cdcd4ab456591c9c812a42`); #661 artifact 17087614819 (71,580,952 bytes; ZIP SHA-256 `e2d366e3800e3537d734d5a1e1c053700454b3b686294a280bf64a1e92d71d3c`).
- Next engineering gate: integrate the synchronized multi-course solve into a production-appropriate coupling design only after accounting for per-course internal spring/interface storage and sample-varying bridge displacement; then measure full-system energy balance and real-time cost. Preserve FP64, all 1,083 modes, and configured substeps.


## Windows #679 — 4,096-sample synchronized solver cost — 2026-12-17

- Verified source head `794346fd10978a34b1963d610ad3ba528419b5f9` in [Windows Actions run 50000777492](https://github.com/udjd2772/Gameand/actions/runs/50000777492): Standalone/VST3 build PASS; CTest **9/9 PASS**.
- Eight actual course instances + full 1,083-mode board, 4,096-sample test-only synchronized reference: max force residual **9.99287736e-11 N**; max port-work residual **3.12555158e-19 J**; max iterations **7**; mean iterations **6.586914**; solver elapsed **1,268.687 ms**. Histogram: 1:71, 2:1, 3:8, 4:42, 5:9, 6:1085, 7:2880.
- Interpretation: the reference closes its tested sample-level force/port-work equations to tight numerical tolerances, but requires seven iterations for most samples and incurs substantial replay cost. Do not integrate this implementation directly into processBlock. Keep production coupling unchanged while developing a solver that reuses course tangent/impedance information or otherwise avoids repeated full course-state copies.
- Actual JUCE processBlock diagnostic: one-note RTF **0.262021**, six-note RTF **0.604272**; A4 estimate 441.785 Hz, periodicity 0.998846. Hosted-runner figures are not user-machine guarantees.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50000777492/artifacts/17091078330), 71,580,962 bytes; SHA-256 `7f15137bae29924ee8d83d9fb5a555335d1e0e6aa2e26627a3ca821aa0907292`.
- Gates: Windows CI PASS; CTest 9/9 PASS; test-reference sample-port closure PASS; production global course/board energy conservation NOT ESTABLISHED; real-time viability of this iterative method NOT ESTABLISHED; physical acoustic calibration/listening approval NOT APPROVED.


## Windows #682 — test-reference copy-cost optimization — 2026-12-17

- Latest verified source head: `8a6d82f6123a440b25f0a660982dbb0aab9daff4`; [Actions run 50002813228](https://github.com/udjd2772/Gameand/actions/runs/50002813228) completed successfully. Windows x64/MSVC Standalone/VST3 build PASS; CTest **9/9 PASS**.
- In the 4,096-sample eight-course/full-1,083-mode test reference, removed a redundant copy of the entire eight-course state array from each fixed-point iteration; only the course currently replayed is copied. This is a test-only optimization; production physics and FP64 state are unchanged.
- Measured solver elapsed time: **1,189.076 ms**, versus **1,268.687 ms** in #679 (single-run reduction **6.27%**). Iterations unchanged: max 7, mean 6.586914, histogram 1:71 / 2:1 / 3:8 / 4:42 / 5:9 / 6:1085 / 7:2880. Do not interpret this hosted-runner test-reference result as a production audio speedup.
- Numerical residuals retained: max force **9.99287736e-11 N**; max port-work **3.12555158e-19 J**.
- Actual JUCE processBlock: one-note RTF **0.242567**, six-note **0.618238**, twelve-note **0.859055**; A4 441.785 Hz, periodicity 0.998846. These variable hosted-runner measurements are not acoustic acceptance.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50002813228/artifacts/17092054957), 71,580,993 bytes, SHA-256 `893bc0ca365c79ba2fb9bd20950b82bb6472f33510c422b560ad4ed45d666baf`; expires 2026-12-31.
- Gates: Windows CI PASS; CTest 9/9 PASS; test-reference redundant-copy optimization measured; production partitioned/global energy closure NOT ESTABLISHED; acoustic calibration/listening approval NOT APPROVED.


## Windows #683 — documentation-head rebuild and current measured limits — 2026-12-17

- Documentation-head source: `8864a93ea639424b2c1afe65f3229af665f183bd`; [Actions run 50007221911](https://github.com/udjd2772/Gameand/actions/runs/50007221911) PASS; Windows x64/MSVC Standalone/VST3; CTest **9/9**.
- Eight-course/full-1,083-mode synchronized test reference: **1,152.937 ms** for 4,096 samples; max force residual `9.99287736e-11 N`, max port-work residual `3.12555158e-19 J`; max 7, mean 6.586914 iterations. Test reference only; not production performance.
- Production partitioned work residual remains **2.64140803e-05 J (1x)**, **2.64114386e-05 J (2x)**, **2.64107791e-05 J (4x)**. The residual is accounted for by the measured mismatch between geometric board velocity and the force-conjugate discrete-gradient velocity. No production global energy-conservation claim.
- Actual JUCE processBlock RTF: one-note **0.300635**, six-note **0.637182**, twelve-note **0.939112**. The twelve-note case is near real-time limit on this runner; do not treat one runner's value as a stable hardware benchmark. A4 estimate 441.785 Hz, periodicity 0.998846; neither metric proves acoustic realism.
- Component profile at 12 voices / 48 kHz / 48,000 samples: course 963.851 ms, board 517.489 ms. Isolated projection: 4 zones 9.30031 us/output sample; 8 zones 10.7178 us/output sample. Next performance investigation should focus on the measured all-mode bridge-port projection while preserving all 1,083 FP64 modes and all requested ports.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50007221911/artifacts/17094636739), 71,581,027 bytes, SHA-256 `215ee2eaef78feb2ddf1aa820c1ba0855659f80a17f98f8cf55f1dc0692dbfb0`; expires 2026-12-31.
- Gates: Windows CI PASS; CTest 9/9 PASS; production energy closure NOT ESTABLISHED; acoustic calibration/listening approval NOT APPROVED.


## Windows #683 — documentation-head verification — 2026-12-17

- Source head `8864a93ea639424b2c1afe65f3229af665f183bd`; [Actions run 50007221911](https://github.com/udjd2772/Gameand/actions/runs/50007221911): Windows x64/MSVC Standalone/VST3 PASS; CTest **9/9 PASS**.
- 4,096-sample synchronized eight-course/full-1,083-mode test reference: **1,152.937 ms**; max force residual **9.99287736e-11 N**; max port-work residual **3.12555158e-19 J**; max/mean iterations 7 / 6.586914; histogram unchanged from #679/#682. Runner timing is not a controlled benchmark and does not imply production RTF improvement.
- Production partitioned course/board work residual remains **2.64140803e-05 J** at 1x, **2.64114386e-05 J** at 2x, **2.64107791e-05 J** at 4x. The measured gap is fully accounted for by mismatch between projected instantaneous board velocity and the discrete-gradient force-conjugate velocity. Production conservation is therefore NOT established.
- Processor render diagnostics: 1-note RTF 0.300635, 6-note 0.637182, 12-note 0.939112; A4 441.785 Hz / periodicity 0.998846. Hosted-runner variability; not acoustic acceptance.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50007221911/artifacts/17094636739), 71,581,027 bytes, SHA-256 `215ee2eaef78feb2ddf1aa820c1ba0855659f80a17f98f8cf55f1dc0692dbfb0`; expires 2026-12-31.
- Gates: Windows CI PASS; CTest 9/9 PASS; production energy closure NOT ESTABLISHED; acoustic calibration/listening approval NOT APPROVED.


## Latest source change — orthotropic constitutive cross term (2026-12-17)

Source head: `6a14c4a3d328a74b38e0dce83b72e8da838322a0` on `physics/soundboard-modal-redesign`.

The soundboard's mixed bending coefficient no longer assumes γ=1 via `sqrt(D11*D22)`. It now uses the Norway-spruce literature prior γ=0.5257913865833348 derived from Boutillon & Ege (2013), Table 1 and the orthotropic plate constitutive equations. This changes the actual modal frequency calculation. For the existing provisional geometry/constants, the first calculated mode changes from 61.6369 Hz to about 53.8719 Hz.

**Limit:** this is not a calibrated soundboard. The directional rigidities and areal mass are still provisional homogenized values, and the bare-panel material ratio is only a first-order prior when applied to a ribbed board. The model still lacks measured piano-specific geometry, rim/case coordinates, explicit rib/bridge heterogeneity, modal-shape/mobility fitting, high-frequency inter-rib waveguides and global passive course-board coupling. No listening approval is implied. Windows build/test validation for this commit is pending.


### Current source/test head — 2026-12-17

- Source: `6a14c4a3d328a74b38e0dce83b72e8da838322a0` — explicit Norway-spruce orthotropic mixed bending coefficient.
- Regression test: `f955840cb4e2a2749986fb7c049a6cad927d1734` — checks the resulting first provisional Ritz mode (53.87185 Hz at 48 kHz).
- Windows Actions for the source change: [PR run #689](https://github.com/udjd2772/Gameand/actions/runs/50012990052) pending at last check; [push run #688](https://github.com/udjd2772/Gameand/actions/runs/50012979840) queued. No build/test result is claimed yet.
- The change is a literature-informed constitutive correction, not a calibrated board model. The old rectangular geometry, provisional homogenized D11/D22 and areal mass, missing ribs/bridge/rim topology, and sample-held string-board coupling remain unresolved. Not approved for listening.

## External engine reuse audit — 2026-12-17

A source/license/precision comparison is recorded in [DONOR_ENGINE_AUDIT_2026-12-17.md](DONOR_ENGINE_AUDIT_2026-12-17.md). No donor code has been integrated. Pianolib is the first source tree to inspect (C++ toolbox, GPLv3 per its 2024 paper), but the GitLab source could not be retrieved in this environment, so its actual scope and FP64 implementation remain unverified. Unsampled Piano has the most relevant visible geometry-dependent FEM, but its real-time engine uses FP32 and its FEM shape/reaction storage is quantized; it cannot be copied wholesale. Coopiano is double-based but its soundboard is a stochastic empirical modal IR, not the required geometry-resolved plate model. Do not replace the current physical course/board path until an exact donor component is inspected and validated.

**Current Windows validation:** source head 1400c0a0e875f06f89e009a82a22ea8a4c1f1a08, [Actions #693](https://github.com/udjd2772/Gameand/actions/runs/50013101205). Configure passed; Standalone/VST3 build was still running at the last poll; CTest had not started. No build/test success is claimed for this head.
## Expanded research intake policy — 2026-12-17

The donor audit now includes Dussek, OpenPiano, bBpiano and additional research references. Relevant research will be reviewed regardless of commercial-use classification. Code reuse is a separate question: public repository visibility or a non-commercial intention does not grant copying rights. bBpiano's current proprietary license expressly prohibits cloning its implementation, so its papers/references may be studied but its engine code will not be copied. Dussek and OpenPiano are valuable AGPL references, but their inspected real-time paths contain FP32 buffers/kernels; neither may be adopted unchanged under the FP64 requirement. Full details and next priorities are in [DONOR_ENGINE_AUDIT_2026-12-17.md](DONOR_ENGINE_AUDIT_2026-12-17.md).


## 2026-12-18 — Latest source correction: affine-port request API

Source head before correction: `8be350009ea09a5fe2e22054abafa11a510d2e8f`. Windows Actions #746 (push) and #747 (PR) failed in the test-target compile because the test referenced a discrete affine-port request method that was not present in `Soundboard`. Standalone and VST3 binaries compiled, but CTest and artifact upload were skipped. The documented opt-in behavior was not actually implemented in the source.

The correction adds the missing API and request mask, computes affine velocity/midpoint offsets only for explicitly requested zones, and updates all synchronized reference fixtures to make those requests. Geometric bridge projections and the 1,083-mode FP64 recurrence are retained. No physical equations or tolerances were relaxed. New Windows build/test validation is pending; acoustic and listening approval remain NOT APPROVED.


## 2026-12-18 — Affine-map modal regression fixture correction

Windows runs #748/#749 compiled Standalone and VST3 but each had one CTest failure: the modal affine-map regression had not opted into the newly explicit per-zone map request. The fixture now requests both the primary and cross-coupled zones before rendering the source board. Existing numeric tolerances are retained. Synchronized course/board port residual checks and generalized eigen solver tests passed. Twelve-note real-time factor varied between 1.12047 (push run, gate failed) and 0.867199 (PR run, gate passed); treat performance as variable and not yet conclusively accepted. Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Orthotropic material constitutive foundation

Source head before this change: `d3c66891fe2ab860684b5acc30563aef3913641c`.

- Added a material-input-based plane-stress orthotropic plate rigidity calculation for FP64 D11, D22, D12 and D66, including Poisson reciprocity and positive-definiteness checks.
- The current Norway-spruce literature inputs reproduce the existing mixed coefficient ratio 0.5257913865833348; the production diagonal modal approximation is not intentionally changed by this refactor.
- Added independent checks for the spruce coefficient, isotropic limit, thickness-cubed scaling, and invalid inputs.
- This is a constitutive foundation only. It does not implement a geometry-resolved plate, ribs, rim constraints, a coupled Ritz/FEM eigenproblem, or calibrated modal residues.
- Windows Actions #750 on the prior source built Standalone/VST3 but failed 1/10 tests because twelve-note RTF was 1.07958. The <1.0 threshold is retained. The new source requires its own Windows build and full CTest validation.
- Acoustic/listening approval: NOT APPROVED.


### Follow-up source correction — orthotropic material test output

The diagnostic test's output newline literals were corrected in commit `f73dd0c066a2755bb098b891587d4a45b5684aa8`. This is a source-format correction only; the numerical assertions and model equations are unchanged. Windows run #752 was cancelled before configuration completed when the branch advanced, so this source head still requires a fresh complete Windows validation.


## 2026-12-18 — C1 orthotropic Kirchhoff plate element foundation

- Added a local 4-node, 16-DOF bicubic Hermite plate element, with FP64 stiffness and consistent mass matrices integrated by 4x4 Gauss quadrature.
- Uses complete aligned orthotropic bending coefficients (D11, D22, D12, D66); areal mass is a separate explicit input.
- Independent tests cover symmetry, rigid transverse fields, constant-curvature patch energy, areal-mass conservation and invalid inputs.
- Not yet a piano soundboard model: mesh assembly, ribs, rim/frame constraints, bridge zones, sparse generalized eigensolution and measured modal calibration remain outstanding. Production audio still uses the prior 1,083-mode provisional approximation.
- Prior Windows run #756: Standalone/VST3 built; 10/11 tests passed. Twelve-note JUCE processBlock RTF was 1.12999, failing the unchanged <1.0 gate. New source requires fresh validation.
- Acoustic/listening approval: NOT APPROVED.


## 2026-12-18 — Latest verified source and next physical-model gate

- Corrected plate-element test newline literals are now covered by successful Windows x64/MSVC Push #759 and PR #760. Both runs built Standalone/VST3, passed the physics/processor test step and uploaded the Windows artifact. PR diagnostic release publication succeeded.
- New structured sparse mesh assembly is being added after those runs and therefore has not yet been Windows-validated. Do not treat the previous green runs as validation of the new assembler.
- The local C1 plate element is now extended toward global matrices, but physical rim/frame/rib support, bridge attachment, constrained sparse eigensolution, damping, radiation and measured piano calibration remain unimplemented.
- Production audio still uses the provisional 1,083-mode approximation. No acoustic/listening approval is implied by CI.


> **2026-12-18 sparse boundary algebra:** Added exact homogeneous fixed-DOF elimination for the sparse generalized pair (K, M), retaining the free-coordinate map and removing identical rows/columns from both matrices. This does not select actual piano-rim support conditions; no physical boundary is assumed. Regression and Windows Actions validation for this new reducer are pending. Existing production soundboard/audio remains unchanged and listening approval is NOT APPROVED.


> **2026-12-18 runner diagnostic — run #769:** Windows Standalone/VST3 build and 14/14 CTest cases were reported passed. Twelve-note RTF was 0.993032; no robust performance headroom is claimed. This validates the corrected mesh/constraint fixture, not the new edge-foundation source.
>
> **New unvalidated source — 2026-12-18:** A separate sparse FP64 edge-foundation stiffness operator with dimensioned transverse and normal-slope coefficients is added. It is not yet connected to global K/M or production audio; new quadrature/energy tests require Windows validation. No piano rim coefficients are assumed. Acoustic/listening approval: NOT APPROVED.


> **2026-12-18 Windows verification of edge foundation — source 00f01ca406cd9421a588027ef112d4893bb7b1b9:** PR run 50170062344 passed all 15/15 CTest cases and built Standalone/VST3; edge-foundation test passed. Paired push run 50170050855 compiled but 12-note RTF was 1.10387 (failure); PR-run RTF was 0.903198. Keep the <1.0 gate; runner variance remains unresolved.
>
> **New unvalidated sparse composition — 2026-12-18:** Added CSR K+S merge and tests for plate K plus edge K, exact unchanged M, symmetry and malformed input. Awaiting Windows validation. No rim coefficients or production audio integration.


## 2026-12-18 — Correct sparse matrix test registration after Windows configure failure

- Windows PR Actions #774 (run 50193178179, merge commit 3806d4df441ead689f6516ba9c1ac8fa5503eaff) failed during CMake generation, before compilation: `tests/physics/SparsePlateMatrixOperationsTests.cpp` was referenced by a standalone target but does not exist.
- The CSR addition implementation and assertions are already exercised from `tests/physics/OrthotropicPlateEdgeFoundationTests.cpp`; that fixture constructs plate K/M, merges K_plate + K_edge, verifies unchanged mass, checks symmetry and rejects malformed input.
- Removed only the stale duplicate executable/test registration from CMakeLists.txt. Kept the integrated regression and all assertions. No test was disabled, no tolerance or physical parameter changed, and no FP64/model path changed.
- Required next gate: rerun Windows Standalone/VST3 configure/build and the complete CTest suite against the corrected PR head. Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Preserve zero CSR identity after negative-input tests

- Windows PR Actions #775 (run 50203805568, source 9384d7d86a5dc7607a4b199090edf11418ee905a) configured and built Standalone/VST3 successfully, then failed CTest 13/15.
- Failure 1: edge-foundation test reused the zero CSR object after intentionally rejected negative/infinite-coefficient assembly. The production assembly contract correctly clears output on failure, so the later K+0 identity assertion was given an empty matrix. The test now explicitly checks output clearing and reassembles a dimensioned zero operator before testing the additive identity. No production code behavior changed.
- Failure 2: twelve-note JUCE processBlock RTF was 1.09237 (six-note 0.735); the <1.0 real-time gate remains unchanged. Component profile at 12 voices measured course 1,308.48 ms and board 997.562 ms per 48,000 samples; the isolated eight-zone port projection measured 788.447 ms. This indicates that per-sample 1,083-mode board updates plus repeated spatial port reductions dominate the measured cost. No accuracy, mode-count, or precision reduction is authorized.
- The other 13 CTest cases passed, including the generalized FP64 eigenpair residual/mass-orthogonality test and sparse plate mesh test. Standalone/VST3 compilation passed; test failure prevented artifact publication.
- Next work: validate the corrected fixture on Windows, then profile and optimize only the measured board update/port-projection loops while preserving all 1,083 modes and FP64 state. Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Windows validation and soundboard input-loop optimization

- PR Windows Actions #778 (run 50206910287) and push Actions #777 (run 50206904877), source `cc27d9b640375088401afd4928d0c1d32083897a`, both completed successfully: Standalone/VST3 build, all 15/15 CTest cases, artifact collection and upload. The PR diagnostic artifact is `Gameand-Windows-x64` (71,611,613 bytes; artifact ID 17187373432). It is not an acoustically approved release.
- Actual JUCE processBlock diagnostic: 48 kHz, 256-voice setting, 1-second render; render time 281.489 ms (RTF 0.281489), peak 0.391575, RMS 0.0630456, estimated A4 442.659 Hz, periodicity 0.999165. This is a numerical/throughput diagnostic, not proof of realistic piano timbre.
- Component profile at 12 synthetic voices measured course 942.928 ms and board 691.487 ms over 48,000 samples. The eight-zone isolated board profile measured 618.448 ms (12.8843 us/output sample); the profile uses eight queried bridge ports and 1,083 modes.
- Based on that measured hot path, the modal input accumulation is being changed from mode-major gathers across zone-major rows to contiguous per-zone SAXPY passes into preallocated FP64 scratch. The per-mode force sum retains ascending zone order; modal count, recurrence, sample timing and precision are unchanged. This source change is pending Windows revalidation.
- Acoustic/listening approval remains NOT APPROVED. The existing diagnostic labels explicitly state that coupled-course and processor render results are pending physical calibration/final acceptance.


## 2026-12-18 — Remove twelve-note real-time performance gate

- User direction: twelve-note performance testing is excluded from all future pass/fail decisions.
- Updated `tests/processor/ProcessorRenderTests.cpp`: removed the twelve-note wall-clock timer, render-time output and RTF < 1.0 assertion. The twelve-note render remains only as a functional integration check for finite, non-clipping, non-silent output; it no longer measures or gates speed.
- Updated the CMake test comment to make the policy explicit. The six-note diagnostic is unchanged. All physical-model, FP64, modal, numerical, and remaining processor assertions remain enabled; no tests or precision checks were removed.
- Historical 12-note RTF failures remain in the log as historical observations only and must not be used to mark a future build failed. New builds must be judged by compilation and the remaining functional/numerical tests.


## 2026-12-18 — Remove twelve-voice timing from component profiles

- Follow-up audit found that the non-gating component profile executable still timed a 12-voice course batch and used 12 synthetic bridge drives in its timed port-projection trials.
- Removed the 12-voice course timing case and reduced the timed bridge-drive workload to six voices. One- and six-voice component diagnostics remain; the separate six-note processor diagnostic is unchanged.
- No twelve-note elapsed-time or throughput result is produced by the component profile. Functional twelve-note processor rendering remains a non-timing integration check only.
- No production physics, FP64 state, modal count, sample rate, substep resolution, or physical parameter was changed. Windows validation is required for this test-only cleanup.
- Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Sixteen-note regression and damper-active free-mode specialization

- Windows push run `50217699873` checked out source commit `bf6c88dd984cc5a6c1658a6658bf294cc558aed9`. Standalone and VST3 compilation succeeded; CTest failed 14/15 only because the 16-note real-time gate measured RTF 1.24785 (1,251.18 ms for the approximately one-second render). Six-note RTF was 0.788382. The 12-note section remained functional-only with no timing metric.
- The 16-voice component profile measured course time 1,243.71 ms and shared-board time 989.019 ms per 48,000 output samples. This confirms that both the per-course solver and shared board remain expensive; the earlier coefficient-precompute candidate did not meet the 16-note gate.
- New source candidate: when hammer contact is absent, the modal equation is linear even while the damper is falling. Cache damper damping divided by modal mass during `prepare()`, then use a specialized FP64 free-string recurrence with the live damper-contact multiplier. This avoids the generic per-mode contact lambda and repeated force-to-acceleration conversion while retaining every modal stiffness, base damping, damper damping, bridge reaction, and internal substep.
- This candidate has not yet passed Windows regression. The 16-note RTF < 1.0 gate remains mandatory; 12-note performance measurement remains excluded. Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Orthotropic material-axis rotation foundation

- Shifted the immediate development focus from performance optimization to physical engine development; 16-note performance remains a regression gate but is not the current design target.
- Added a rotated full orthotropic Kirchhoff bending tensor with D16/D26 terms and included those terms in the C1 Hermite plate element stiffness. Added tensor admissibility and rotation/patch-energy regressions.
- The next required model steps are to propagate per-element grain angle through mesh assembly, then implement sparse generalized eigenanalysis and connect its validated 2-D eigenvectors to the production soundboard. This commit is not a complete coupled FEM replacement. Windows validation pending; acoustic approval NOT APPROVED.


## 2026-12-18 — Per-element orthotropic grain orientation in FEM mesh

- Structured plate assembly now accepts a material-axis angle per element and rotates the complete bending tensor before assembling local stiffness. Mixed-orientation dense-reference tests were added; consistent mass is verified unchanged.
- This is a FEM foundation step, not yet a complete soundboard eigenmode engine. Sparse generalized eigenanalysis and production modal-bank integration remain outstanding. Windows validation pending; listening approval NOT APPROVED.


## 2026-12-18 — Add FP64 Euler–Bernoulli soundboard rib element

- Added a two-node rib bending element with the standard Euler–Bernoulli 4×4 stiffness matrix and consistent 4×4 mass matrix. Inputs are explicit SI material/section values: span, Young's modulus, second moment, cross-sectional area and density.
- The local coordinates are [w1, dw/ds1, w2, dw/ds2]. A later plate assembly maps an x-oriented rib to [w, wx] and a y-oriented rib to [w, wy], preserving the plate's C1 Hermite nodal kinematics.
- Added checks for symmetric stiffness/mass, zero energy in rigid translation/rotation, positive energy for relative transverse displacement, and exact total rib-mass conservation.
- This commit adds the physical beam element only. It is not yet assembled into the plate CSR matrices, and rib positions/sections, bridge attachment, and support constraints are not yet represented. No claim of a completed coupled soundboard model or acoustic validity is made. Windows Actions validation pending.


## 2026-12-18 — Couple rib lines into global orthotropic plate CSR operators

- Added an offline assembly API that inserts x- or y-directed Euler–Bernoulli rib contributions into the plate stiffness and consistent mass CSR matrices. Beam endpoints share plate C1 nodal displacement and directional slope: [w, wx] for x ribs and [w, wy] for y ribs.
- Rib geometry and section are explicit: selected mesh node line, span, Young's modulus, second moment, area and density. The insertion is atomic; invalid line indices or invalid inputs leave the original matrix pair unchanged.
- Added regressions for both rib orientations, global CSR symmetry, shared slope-DOF coupling and conservation of combined plate-plus-rib translational mass.
- Piano-specific rib maps/sections, bridge attachment, rim/frame boundaries and production soundboard integration remain outstanding. Acoustic approval remains NOT APPROVED; Windows Actions validation pending.


## Windows Actions response — 2026-12-18 (run 50238128271)

- MSVC configure and standalone/VST3 compilation succeeded.
- CTest failed in two targets. The new rib assembly regression incorrectly required the CSR nonzero count to increase. Rib contributions can legitimately merge into entries already present in the plate's CSR sparsity pattern; nonzero-count growth is therefore not a valid assembly criterion. Replaced that assertion with direct operator-difference checks while retaining global dimension, symmetry, axis-coupling and mass-conservation checks.
- The processor render test also failed its active 16-note real-time performance gate: 1.21964 s render time for a 1.0 s audio interval (real-time factor 1.2164). This is a genuine performance regression/failure, not a compile issue. Per project priority, no precision-reducing shortcut or premature engine optimization is being introduced before the physical model is complete. The 16-note gate remains active and must pass in later optimization work.
- Actions run: Windows build/test failed; documentation policy passed. Artifact upload was skipped. Acoustic approval remains NOT APPROVED.


## 2026-12-18 — Asymmetric piano-rim boundary foundation

- Replaced the single uniform edge-foundation parameterization with four independently configurable boundaries (left/right/bottom/top), each carrying separate transverse and rotational support stiffness in FP64.
- Kept the homogeneous overload as a compatibility wrapper; the new physical model can represent asymmetric rim/frame attachment without imposing equal support on all four sides.
- Added regressions for a single compliant edge, a rotation-only edge that leaves rigid translation unpenalized, and rejection of invalid per-edge coefficients. Existing uniform-boundary energy and affine-tilt tests remain.
- This is a boundary-condition building block, not a calibrated rim model: actual edge maps and frequency-dependent frame/rim impedance still require instrument geometry and measurements. Windows x64/MSVC validation pending; no acoustic approval claimed.


## 2026-12-18 — FP64 orthotropic plate geometric stiffness from membrane prestress

- Added a four-node C1 Hermite element operator for the initial-stress contribution \(K_G=\int(N_{xx}w_{,x}v_{,x}+N_{yy}w_{,y}v_{,y}+N_{xy}(w_{,x}v_{,y}+w_{,y}v_{,x}))dA\). The three in-plane membrane resultants are supplied independently in SI units and may vary by element in the later global assembly.
- The operator is separate from bending rigidity and mass; it preserves FP64 and does not invent a crown or infer downbearing forces. Tensile and compressive signs are retained, allowing tangent-stiffness and buckling studies.
- Regressions check symmetry, exact constant-slope energy in both axes, the in-plane shear cross term, exact zero-stress behavior and rejection of non-finite stress. This element operator is not yet assembled into global K or derived from a solved piano equilibrium; those remain subsequent milestones. Windows validation pending; no acoustic approval claimed.


## 2026-12-19 — Stage 17: safeguarded secant acceleration for production bridge-port solve

- Source baseline `95e2e5c0d497d98502ea6a1e566cf351f82239f0`: Windows Push #960 (`50325993452`) and PR #961 (`50326005623`) both built Standalone/VST3 successfully but failed CTest 19/20. The only failing CTest was the processor render.
- The production single-note discrete work check now passed at maximum relative residual **6.07265e-11** and maximum absolute residual **1.44002e-25 J**. This confirms the stricter force solve addresses the earlier single-note port-work failure.
- Six-note real JUCE rendering failed real time: RTF **2.07302** (Push) and **2.12505** (PR). The failing six-note gate prevented both runs from reaching the 16-note performance/work gates. There is no 16-note measurement and no Windows artifact for this candidate.
- Stage 17 replaces plain Picard-only force updates with safeguarded depth-one Anderson/secant acceleration over the eight bridge zones. It solves the same fixed-point equation and keeps the (10^{-13}) residual target. Unsafe/non-finite extrapolations revert to the plain Picard step. The six-note test gains iteration/work diagnostics and requires multi-note port-work closure.
- This candidate is awaiting Windows x64/MSVC build and complete CTest. FP64 state, plate eigenmodes, string modes, substep limits and all physical coefficients remain unchanged. The 16-note performance gate is preserved. Listening approval: **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## 2026-12-19 — Stage 18: state-only course replay workspace and full-render coupling metrics

- Stage 17 source `56eb338e7716a4cc3899acc5464acff88acd4085`: Push #962 and PR #963 compiled Standalone/VST3 but failed CTest 19/20. The six-note RTF was 2.73719 / 2.80936 with five maximum fixed-point iterations. Single-note port-work relative residual reached 1.48246e-15; six-note residual reached 8.13467e-14. No artifact was uploaded.
- Profiling shows 6-voice isolated course+board time near 0.87 s, while actual JUCE render took 2.74–2.81 s. Fixed-point trial replay copied each complete course, including immutable coefficient banks, on every iteration. Stage 18 changes those copies to one per-note workspace initialization plus state-only restore/commit.
- Added a regression that verifies identical one-sample continuation after dynamic-state restoration. Added cumulative (prepare-to-release interval) iteration mean/maximum, failure counts and work residual maxima. Six-note and single-note work assertions now cover the entire test render, not merely the last host block.
- Stage 18 is awaiting Windows validation. The 16-note real-time gate remains active and unchanged; it was not reached by Stage 17. FP64, physics parameters, modal counts and integration accuracy are unchanged. Status: **FAILED predecessor / NEW CANDIDATE PENDING / NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## 2026-12-19 — Stage 18 Windows validation result and Stage 19 correction

- Stage 18 source commit `579bc09e0cad6d8866075c19766883e6a55eba1f` was checked on Windows x64/MSVC. Push Actions [#964 / run 50331768413](https://github.com/udjd2772/Gameand/actions/runs/50331768413) and PR Actions [#965 / run 50331781550](https://github.com/udjd2772/Gameand/actions/runs/50331781550) both completed with **Build standalone and VST3 = FAILED**.
- CMake configuration succeeded, but compilation stopped in `PluginProcessor.h` / `PluginProcessor.cpp`: MSVC C2365 reported that `bridgePortSolveFailureSamplesSincePrepare` was redeclared as a member field after already being declared as an accessor. Follow-on C3867/C2440/C2659/C2171/C2105 errors came from referring to the accessor as though it were the counter storage.
- CTest and artifact collection were skipped in both runs. **No Stage 18 test result, 6-note RTF, 16-note measurement, or binary artifact exists.** Documentation-policy Push #926 / PR #927 passed, but those are not binary validation.
- Stage 19 renames only the private backing counter to `bridgePortSolveFailureSampleCountSincePrepare`; the public accessor and counter semantics remain unchanged. No solver, mechanics, precision, mode-count, substep or performance threshold changes are intended.
- The state-only course restore regression, cumulative port-work checks, six-note real-time gate and 16-note gate still require a complete successful Windows build and CTest run. Listening approval remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## 2026-12-19 — Stage 19 Windows result and Stage 20 map batching

- Stage 19 Push #966 and PR #967 both compiled Standalone/VST3, then passed CTest 19/20. The only failure was the retained 16-note real-time gate.
- PR #967 measured six-note RTF **1.69835** and 16-note RTF **3.43438**. Push #966 measured six-note RTF **2.03904** and 16-note RTF **4.09483**. Maximum six-note solve iterations **5**, failed samples **0**, and maximum relative work residual **1.00041e-10**. Dynamic-state continuation and 12-note functional tests passed.
- No 16-note acceptance or artifact exists; collection was skipped after CTest failure.
- Stage 20 batches the shared eight-zone soundboard affine outputs once per fixed-point iteration, eliminating duplicate row products per course. FP64 arithmetic, equations, mode/substep budgets and solver/work tolerances remain unchanged. Batch-versus-scalar equivalence regression added. Windows validation pending. Listening approval: **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


> **2026-12-19 — Stage 21: 6음·16음 성능검사 제외 및 기능검사 유지 (Windows 검증 대기):** 사용자의 최신 지시에 따라 6음·16음 처리시간 및 실시간 배율 검사는 통과 기준에서 제외한다. 6음·16음 실제 JUCE 렌더 자체는 유지하되 FP32 출력의 유한성·비클리핑·비무음, 생산 8포트 솔버의 수렴/실패 샘플 수, 이산 포트 일률 상대 잔차는 계속 검사한다. gameand_physics_component_profile_tests 실행은 CTest에서 제외하고 수동 프로파일링용 빌드 타깃으로만 남긴다. 물리식, FP64 내부 계산, 48개 결합 향판 모드 예산, 현 모드 및 서브스텝, 솔버 수렴 허용치와 포트 일률 허용치는 바꾸지 않았다.

> **Stage 20 Windows 결과:** Push #968 (run ID 50335743961)과 PR #969 (run ID 50335754347)은 모두 Windows 2022/MSVC Standalone/VST3 빌드에 성공했다. 기존 CTest는 20개 중 19개 통과했고 유일한 실패는 16음 실시간 배율 조건이었다. Push 측정은 6음 2.0177, 16음 4.04277, PR 측정은 6음 1.27368, 16음 2.6018이었다. 이 시간/배율 값은 사용자의 지시에 따라 이후 성능 합격 기준으로 사용하지 않는다. Push #968의 1음 렌더는 0.525928초/약 1초 오디오, 6음 포트 솔버 실패 샘플 0, 최대 반복 5, 최대 상대 포트 일률 잔차 1.00041e-10이었다. 12음 기능 검사는 통과했다. CTest 실패 뒤 artifact 수집은 건너뛰어 두 run 모두 배포 산출물은 없다. Stage 21에서 성능 조건만 제거하고 기능·수치 검사를 유지한다. 물리/청음 판정은 **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


> **Stage 21 Actions 시작:** Source commit [49bf5bb81f2526b8f21f59f916d1f31481d9c00b](https://github.com/udjd2772/Gameand/commit/49bf5bb81f2526b8f21f59f916d1f31481d9c00b). Windows Push candidate #970 (run ID 50339160435), PR candidate #971 (run ID 50339171082). Documentation policy Push #932 (run ID 50339160473) 및 PR #933 (run ID 50339171118)은 통과했다. Windows compile/CTest는 실행 중이며 결과는 아직 확정되지 않았다.

## 2026-12-19 — Stage 21 final Windows verification

- Source implementation commit: [49bf5bb81f2526b8f21f59f916d1f31481d9c00b](https://github.com/udjd2772/Gameand/commit/49bf5bb81f2526b8f21f59f916d1f31481d9c00b); latest PR-head documentation commit: [93707f0163d0a2f1d830398869162de6a3652f1e](https://github.com/udjd2772/Gameand/commit/93707f0163d0a2f1d830398869162de6a3652f1e).
- Windows Push #970 / run `50339160435`: Configure, Standalone/VST3 build, CTest **19/19**, artifact collection and upload all passed. [Windows ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/50339160435/artifacts/17245763997), SHA-256 `7ed3c44ebd720b8295d255219d9c80e06c4fcd25955ec1912a8f66354470a1a0`.
- Windows PR #971 / run `50339171082` was cancelled during Configure after a documentation-only PR-head update. It did not reach compilation or CTest and produced no artifact. This is a cancelled superseded run, not a source failure.
- Windows PR #972 / run `50339515611` checked the final PR head. Configure, Standalone/VST3 build, CTest **19/19**, artifact collection/upload and PR diagnostic Release publication all passed. [Actions ZIP artifact](https://github.com/udjd2772/Gameand/actions/runs/50339515611/artifacts/17247460167), SHA-256 `b4c25f1867aa2570541594cc4612ad36662bb4bf18684d9cf3ef569b8a545aa9`. Versioned [candidate-build-972 Release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-972) contains `Gameand-972-Windows-x64.zip`; release-asset SHA-256 `ce9d843cc23c7a094bba21a8a89f3de4d66c0de68ac52ccac56bd231359ea805`.
- Both completed validation runs used the same Stage 21 test policy: six-/sixteen-note elapsed time and real-time factor are not pass/fail criteria. Actual render tests and physical/numerical checks remain.
- Six-note test: mean port-solve iterations `4.95213`, maximum `5`, solve-failure samples `0`, maximum relative course/board port-work residual `1.00041e-10`.
- Sixteen-note test: finite, non-clipping and non-silent JUCE output; bridge-port solve converged; maximum absolute/relative discrete port-work residual `1.98523e-23 J` / `2.55834e-14`. Twelve-note functional rendering passed as well.
- Documentation policy Push #932 / PR #933 and docs-only follow-up Push #934 / PR #935 passed.
- These results establish Windows build/package completion and the named regressions only. They do not establish full global energy conservation, measured piano modal/acoustic calibration or listening quality. Physical/acoustic acceptance remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.

## 2026-12-19 — Stage 22: optional per-sample course dissipation ledger (Windows validation pending)

- Added an opt-in, allocation-free course dissipation snapshot for each output sample. It reports string modal/distributed damper viscous loss, bridge viscous loss, internal modal-board viscous loss, bridge-contact dashpot loss and hereditary felt-memory relaxation loss.
- Each loss channel is integrated from start/end power over the existing velocity-Verlet substeps with trapezoidal quadrature. The felt term is derived from the current stored hereditary felt-energy function and memory relaxation ODE.
- Added regressions for an explicitly lossless course (all reported losses exactly zero), all five positive finite loss channels in a damped course, and 1x/2x/4x oversampling diagnostics of initial/final energy, cumulative dissipation and residual. The residual is reported but not given an invented acceptance tolerance.
- Dynamic-state workspace restore now copies the most recent dissipation snapshot. The diagnostic remains disabled by default.
- No physical equation, force coefficient, FP64 arithmetic, string/board mode count, substep policy, solver tolerance, port-work limit or six-/sixteen-note timing policy changed.
- Important limitation: this is a per-course trapezoidal dissipated-work estimate. It is not an exact discrete energy identity, and it is not yet combined with the shared orthotropic board's separate exact recurrence loss ledger or the production multi-note port-work sum. Global course/board energy closure remains open. Windows validation is pending; listening approval remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


> **Stage 22 Actions started:** Source commit [8bea9e9f64ecccb0db367e009d5b39a97758f4f9](https://github.com/udjd2772/Gameand/commit/8bea9e9f64ecccb0db367e009d5b39a97758f4f9). Windows Push candidate #974 / run `50343431642`; Windows PR candidate #975 / run `50343442232`. Documentation policy Push #938 / run `50343431632` and PR #939 / run `50343442335` are queued. Compile, CTest, packaging and artifact results are pending.

## 2026-12-19 — Stage 22 Windows results and energy-balance finding

- Windows Push #974 / run `50343431642`: Standalone/VST3 build passed, CTest **19/19**, ZIP artifact uploaded. Artifact ID `17248332295`, SHA-256 `47821940922e426ea8b6943d093150b9de2c883b743fa91804b986aa01f6dbba`.
- Windows PR #975 / run `50343442232` was cancelled during Configure when documentation-only changes advanced the PR head. It did not compile or run tests and produced no artifact.
- Replacement Windows PR #976 / run `50343691232`: Standalone/VST3 build passed, CTest **19/19**, ZIP and diagnostic Release uploaded. Actions artifact ID `17246499944`, SHA-256 `7658438728ab17c4e4fb12d14aaf2e865ad3a3923bfce7dc630672f896439e31`. Release [candidate-build-976](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-976); release asset SHA-256 `2d2d0514aba85da9572251a86601a605b867ac4c6a8097659b487cd07ffa75a2`.
- Documentation policy Push #938/#940 and PR #939/#941 passed.
- The new lossless case reported exactly zero loss. Damped 1x/2x/4x runs reported positive finite values for all five channels. 1x: string `0.00238715179 J`, bridge `1.51763763e-5 J`, board `0.000182151725 J`, contact `0.000712474226 J`, felt `0.00188273975 J`, balance residual `0.000183129633 J`. 2x residual `0.000183280109 J`; 4x residual `0.000183322597 J`.
- The balance residual does not reduce as the internal substep count increases. This is not a passing global energy-conservation test; the regression intentionally only validates loss-channel positivity/finiteness and records the residual without an invented acceptance tolerance. Investigate missing discrete work or non-conjugate force mapping before any conservation claim.
- The current coupled course/board path is still sample-level and not a common-substep monolithic solve. Physical/acoustic acceptance remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.
## 2026-12-19 — Stage 23: isolate the course-energy residual by trajectory phase

- Prior Stage 22 measurement: total residual `E_final - E_initial + D` was `1.83129633e-4`, `1.83280109e-4`, and `1.83322597e-4 J` at 1x/2x/4x. The slight increase shows it does not converge to zero with this trapezoidal loss estimate.
- Updated only `tests/physics/CoupledPianoCourseTests.cpp`: after a note strike, accumulate the existing five-channel dissipated work until the first no-force hammer separation sample; record energy at that point; then accumulate free-flight losses separately for 12,000 more output samples.
- Report contact sample count, maximum geometric hammer half-width at the no-force separation point, impact dissipated work and residual, free-flight dissipated work and residual, and their total at 1x/2x/4x.
- No pass/fail energy tolerance is added. All existing loss channel finite/nonnegative/positive checks remain. The new output is intended to localize the residual, not certify conservation.
- No production source, force law, energy function, FP64 math, material coefficient, mode count, integration step, solver threshold, or polyphony acceptance policy changed. Windows x64/MSVC validation pending. Listening approval remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.
## 2026-12-19 — Stage 23 Windows result and Stage 24 contact audit (validation pending)

- Stage 23 source/test commit `84a39a247abea5a67ad72f8bab4805ceb1657c31` passed Windows Push #978 / run `50347535731` and PR #979 / run `50347547473`: Standalone/VST3 build, CTest **19/19**, artifact upload. Push ZIP artifact `17248954154` SHA-256 `e3d104e9cb1639dc11c4d98e594e85b9b3600d73043e49bce90bc91caa470415`; PR ZIP artifact `17249592837` SHA-256 `7cc617ccedac5ab30611c8d792bb9411f43d6fd3aaf1644f361018774cade53d`.
- PR diagnostic Release [candidate-build-979](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-979) published; release asset SHA-256 `6d54c2b3b880f76fb63565fa60cb2ac6a3a46934c9badbe30a5eeadac460e048`. Documentation policy Push #944 / PR #945 passed.
- Phase split at 1x/2x/4x: impact residual `1.83372346e-4 / 1.83365278e-4 / 1.83356135e-4 J`; free-flight residual `-2.42715051e-7 / -8.51713003e-8 / -3.35389991e-8 J`. Contact lasted 172 output samples at each refinement; geometric contact half-width at the first no-force sample was approximately 2.4448 mm.
- Dominant residual is in impact/contact, not the post-separation damping interval. This identifies the next subsystem to inspect but does not yet prove which contact energy term is missing.
- Stage 24 adds signed diagnostics for finite-patch modal force mismatch, unilateral/clamped-force mismatch, and active felt-compression potential removed at contact separation. The terms remain separate from physical dissipation and are used to compare with impact residual.
- Stage 24 does not change the force law, stored-energy function, state transition, FP64 arithmetic, modes, substeps, or solver/work thresholds. Windows validation pending; global energy closure and acoustic approval remain open.
## 2026-12-19 — Stage 24 initial MSVC compile failure and source correction

- Windows Push #980 / run `50350760600` and PR #981 / run `50350771327` both configured successfully but failed at Standalone/VST3 compilation.
- MSVC C2365: the new public getter `lastSampleHammerContactEnergyAudit()` reused the same identifier as its private backing field. The private field is renamed `lastSampleHammerContactEnergyAuditSnapshot`; the getter name and API stay unchanged.
- MSVC C3493/C2327/C2065: the trapezoidal audit lambda read `stepSeconds` without capturing the owning object. Capture is corrected to `[this]`.
- CTest was skipped in both runs; no Windows artifacts or releases were produced by #980/#981. Documentation policy Push #946 / PR #947 passed, but those are not binary validation.
- The correction changes only identifier/capture errors. No force law, state transition, stored-energy expression, audit formula, precision, mode count, substep policy or test acceptance threshold was changed. Corrected Windows validation pending.
## 2026-12-19 — Stage 24 second Windows attempt: compile fixed, signed-potential assertion corrected

- Follow-up source commit `700848166fb1ed8d330df13f30671d061b301f9a` fixed the two initial compiler errors. Windows Push #982 / run `50351649522` and PR #983 / run `50351663500` both passed Configure and Standalone/VST3 compilation.
- CTest passed **18/19** in both runs; the sole failure was `gameand_coupled_piano_course_tests` reporting a missing/invalid course dissipation channel. The failure was caused by the new test requiring `feltPotentialRemovedAtForceSeparationJoules > 0.0`.
- The term is explicitly signed `U_before - U_after`; negative is physically meaningful as an increase in the stored-energy expression on clearing the active-compression branch. Treating it as non-negative dissipation was incorrect.
- Stage 24 test revision removes the positivity assertion, retains finite-value validation, and emits patch/clamp/potential audit values to stderr if any validity condition fails. No production source, physics, equation, or audit sign convention changed.
- #982 / #983 had CTest failures so artifact collection was skipped; no ZIP artifacts/releases exist. Corrected CTest verification is pending. Listening approval remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.
## 2026-12-19 — Stage 24 final Windows verification

- Corrected test commit [a9e42f54ff0943c2c4671e6a924494ca5e64d5d8](https://github.com/udjd2772/Gameand/commit/a9e42f54ff0943c2c4671e6a924494ca5e64d5d8) preserves the sign of the felt-potential branch change and checks finiteness only.
- Windows Push #984 / run `50353305936`: Configure, Standalone/VST3 build, CTest **19/19**, artifact upload all passed. ZIP artifact `17253350031`, SHA-256 `2200eea4cbcf1a28dc40d59d911b2ed1a1364e90e521fcec9d13acd3e07ab02b`.
- Windows PR #985 / run `50353314985`: Configure, Standalone/VST3 build, CTest **19/19**, artifact upload and diagnostic Release publication all passed. ZIP artifact `17251848381`, SHA-256 `e6190ef000dc046822efc3b6135e8053617342712132e4fc6eddf47e666bd455`; [candidate-build-985](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-985), release asset SHA-256 `57d260a1ab03e21d08dd358c91574fe6ec131777793c15defa5227e61226d04a`.
- Both runs produced the same contact audit values: impact residual `1.83372346e-4 / 1.83365278e-4 / 1.83356135e-4 J`; patch mismatch work `9.96082741e-7 / 9.96195422e-7 / 9.96223630e-7 J`; unilateral force mismatch work `3.63927055e-8 / 1.80177297e-8 / 8.98518482e-9 J`; signed felt potential removed `-1.82376233e-4 / -1.82355605e-4 / -1.82349787e-4 J`.
- Explained impact residual `1.83408709e-4 / 1.83369818e-4 / 1.83354996e-4 J`; unexplained impact residual `-3.63630553e-8 / -4.54023073e-9 / 1.13884658e-9 J`. The residual remainder decreases strongly with refinement.
- Free-flight residual remains `-2.42715051e-7 / -8.51713003e-8 / -3.35389991e-8 J`. This is a local course-contact energy audit; global course/board closure, measured modal/acoustic calibration and listening approval remain open.
- Stage 24 changes no force law, state update, stored-energy equation, FP64 state, coefficient, mode count, substep policy, solver threshold or six-/sixteen-note timing policy. Listening approval remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.

## 2026-12-19 — Stage 25: production 48-mode eigenbasis regression (Windows validation pending)

The coupled 2D orthotropic production board now has an explicit regression for the complete production numerical basis: 8x6 plate elements, 252 full DOFs, 140 free DOFs after the existing clamped-perimeter constraints, and all 48 requested modes. The test rebuilds the production sparse K/M operators and directly checks every `K phi = lambda M phi` residual, unit generalized mass norm and pairwise M-orthogonality. Limits are inherited from the existing eigenmode regression: relative residual < 2e-6, mass-norm error < 2e-7, and off-diagonal mass inner product < 2e-7. The material, provisional generic plate geometry, boundary conditions, modal count, solver settings, FP64 state and audio path are unchanged. Six-/sixteen-note performance timing remains excluded. Windows x64/MSVC validation is pending. The model remains provisional and **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


Stage 25 Windows run assignment: source SHA `61e45665413f1b03510a4163e12342a6c3069487`; Push candidate #987 / run `50497020115`; PR candidate #988 / run `50497023220`. At the record timestamp both Windows jobs were at Configure; compile, CTest and artifact outcomes pending. Documentation policy Push #954 and PR #955 passed. Final runner results must be appended without overwriting this pending history. The source change is regression-only and does not change the engine equations. **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


Stage 25 source-review correction: replace the over-escaped trailing character literal in the production-basis test summary with `std::endl` to avoid a multi-character constant and keep the CTest diagnostic well-formed. No physical or numerical behavior changes. The corrected source SHA requires a fresh Windows x64/MSVC run; earlier in-flight runs are superseded/cancelled as recorded in the candidate history.


## Stage 25 Windows result correction — production 48-mode eigenbasis regression failed

Final corrected Stage 25 source SHA: df0fb85fd76a4f5cd6f3ed12b119578c297e865c. Windows Push #990 / run [50497281710](https://github.com/udjd2772/Gameand/actions/runs/50497281710) and PR #991 / run [50497287008](https://github.com/udjd2772/Gameand/actions/runs/50497287008) passed Configure and Standalone/VST3 compilation, then failed CTest **18/19**. The sole failure was the production 48-mode generalized-eigenpair residual assertion. Unit mass normalization and pairwise mass orthogonality had passed. The actual maximum residual was not printed, so it is not quantified. Do not relax the 2e-6 limit until the per-mode residual and solver error bounds are measured. Both runs skipped artifacts and releases. Earlier #987–#989 runs were cancelled; see RELEASES.md.



## Stage 26 — complete stiff-string PDE and inharmonic eigenfrequency documentation

Added STRING_PDE_AND_INHARMONIC_EIGENFREQUENCIES.md with the full damped Euler-Bernoulli PDE, variable units, pinned and clamped boundary conditions, moving-bridge modal coordinates, exact pinned spectrum in both flexible-reference and actual-fundamental forms, B and cents definitions, tension inversion, optional geometric stretching, source references and code mapping. This is documentation/research traceability only; no runtime model, coefficient, solver tolerance, precision, mode count, test or audio path changed. Active CoupledPianoCourse and the separate ModalString implementation are explicitly distinguished. Stage 25 production eigenpair residual failure remains unresolved. Listening status: **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## Stage 27 — piano scaling and 88-key average inharmonicity reference data

Added PIANO_SCALING_AND_WILLEY_INHARMONICITY_DATA.md and the machine-readable 88-row data/anthony_willey_88_B_A0_C8.csv. The research note summarizes Engelbrecht, Mägi and Stulov (1999), DOI 10.3176/eng.1999.2.06, including Parlour mensure, tension-transition equations, core sizing and wound-string mass equations. It records that Table 1's sigma column is a relative string-stress ratio, not stiff-string inharmonicity B. It also preserves Anthony Willey's 88 values in A0–C8 order with MIDI mapping and the original caveat that the curve is idealized/averaged across multiple pianos, not a measurement of one named instrument. RESEARCH, RESEARCH_TRACEABILITY, INDEX and the earlier stiff-string PDE document now cross-reference the new data. Documentation/reference-data change only: no PianoScale.cpp values, processor coefficients, bending rigidity, tensions, modal frequencies, audio code or test behavior changed. No acoustic approval.
