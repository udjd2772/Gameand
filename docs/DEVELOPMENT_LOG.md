## 2026-12-20 — Stage 34: expose exact soundboard modal velocity state

- Stage 33 validation completed successfully on both Windows x64/MSVC triggers: Push #1011 and PR #1012. Standalone/VST3 builds passed and CTest reported 19/19 passed on each run.
- Actual JUCE processBlock MIDI A4 source-side course-bridge pitch measured 440.285 Hz (within the unchanged ±1% gate), with periodicity 0.993847. The radiated pressure periodicity estimate was 436.38 Hz and passed its separate measurable-periodicity threshold; it is an output diagnostic, not the source-pitch acceptance variable.
- Production 48-mode orthotropic eigenbasis: maximum relative residual 3.42941e-10, mass-normalization error 3.64153e-14, M-orthogonality error 3.02964e-15. Single-note discrete port-work relative residual was 4.78155e-16.
- Candidate release: [candidate-build-1012](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-1012), containing the Windows x64 ZIP. This does not imply listening approval.
- Stage 34 removes the displacement-history finite difference from soundboard kinematic velocity observations. The public point velocity now projects the exact propagated FP64 modal velocity state at the current sample boundary. The separately exposed interval-average force-conjugate velocity remains the quantity used for exact discrete work accounting.
- Added independent analytical endpoint-velocity checks for the two-port plate fixture and production 48-mode soundboard. Updated the engineering note to distinguish physical endpoint velocity from interval-average power-conjugate velocity.
- Removed stale references to the superseded 1,083-mode recurrence from the active soundboard validation comments. No old 1,083-mode soundboard model or comparison path was reintroduced.
- Stage 34 Windows build and all 19 CTests are pending. Listening approval remains **NOT APPROVED**.

## 2026-12-20 — Stage 33: exact ZOH state-space soundboard dynamics

- The Stage 32 Windows x64/MSVC build succeeded, but CTest finished 18/19: the actual JUCE MIDI render's A4 course-bridge pitch was 426.667 Hz, outside the unchanged ±1% target. The 48-mode production generalized eigenbasis and direct residual/normalization/orthogonality checks passed.
- Replaced the displacement-only per-mode recurrence with the exact FP64 zero-order-hold transition for the damped oscillator's displacement and velocity state under force held constant over one output sample.
- Rebuilt production midpoint-displacement and interval-average velocity port-compliance matrices from that same state transition. The velocity is force-conjugate: interval work is exactly the held force times the change in modal displacement.
- Replaced the former discrete recurrence invariant with physical mass-normalized modal energy, and calculate forced-interval dissipation as initial energy plus interval input work minus predicted next-state energy.
- Updated the A0-C8 tension helper to the exact sampled two-state transfer, including the prior-interval force numerator term, while preserving 48-mode board residues, eight-zone interpolation, physical contact spring, and original A4 acceptance gate.
- Added the exact ZOH dynamics note and updated the production soundboard state/energy test. No pitch offset, test relaxation, mode-count reduction, or performance timing gate was introduced.
- Windows verification is pending. This is a numerical model correction, not a listening approval or proof of a fully calibrated physical piano.

# Gameand — 통합 개발·연구·검증 일지

> 이 문서는 프로젝트의 설계 근거, 연구 참고자료, 구현 결정, 실패 사례, 수정 조치, 빌드 결과를 누적 보존하는 기본 기록이다. 새 작업을 진행할 때마다 이 문서와 관련 문서(`RESEARCH.md`, `ARCHITECTURE.md`, `STATUS.md`, `RELEASES.md`)를 함께 갱신한다.
>
> **절대 판정 원칙:** 최종본 완성 및 사용자 청취 승인 전까지 모든 빌드·개발 사례·테스트·중간 산출물은 예외 없이 실패다. Actions의 pass/success는 러너 내부의 기술적 상태 메타데이터일 뿐이며, 프로젝트 성공으로 기록하지 않는다. 컴파일·테스트·패키징·릴리즈는 사용자 가치나 성공 근거가 아니다.

## Stage 29 — Direct generalized eigen-solve for the production coupled plate (2026-12-20)

The 48-mode production plate test previously passed modal mass normalization and pairwise M-orthogonality but failed the direct assembled residual check for \(K\phi=\lambda M\phi\). The sparse solver applies \(M^{-1}K\) through a finite-tolerance preconditioned conjugate-gradient solve, then performs full M-inner-product reorthogonalization while retaining only the three-term tridiagonal Lanczos projection. With an inexact inner solve, the computed operator application is not exact and reorthogonalization may remove components not represented by the retained tridiagonal recurrence. Therefore the tridiagonal projected problem is not sufficient evidence that the returned vectors satisfy the original generalized eigen-equation.

For systems with at most 512 free degrees of freedom, the plate path now uses the existing dense FP64 generalized symmetric solver: Cholesky whitening of the positive-definite mass matrix followed by symmetric Jacobi diagonalization. The current production plate has 140 free DOFs, so the 48 requested low modes are obtained directly from the assembled \(K\) and \(M\) matrices. The returned vectors are mapped back to the same constrained full-mesh coordinates, and their residual diagnostics are recomputed against the original sparse operators. Larger systems retain the sparse iterative path.

CMake now links the dense solver into the plugin and every affected executable that instantiates the coupled soundboard. The production 48-mode regression test remains unchanged in its strict direct-residual, mass-normalization and orthogonality gates; no criterion is weakened. This commit does not change plate material parameters, mesh, boundary conditions, mode budget, string parameters, audio callback precision or output gain. Windows/MSVC build and CTest validation are pending. Numerical solver acceptance will not be treated as acoustic calibration or listening approval.

## Stage 32 — Exact sampled soundboard midpoint compliance in key tuning (2026-12-20)

Stage 31's continuous-frequency modal compliance correction did not meet the actual JUCE A4 source-side pitch gate: the measured course-bridge periodicity was 449.649 Hz. The production source audit shows why the continuous-time compliance was the wrong interface quantity. The soundboard is advanced by the recurrence \(q_{n+1}=a q_n-r^2q_{n-1}+bF_n\), and the course bridge force solve consumes the predicted next-sample midpoint displacement \((q_n+q_{n+1})/2\). A continuous mobility \(1/(\omega_n^2-\omega^2+i2\sigma\omega)\) is not the transfer used by that sampled interface.

The per-key tuning calculation now evaluates the exact discrete frequency response of that recurrence at each target note frequency. For each of the production 48 modes it uses the same decay, recurrence, forceScale and one-sample phase factor as the soundboard implementation, then applies the midpoint operator \((1+z)/2\). Modal residues are constructed using the exact production eight-zone interpolation at each key's bridge location. The resulting complex discrete midpoint compliance is condensed with the existing contact spring using \(K_c/(1+K_c C_m)\), retaining both amplitude and phase of the sampled board response.

This change does not tune a post-render pitch shifter, modify the 440 Hz acceptance requirement, relax any numerical residual threshold, or alter the audio-thread solver. Windows/MSVC validation and all 19 CTests are pending. The previous continuous-time compliance approximation is superseded; no intermediate pitch result is accepted as final calibration. Listening status remains NOT APPROVED.

## Stage 31 — Exact spring/plate Schur condensation for key tuning (2026-12-20)

A derivation review of Stage 30's soundboard-compliance correction found that subtracting \(K_c^2 C_b\) from the bridge stiffness is only a first-order expansion and is not the exact coupled spring/plate condensation. The contact spring energy is \(\frac12 K_c(x_b-\phi^T q_b)^2\). Consequently, the plate modal block includes the rank-one stiffness term \(K_c\phi\phi^T\), while the bridge/plate cross block is \(-K_c\phi\). Eliminating the plate coordinates with the Sherman–Morrison identity gives the exact frequency-domain interface stiffness \(K_c/(1+K_c C_b(\omega))\).

The key-tension preparation now calculates the damped complex modal compliance from the actual 48-mode plate, using the real production bridge-zone interpolation before squaring each modal residue. It then evaluates the real part of the exact condensed interface stiffness and uses that value in the coupled string-course/bridge Schur complement. This retains plate modal damping in the complex compliance and retains the same 4.8e5 N/m contact stiffness used by the runtime course. The old first-order Stage 30 term is superseded and must not be treated as an accepted result.

No modal eigenpair tolerance, 48-mode count, A4 pitch threshold, test criterion, sample-rate path, or audio output gain is changed. Windows/MSVC build and full CTest validation are pending. Numerical passage remains separate from physical calibration and listening approval.

## Stage 30 — Soundboard modal compliance in the per-key tension solve (2026-12-20)

Stage 29's direct FP64 generalized eigensolver produced a production 48-mode basis with maximum assembled relative residual 3.42941e-10, maximum modal mass-norm error 3.64e-14, and maximum mass-orthogonality error 3.03e-15. Windows built Standalone/VST3 successfully, but the full CTest run was 18/19 because the actual JUCE A4 course-bridge velocity was estimated at 445.264 Hz, outside the unchanged 1% target around 440 Hz. The soundboard-output periodicity was also reported independently; the failed assertion was specifically the source-side bridge pitch.

The source audit found that coupledCourseTension solves a Schur-complement condition for the coupled speaking strings and a local bridge oscillator, but omitted the bridge-contact spring and the production soundboard modal coordinates. The processor's real note path attaches each course bridge to the shared 48-mode plate through the existing 4.8e5 N/m spring. The note-tension preparation now prepares the production soundboard first and evaluates the plate's modal displacement compliance at the target note frequency and bridge location. It reproduces the audio path's eight-zone interpolation by interpolating each modal shape at adjacent port centres before squaring the modal residue. The real part of the damped modal compliance is condensed into the bridge dynamic stiffness through the existing contact spring. The same contact stiffness/damping constants are then used by the course itself, preventing the calibration solve and runtime model from silently using different interface stiffnesses.

No pitch threshold, 48-mode count, eigenpair tolerance, physical output gain, sample-rate conversion, or audio-thread workload is altered. The correction is a model-consistency change rather than an empirical frequency offset. Windows/MSVC validation is pending. A numerical pass is not acoustic calibration or listening approval.

## 1. 프로젝트 목표와 변경 불가 조건

- Windows x64용 독립 실행 앱 및 VST3 악기 플러그인.
- GitHub Actions의 Windows/MSVC 환경에서만 빌드·테스트·패키징을 승인한다. Linux 빌드는 승인 기준에서 제외한다.
- 녹음된 피아노 음원, 샘플 뱅크, SoundFont, 미리 녹음된 웨이브테이블 또는 임펄스 응답을 악기 음원으로 재생하지 않는다. 물리 상태를 계산해 소리를 생성한다.
- 목표는 GM 음색 일반 합성기가 아니라, 우선 실제 피아노의 현·해머·브리지·향판·공기 방사를 물리적으로 설명할 수 있는 피아노 모델이다.
- FM 합성, 인공 배음 추가, 단순 게인 증폭, 임의 EQ/리버브로 물리 모델의 결함을 가리지 않는다.
- 모든 빌드의 출처 커밋, Actions 결과, 테스트 범위, 산출물 링크, 청취 판정을 구분해서 기록한다.

## 2. 모델링 방향과 승인 게이트

### Gate A — 단일 현
현 길이, 장력, 선밀도, 굽힘강성, 주파수 의존 손실로부터 기본 주파수·배음·비조화성·감쇠를 계산한다. 저음/중음/고음 및 여러 샘플레이트·격자 간격에서 주파수 오차, 스펙트럼, 감쇠, 에너지, 수렴성을 검증한다.

### Gate B — 해머와 펠트
유한 폭의 접촉 분포, 비선형 압축, 점탄성 기억/히스테리시스, 해머 질량·속도·접촉 위치를 모델링한다. 접촉력, 접촉 시간, 운동량 및 에너지 교환을 검증한다.

### Gate C — 현-브리지 양방향 결합
현 끝의 속도/힘과 브리지의 주파수 의존 기계 임피던스/모빌리티를 양방향으로 연결한다. 결합이 에너지를 인위적으로 생성하지 않는지 확인한다.

### Gate D — 향판 및 방사
리브·브리지·직교이방성·공간별 모드형상과 감쇠를 반영한 향판 모델을 사용한다. 브리지 위치별 입력과 표면 속도, 주파수별 방사 효율을 통해 음압을 계산한다. 임의 모달 뱅크를 피아노 향판이라고 부르지 않는다.

### Gate E — 피아노 동작
키별 1/2/3현 코스, 디튜닝과 비트, 댐퍼, 서스테인/소스테누토/우나 코르다, 공명 및 현 간 결합을 추가한다.

### Gate F — 음질 승인
자동 수치·안정성·에너지·스펙트럼·감쇠·레지스터 밸런스·CPU 검증 후, 사람이 실제 청취해 피아노의 어택·배음·감쇠·음량이 설득력 있는지 확인한다. 이 게이트 전에는 listening release로 표시하지 않는다.

## 3. 연구 및 참고 문헌

상세 서지와 링크는 [RESEARCH.md](RESEARCH.md)에 누적한다. 아래는 현재 설계에서 직접 참고하는 핵심 자료와 적용 목적이다.

| 연구 | 핵심 내용 | 프로젝트 적용 |
|---|---|---|
| Chaigne & Askenfelt (1994), *Numerical simulations of piano strings I & II*, JASA 95 | 유한차분 현-해머 모델, 안정성, 측정 결과와 비교 | 단일 현 및 해머 검증의 기준 |
| Bensa et al. (2003), *The simulation of piano string vibration*, JASA 114 | 강성현, 분산, 주파수 의존 손실, FDTD/디지털 웨이브가이드 | 현 모델 선택 및 수치 분산 검토 |
| Boutillon (1988), *Model for piano hammers*, JASA 83 | 실험으로 정하는 비선형·히스테리시스 펠트 모델 | 해머 접촉 파라미터 피팅 |
| Stulov (1995), *Hysteretic model of the grand piano hammer felt*, JASA 97 | 펠트의 기억 의존 점탄성 | 단순 메모리리스 파워 스프링의 한계 보완 |
| Giordano & Winans (2000), JASA 107 | 해머 펠트 힘-압축 특성과 샹크 굽힘 | 해머 접촉 모델의 누락 물리 검토 |
| Chabassier, Chaigne & Joly (2014), *Time domain simulation of a piano. Part 1*, ESAIM M2AN 48 | 비선형 현·해머, 브리지, 직교이방성 Reissner–Mindlin 향판, 방사 | 전체 피아노 결합 구조의 기준 |
| Chabassier et al. (2016), *Part 2: Numerical Aspects* | 시간 이산화 및 에너지 안정성 | 결합 시스템의 수치 안정성 |
| Chaigne, Cotté & Viggiano (2013), JASA 133 | 향판 모드, 브리지 공간 필터링, 방사 지향성 | 단순 직사각형 판 모델의 한계 |
| Boutillon & Ege (2013), JSV | 향판 모빌리티 합성 및 방사 영역 | 축약 향판/방사 모델 설계 |
| Corradi et al. (2017), Applied Acoustics 125 | 제작 단계별 향판 모달 분석, 리브·브리지·잔류응력 | 향판 파라미터 근거 |
| Rigaud et al. (2013), JASA 133 | 피아노 비조화성과 튜닝 추정 | 키별 튜닝·스트레치 검증 |
| Lehtonen et al. (2007), JASA 122 | 서스테인 페달의 레지스터별 효과 | 댐퍼·페달 구현 |
| Miranda Valiente et al. (2024), J. Physics: Conf. Series 2909 | 우나 코르다의 현 선택과 공명 | 페달 동작 확장 |
| Castera & Chabassier (2024), Pianolib | 피아노 시뮬레이션 연구 소프트웨어 | 방정식/수치법 참고. 라이선스 확인 전 코드 복사 금지 |
| Simionato et al. (2024), Frontiers in Signal Processing | 물리 기반 차별가능 모델과 파라미터 추정 | 파라미터 보정 연구. 학습된 신호가 물리 코어를 대체하지 않음 |
| Xie (2024), arXiv:2409.03481 | 3D 탄성 부분계와 결합 모델 | 프리프린트 참고자료로만 취급 |

참고문헌의 존재는 현재 구현이 그 논문 수준이라는 뜻이 아니다. 논문에 제시된 모델과 Gameand의 실제 코드/파라미터를 매번 대조해야 한다.

## 4. 설계·구현·실패·수정 연혁

### 초기 프로토타입 및 첫 청취 실패 — 2026-12-15 이전/당일

초기 구현은 물리 모델의 완성도를 충분히 검증하지 않은 상태에서 현 진동과 출력 매핑을 연결했다. 첫 청취 빌드에서 사용자는 크고 거친 전자 노이즈이며 피아노 음색을 알아볼 수 없다고 판정했다. 이 결과로 해당 바이너리는 철회되었다.

사후 코드 감사에서 다음 결함이 기록되었다.

- 해머 힘이 한두 격자점에 집중되어 불연속/수치 아티팩트를 유발할 수 있었다. 문헌의 유한 폭 정규화 접촉 분포가 필요하다.
- 현 끝의 브리지 힘 대신 약 0.92L 위치의 횡속도 프록시를 출력하고 있었다. 고정단 근처의 속도 프록시는 브리지 전달력도, 향판 방사도 아니다.
- 해머는 단순 압축 파워 법칙과 한쪽 방향 감쇠에 가까웠고, 펠트 기억/히스테리시스와 측정 피팅이 없었다.
- 임의 tanh 출력 매핑이 물리 신호를 왜곡하거나 불안정성을 숨길 수 있었다.
- 기존 테스트는 유한/비영 출력과 단순 주기성 위주여서, 전자 노이즈도 통과할 수 있었다.

조치: Gate A~F로 재설계하고, 피아노 음질 승인 전에는 청취 릴리즈를 만들지 않는 정책을 확립했다.

### 물리 파라미터 및 해머 접촉 개선 — 2026-12-15

- 88키 Estonia-Minion 스케일 표를 기반으로 현 길이·장력·선밀도·강성 근사치를 점검했다.
- MIDI 목표 음높이에서 선밀도를 역산하는 접근은 물리 파라미터를 독립적으로 검증할 수 없으므로 폐기 대상으로 기록했다.
- 독립적인 강성현 분산식 계산에서 88개 키의 예측 기본 주파수는 유한·양수였다. 표의 주파수 열 대비 RMS 상대 오차 0.554%, 최대 절대 오차 1.318%(MIDI 103), A4 예측 442.94Hz 대 표기 440Hz, C8 예측 4229.90Hz 대 표기 4186Hz였다. 강철 코어 EI 근사와 표 반올림의 한계가 있으므로, 이 결과는 스케일 일관성 시험이지 실제 악기 음질 인증은 아니다.
- 활성 `StiffString` 접촉식을 signed rate-dependent 형태 `F = k(δ^p + α d(δ^p)/dt)`로 변경하고, 접촉 분리 시 인장력이 생기지 않도록 unilateral clamp를 적용했다. `alpha = 0.25 ms`는 Stulov의 연구에서 영감을 받은 임시값이며 특정 해머 측정치에 피팅된 값이 아니다.
- 임시 파라미터의 성공을 실제 펠트 모델 완성으로 과장하지 않도록 제한을 기록했다.

### 수동 현-브리지 결합 기초 — 2026-12-16

- 현 모달 좌표와 브리지 모달 좌표 사이에 공통 스프링/댐퍼 힘을 적용하고, 두 계에 크기가 같고 방향이 반대인 힘을 적용하는 `PassiveStringBridge` 기초 클래스를 추가했다.
- 저장 에너지에 두 모달 에너지와 결합 스프링 에너지를 포함했다.
- 무손실 조건에서 에너지 드리프트 제한, 비음수 손실 조건에서 에너지 소산, 유한 브리지 속도, 음의 감쇠 거부를 검사하는 테스트를 추가했다.
- 이 단계의 브리지 질량·주파수·결합 강성은 수치 테스트용 임시값이다. 실제 피아노 브리지 측정값이 아니며, 당시 활성 MIDI 오디오 출력에도 연결되지 않은 기초 구현이었다.

### 활성 MIDI 현-브리지-향판 연결 — 2026-12-16

- 각 활성 MIDI 현 코스가 브리지 모드를 소유하도록 확장했다.
- 오디오 샘플마다 현의 브리지 근처 변위/속도를 읽고, 현-브리지 상대 운동으로 스프링/댐퍼 결합력을 계산한다.
- 브리지 반작용을 FDTD 현 솔버에 되돌려 주고, 현이 브리지에 전달하는 힘을 공유 향판 모달 모델에 전달한다.
- 공유 향판은 출력 샘플당 한 번 렌더링하도록 구성했다.
- 단방향 독립 발진기를 믹스하던 것보다 실제 기계적 결합 구조에 가까워졌지만, 향판 모빌리티가 브리지/현으로 되돌아오는 전체 양방향 결합은 아직 구현되지 않았다.
- 브리지 모드 및 12개 직사각형 판 모드는 임시값이며, 향판은 리브/브리지/직교이방성/실측 모드형상/방사 효율을 반영한 모델이 아니다.

### 출력 경로와 방사 모델 감사 — 2026-12-16

- 브리지 모드 속도 자체를 오디오로 직접 내보내던 경로는 기계적 상태량을 음향 방사 신호처럼 취급한 구조 오류로 판정해 철회했다.
- 현→브리지→공유 향판 경로를 연결하고, 향판 출력에서 단순 far-field monopole 압력 근사를 시도했다.
- 단순 지지 직사각형 판의 12개 모드 중 현재 공간 적분에서 홀수-홀수 모드만 단극 방사에 기여한다. 이 구성에서는 (1,1), (3,1), (1,3) 등 3개 모드만 현재 출력에 기여해 음향적 빈약함의 잠재 요인이지만, 청취 실패의 단독 원인이라고 입증된 것은 아니다.
- 출력은 1m 기준 Pa를 의도한 축약 근사로 표현되지만, 판 파라미터·모드형상·방사 효율은 실측 보정되지 않았다. 따라서 실제 SPL 또는 피아노 음량으로 검증된 값이 아니다.
- 향판→브리지 모빌리티 피드백, 공간 분포가 있는 브리지, 실측 향판 모델, 방사 지향성은 여전히 누락되었다.

### 빌드 107 청취 실패 및 수정 기록 — 2026-12-15

- 사용자는 출력이 매우 작고 구형 FM 신스처럼 들린다고 판정했다.
- 소스 추적 결과 활성 경로는 FM 오실레이터가 아니라 `StiffString` FDTD 현 모델이었다. FM처럼 들린다는 평가는 음색이 인공적이라는 청취 인상이며, FM 엔진이 실행된 증거는 아니다.
- `renderVoiceMix()`의 현 속도 합에 적용되던 임의 `0.01`(-40 dB) 배율을 제거했다. 이는 임시 전기적 레벨 기준일 뿐 음향 보정이 아니며, 음량 성공을 의미하지 않는다.
- `ModalPiano.cpp`가 컴파일에는 포함되어도 당시 활성 프로세서 경로에서 사용되지 않는 사실을 확인하고 UI 설명을 바로잡았다.
- 결론: 빌드 107은 청취용으로 거부. 단순 게인 상승으로 대체하지 않고, 현의 스펙트럼/감쇠, 수동 브리지 모빌리티, 향판·방사 경로를 검증해야 한다.

## 5. 빌드·CI·릴리즈 판정 일지

| 빌드/Actions | 결과 | 테스트/산출물 | 청취 판정 및 주의 |
|---|---|---|---|
| 초기 alpha / run 49528779208 | 기록상 CI 실행 | RELEASES.md 참조 | **WITHDRAWN** — 크고 거친 전자 노이즈, 피아노 아님 |
| run 49534549086 (#48) | Windows 빌드 및 테스트 통과 | 엔지니어링 테스트 산출물 | listening release 승인 아님 |
| run 49543144055 | Windows CI 통과 | 모달 엔진 빌드 | **WITHDRAWN** — 사용자가 전자 노이즈 재발로 거부 |
| run 49546025733 | Windows configure/build/physics tests/artifact upload 통과 | 엔지니어링 산출물 | **WITHDRAWN** — CI 러너의 기술적 통과 보고은 음질 근거가 아님 |
| #137 / run 49593029480 | 테스트 5개 중 1개 실패 | 대칭 위치를 비교한 향판 공간 테스트 실패, 압력 바닥 테스트 통과 | 릴리즈 승인 안 됨 |
| #138 / run 49594285426 | 러너 기술 상태: Windows x64/MSVC 및 테스트 완료 보고. 프로젝트 판정: 실패 | ZIP 약 70.4MB, build-138 릴리즈 | **사용자 청취 실패** — 아주 작은 튕김/틱 소리만 들림. 청취용 철회 |
| #139 / run 49595531473 | 후속 푸시로 취소 | 정확한 A4 파라미터 테스트 변경 | 유효 CI 판정 없음 |
| #140 / run 49595538342 | 후속 푸시로 취소 | UI의 출력 설명 수정 | 유효 CI 판정 없음 |
| #141 / run 49595547468 | 후속 푸시로 취소 | 프로세서 주석 수정 | 사용자는 138과 같은 상태 및 간헐적 노이즈로 거부. 유효 CI 산출물 없음 |
| #142 / run 49597275235 | 러너 기술 상태: 빌드/테스트/산출물 생성 보고. 프로젝트 판정: 실패 | [build-142](https://github.com/udjd2772/Gameand/releases/tag/build-142), [ZIP](https://github.com/udjd2772/Gameand/releases/download/build-142/Gameand-142-Windows-x64.zip) | 138/141과 동일한 사운드 엔진이며 테스트 코드 중복 선언 수정 빌드. **청취용 추천 금지** |
| #143 / run 49599492684 | 러너 기술 상태: 빌드 및 CTest 완료 보고. 프로젝트 판정: 실패 | 해머 힘/브리지 힘/에너지/압력 RMS 진단 코드 추가 | 통과 테스트의 stdout이 CTest에서 숨겨져 수치 로그가 노출되지 않음. 음질 승인 아님 |
| #144 / run 49600878173 | 2026-12-16 기록 시점 진행 중 | Windows 워크플로에 테스트 후 A4 진단 실행 단계 추가. 당시 Configure 완료, Standalone/VST3 빌드 진행 중 | 완료 및 로그 수집 전까지 성공/실패 미확정. 진단 빌드이며 음질 승인 아님 |

### 빌드 번호 해석 규칙

Actions 실행 번호와 앱의 릴리즈 버전 번호는 서로 다를 수 있다. 각 행은 Actions run ID로 확인 가능한 사실만 적는다. 산출물 다운로드 가능 여부, release 게시 여부, 청취 결과는 서로 다른 열/상태로 관리한다. #138/#141의 청취 실패를 #142의 CI 통과로 덮어쓰지 않는다.

## 6. 알려진 문제와 미해결 원인

1. **작은 튕김/틱 소리 및 간헐 노이즈:** 사용자가 #138/#141에서 보고했다. 정확한 코드 원인은 아직 확정되지 않았다.
2. **해머 접촉 과도응답:** 최대 접촉력, 상한 클램프 발생 샘플 수, 접촉 시간, 서브스텝별 힘을 계측해야 한다. 오디오 샘플 단위 카운트와 내부 서브스텝 카운트를 혼동하지 않는다.
3. **결합 안정성:** 브리지는 오디오 샘플마다 한 번 업데이트되지만 현 FDTD는 한 샘플 안에서 여러 서브스텝을 실행할 수 있다. 반작용력을 서브스텝 사이에 유지하는 방식이 에너지 주입/노이즈를 유발하는지 수렴성과 에너지 시험으로 확인해야 한다. 아직 확정 원인은 아니다.
4. **테스트와 실제 MIDI 경로의 차이:** 현재 A4 통합 테스트는 실제 JUCE `GameandAudioProcessor::processBlock()`에 MIDI 버퍼를 넣어 렌더링하는 전체 플러그인 경로를 검증하지 않고, 물리 객체를 직접 구동하는 방식이다. 실제 MIDI 이벤트·버퍼 경계·오디오 채널 경로를 테스트하는 오프라인 플러그인 렌더가 필요하다.
5. **향판 모드 부족/방사 근사:** 12개 임시 직사각형 판 모드, 단극 방사 적분, 일부 모드만 출력 기여. 실측 향판 모빌리티와 표면 속도장으로 재설계해야 한다.
6. **미보정 브리지:** 현재 모달 질량/주파수/강성/손실은 특정 피아노 측정치에 피팅되지 않았다.
7. **피아노 동작 미완성:** 1/2/3현 코스, 키별 디튜닝, 댐퍼, 페달, 공명, 최대 폴리포니, 레지스터별 파라미터 및 실시간 CPU가 완전하지 않다.

원인을 확정하기 전에는 게인·EQ·FM·임의 공진기를 넣지 않는다. 재현 가능한 오프라인 렌더, 서브스텝 로그, 에너지 추적, 주파수/감쇠 분석을 먼저 추가한다.

## 7. 다음 작업 순서

1. #144 Windows Actions의 최종 상태를 확인하고 진단 로그에서 해머 최대 힘/클램프 횟수, 브리지 최대 힘/에너지, 출력 peak/RMS를 실제로 수집한다. 로그를 가져오지 못하면 누락 사실을 기록하고 수치를 추정하지 않는다.
2. 실제 `GameandAudioProcessor::processBlock()` 경로에 MIDI note-on/off 이벤트를 전달하는 오프라인 렌더 테스트를 추가한다. 채널별 peak/RMS, 비정상 값, 무음 구간, 버퍼 경계 연속성, MIDI 이벤트 타이밍을 검사한다.
3. 현-브리지 결합의 내부 서브스텝 처리와 에너지 수지를 검증한다. 결합 계수 및 샘플레이트 변화에 따른 수렴 테스트를 추가한다.
4. 해머 접촉력을 서브스텝별로 기록하고, 클램프/힘 폭주/에너지 증가가 없는지 검사한다. 실제 문헌/측정값 없이 임시 계수를 튜닝해 음질을 주장하지 않는다.
5. 향판은 임의 모드 수만 늘리지 않는다. 실측/문헌 모빌리티와 모드형상·감쇠·방사 데이터를 확보하고, 공간적으로 의미 있는 축약 모델을 설계한다.
6. 모든 새 변경은 Windows Actions를 통과해야 한다. 그 후 별도 청취 테스트가 통과하기 전까지 빌드는 engineering/diagnostic build로만 표시한다.

## 8. 기록 갱신 템플릿

각 작업을 마칠 때 아래 항목을 이 문서에 추가한다.

- 날짜/시간(UTC 및 한국 시간)
- 기준 커밋 및 변경 커밋
- 변경 파일과 변경 이유
- 근거가 된 논문/자료와 해당 모델의 적용 범위
- 수치 검증: 시험 조건, 측정값, 허용 기준, 통과/실패
- Windows Actions run ID, 각 단계 결과, artifact/release URL
- 실제 사용자 청취 결과(있는 경우)와 판정
- 발견된 시행착오, 폐기한 가설, 해결책 및 남은 불확실성
- 다음 단계와 완료 조건

## 9. 문서 구조

- `docs/DEVELOPMENT_LOG.md`: 본 통합 연혁 및 개발 의사결정 원장
- `docs/RESEARCH.md`: 논문·기술자료의 상세 서지, 링크, 연구 요약
- `docs/ARCHITECTURE.md`: 현재 코드 구조와 신호/에너지 흐름
- `docs/STATUS.md`: 현재 판정, 알려진 결함, 바로 다음 작업
- `RELEASES.md`: 모든 바이너리 릴리즈와 철회 기록
- `README.md`: 프로젝트 진입점, 최신 상태, 주요 문서 링크

이 문서는 지속적으로 추가 기록하는 누적 문서다. 이전의 실패·오류·가설을 지우지 않고, 새 증거가 생기면 정정 내역을 덧붙인다.


## 최종본 전 중간 성공 금지 — 사용자 지시 반영 (2026-12-16)

사용자 명시 지시에 따라 이 문서의 모든 빌드 및 사례 판정 기준을 통일한다.

- 최종본이 완성되고 실제 피아노 음질이 사용자에게 승인되기 전까지 **모든 빌드, 구현 시도, 실험, 테스트 사례, 릴리즈는 실패**다.
- Actions에서 job/test가 passed 또는 success로 표시되더라도 프로젝트 기록에는 성공으로 쓰지 않는다. 필요한 경우 “러너가 기술적으로 완료/통과를 보고함 — 프로젝트 판정 실패”라고만 기록한다.
- 중간 바이너리는 다운로드 가능해도 가치가 없는 진단용 실패 산출물이다. 사용자에게 청취용으로 권하지 않는다.
- 최종본 승인 전에는 “개선 성공”, “문제 해결 완료”, “작동 성공” 같은 표현을 쓰지 않는다. 변화가 관찰되면 “수정 시도”, “검증 대기”, “실패 지속”으로 기록한다.
- 과거 문서에 성공/통과라는 단어가 남아 있으면 러너 상태를 설명하는 범위로 한정하고, 반드시 프로젝트 실패 판정을 함께 명시한다.
- 최종 성공은 단 한 번, 최종 Windows 제품이 독립적인 물리·음향 검증과 사용자 청취 승인을 모두 만족했을 때만 기록한다.


## 실제 JUCE MIDI 프로세서 경로 시험 추가 — 2026-12-16

기준 커밋: `6c4b2563b3a8dab90c2bab21112b7d4eb0d5f5ff`.

기존 `MidiSoundboardIntegrationTests.cpp`는 파일명과 주석과 달리 `StiffString`, `PassiveStringBridge`, `Soundboard` 객체를 직접 구동했다. 실제 `GameandAudioProcessor::processBlock()`에 JUCE MIDI 버퍼를 전달하지 않았으므로, MIDI 이벤트 위치·프로세서 버스·오디오 블록 경계·실제 플러그인 출력 경로의 결함을 놓칠 수 있었다.

이번 수정 시도:
- `tests/processor/ProcessorRenderTests.cpp`를 추가해 실제 `GameandAudioProcessor`를 생성하고 48 kHz / 256-sample 블록으로 렌더링한다.
- 첫 블록의 sample 32에 A4 note-on, 이후 블록의 지정 sample에 note-off를 넣는다.
- note-on 이전의 정확한 무음, 좌우 채널 일치, NaN/Inf 부재, peak/RMS 및 인접 샘플 최대 변화량을 기록한다.
- 20 µPa peak를 진단 하한으로 둔다. 이는 음질 승인 기준이 아니라 현재 출력 경로가 사실상 무음인지 판별하는 최소 계측 조건이다.
- CMake에 새 실행 파일을 추가하고 JUCE 프로세서 타깃과 링크한다.

중요한 제한:
- 이 시험은 현재 출력이 물리적으로 정확한 피아노 음색인지 판정하지 않는다. 스펙트럼·감쇠·현/브리지 에너지·실측 음압 비교가 여전히 필요하다.
- 테스트가 컴파일되거나 수치 조건을 만족하더라도 프로젝트 판정은 실패다.
- 이 시험의 Windows Actions 실행 결과와 실제 수치는 아직 확보되지 않았다. 수치를 미리 추정하지 않는다.
- 이번 변경은 출력 경로 검증 공백을 메우기 위한 진단 시도이며, 중간 빌드/테스트/구현은 사용자 지시에 따라 실패로 분류한다.


## Bridge/string update-rate audit and new literature — 2026-12-16

A source-level inspection of the active audio path establishes the following:
- StiffString::renderOneSample() executes substeps internal updates, but accepts a single scalar bridge reaction force for the whole output sample.
- PluginProcessor::renderVoiceMix() calls PassiveStringBridge::reactionForce() once per output sample before the string substeps are advanced.
- Therefore, when StiffString::internalSubsteps() > 1, the bridge state is updated at the audio sample interval while the string state is updated at a smaller internal interval, and the bridge reaction is held constant across those substeps.
- This is a concrete time-integration mismatch in the current coupling. It is a plausible instability/noise contributor, not yet a proven cause. No claim about audible root cause is made without energy and convergence measurements.
- PassiveStringBridge uses provisional oscillator parameters, not a bridge-admittance fit from measured impulse response. Soundboard still uses provisional isotropic plate constants and a limited modal set.

New research was added to docs/RESEARCH.md:
- Miranda Valiente, Squicciarini & Thompson (2024), JASA 155: comparison of FE, five-mode, Kelvin–Voigt and rigid soundboard representations, including effects on string vibration and bridge force.
- Girard et al. (2026), Proc. Meetings on Acoustics 61: measured bridge-admittance impulse response, filter-diagonalization modal extraction, FDTD moving boundary and energy balance.
- Chaigne (2010): measured soundboard input admittance coupled bidirectionally to finite-difference strings.
- Chabassier & Joly (2010): energy-preserving time schemes for nonlinear piano-string wave systems.

Engineering consequence: do not merely increase the current mode count or adjust the bridge oscillator constants. First build a reproducible measured/derived bridge mobility model and a time integration that treats string and bridge at compatible substeps, with explicit energy accounting. Any proposed coupling change remains failed until numerical evidence and listening review are complete.


## 현-브리지 내부 서브스텝 동기화 수정 시도 — 2026-12-16

기준: 앞서 기록한 시간 간격 불일치 감사. A4(48 kHz, 129개 격자점, Estonia-Minion 표 파라미터)의 현재 CFL 계산은 최소 6개 내부 서브스텝을 요구한다. 계산된 안정성 항은 5 substeps에서 1.2892로 0.90 기준을 초과하고, 6 substeps에서 0.8953으로 기준 안에 들어온다. 따라서 종전 활성 경로는 현을 오디오 샘플당 6회, 브리지를 1회 갱신했다.

수정 시도:
- StiffString에 PassiveStringBridge 참조를 받는 renderOneSample 오버로드를 추가했다.
- 현의 각 내부 서브스텝마다 현재 브리지 픽업 변위/속도를 계산하고, 동일한 내부 dt로 브리지 반작용력을 계산하도록 변경했다.
- 브리지 상태도 각 현 서브스텝마다 같은 dt로 전진시킨다.
- 서브스텝별 현→브리지 힘을 평균해 공유 향판에 전달한다.
- 기존 고정 반작용력 API는 별도 테스트/호환을 위해 유지했다.
- 활성 PluginProcessor와 A4 진단 시험이 새 동기화 경로를 사용하도록 변경했다.

이 수정은 시간 간격 불일치를 줄이기 위한 **실패한 중간 구현 시도**다. 에너지 보존/수렴성은 아직 입증되지 않았으며, explicit staggered coupling 특성상 별도의 에너지 수지 검증이 필요하다. 실제 MIDI 프로세서 렌더 시험과 Windows Actions 수치가 아직 없다.

추가로 확인된 구조적 결함:
- StiffString 양 끝은 여전히 고정 변위 경계(next[0] = 0, next[N-1] = 0)다.
- 브리지 결합은 실제 현 끝 경계가 아니라 0.92L 내부 위치에 분포 힘으로 적용된다.
- 따라서 이번 변경은 시간 간격만 동기화했을 뿐, 움직이는 브리지 종단 경계/어드미턴스 경계조건을 구현하지 않았다. 실제 브리지 종단 결합으로 다시 설계해야 한다.


## Windows Actions 확인 — 2026-12-16 02:33 KST

- Run: https://github.com/udjd2772/Gameand/actions/runs/49603835618
- Head commit: 3bcdb1ea6968560a050f3894bba28dd61e3edec8
- 최신 확인 시점: Checkout 완료, Configure 진행 중. 빌드·CTest·실제 MIDI 프로세서 렌더·A4 출력 진단·산출물 단계는 아직 시작하지 않았다.
- 따라서 새 서브스텝 결합 코드와 실제 processBlock 테스트는 아직 Windows에서 컴파일/실행 검증되지 않았다.
- 프로젝트 판정: **FAILED / 검증 대기**. 러너의 최종 결과가 나오더라도 중간 빌드 성공으로 기록하지 않는다.


## Windows run 49603835618 — compile/link failure and correction — 2026-12-16

Run: https://github.com/udjd2772/Gameand/actions/runs/49603835618
Head: 3bcdb1ea6968560a050f3894bba28dd61e3edec8
Configure completed. The Standalone and VST3 plugin sources compiled and the plugin binaries were emitted in the runner workspace, but the overall build step failed while linking two standalone physics-test executables.

Exact linker defect:
- `StiffString.cpp` now calls the new three-argument `PassiveStringBridge::reactionForce(displacement, velocity, dt)`.
- `gameand_stiff_string_tests` and `gameand_piano_scale_tests` each compile `StiffString.cpp` but did not include `PassiveStringBridge.cpp`.
- MSVC reported LNK2019 unresolved external for that overload, followed by LNK1120. CTest, processor MIDI render test execution, A4 diagnostics and artifact/release steps were skipped.
- This run is **FAILED**. The fact that some plugin targets emitted intermediate binaries does not change the project failure classification; no artifact was uploaded or validated.

Correction committed in CMakeLists.txt: add `source/physics/PassiveStringBridge.cpp` to both dependent test targets. A new Windows run is pending for commit `f4ea75ceb9a1b359600fd51bf5927c8d2a10e2a2`.

Additional test-audit correction:
- The A4 string/bridge/soundboard test measured the average substep bridge force but passed the final substep force to the soundboard. It now passes `lastBridgeForceAverageNewtons()`, matching the production processor load path, and checks bridge stored energy remains finite at every sample.
- This correction is diagnostic only; it does not validate physical sound quality or energy conservation.


## Actual JUCE processor MIDI test and CI output capture — 2026-12-16

Source audit confirmed `tests/processor/ProcessorRenderTests.cpp` is present and registered in CMake as `gameand_processor_render_tests`, linked against the JUCE Gameand target. It instantiates `GameandAudioProcessor`, calls `prepareToPlay(48000, 256)`, schedules MIDI note-on at sample offset 32 and note-off at a later block, then calls the real `processBlock()` for each block. It checks pre-note silence, MIDI consumption, finite output, channel equality, and prints peak/RMS/maximum adjacent-sample delta. Its threshold is only a minimal 20 µPa diagnostic floor; it does not assess timbre or piano realism.

Workflow update: after CTest, Windows CI now directly executes both `gameand_midi_soundboard_integration_tests.exe` and `gameand_processor_render_tests.exe`, so their diagnostic stdout is visible even when CTest itself suppresses passing-test output.

Current Windows runs:
- 49605101341, commit `f4ea75ceb9a1b359600fd51bf5927c8d2a10e2a2`: in progress, Configure still running at last poll; no build or test result yet.
- 49605351842, commit `8bf02daa81d40d78835e21daa6812c18d1de859e`: pending; includes the direct processBlock diagnostic output step.
Both are failed/diagnostic attempts until the final product is accepted. No interim artifact is suitable for listening.


## Actions queue handoff — 2026-12-16 02:42 KST

- Run 49605101341 (CMake dependency correction commit) was cancelled at Configure when the newer workflow run took the Windows runner slot. It never reached compilation or tests; classify FAILED.
- Run 49605351842 (workflow adds direct processor-render metric output) is now active. Checkout completed; Configure is running. Build, CTest, A4 diagnostics and actual processBlock MIDI metrics are still pending.
- Do not infer a build or test result from the run being active.


## Windows test build 169 — run 49605351842 — 2026-12-16

- Commit: `8bf02daa81d40d78835e21daa6812c18d1de859e`.
- GitHub Actions runner reported Configure, Standalone/VST3 build, six CTest targets, direct A4 diagnostics, direct JUCE `processBlock()` MIDI render, artifact upload, and GitHub Release steps as technically completed.
- Runner test summary: 6/6 CTest targets reported passed. This is runner metadata only; **project verdict remains FAILED** and build 169 is not accepted for listening.
- A4 integration diagnostic: bridge-force peak 0.715946 N; string internal substeps 1; bridge-energy peak 7.97337e-05 J; hammer-force peak 29.8144 N; no samples hit the 5000 N clamp; provisional far-field pressure peak 0.0211509 Pa and RMS 0.00175845 Pa.
- Actual JUCE processor MIDI render: peak 0.0613265, RMS 0.00511013, maximum adjacent-sample delta 0.00527895, 48 kHz, MIDI note-on offset 32 samples, note-off at sample 35936. The test checks finiteness, pre-note silence, MIDI consumption, identical stereo channels and merely nonzero output above a 20 µPa floor. It does not test the spectral envelope, stable A4 pitch, decay shape, transient realism, or perceptual piano identity.
- **Important correction to the earlier substep assumption:** the actual A4 diagnostic reports one internal string substep, not six. The solver reduces the spatial node count until the CFL criterion is met; the previous 6-substep estimate assumed the full 129-node grid and was not representative of the selected runtime grid. The active runtime node count must be logged explicitly in the next diagnostic.
- Artifact: Actions artifact `Gameand-Windows-x64`, 70,420,785 bytes, SHA-256 `0141695c9e945ce157f8d755cfbc29ce59cd9eedbb6299da77628dda028938c3`, expires 2026-12-29. Release asset: [build-169](https://github.com/udjd2772/Gameand/releases/tag/build-169), file `Gameand-169-Windows-x64.zip`. It is a diagnostic artifact only and must not be presented as a usable piano instrument.
- Main unresolved structural defects remain: fixed string endpoints; bridge coupling is a distributed interior force near 0.92L rather than a moving bridge termination; explicit staggered coupling has no energy-balance/convergence proof; soundboard is a provisional 12-mode isotropic rectangular plate; only odd-odd modes contribute to the current monopole radiation integral; no measured bridge/soundboard mobility calibration.
- Next required work: replace the interior pickup-force approximation with a mathematically consistent moving-endpoint/bridge-admittance boundary and derive a discrete energy balance; add runtime spatial-node count and spectral/decay diagnostics; do not relax tests to treat nonzero pressure as timbre validation.

Run URL: https://github.com/udjd2772/Gameand/actions/runs/49605351842



## Runtime grid audit and moving-termination redesign — 2026-12-16

Source review of `StiffString::prepare()` confirmed that the solver searches candidate grid sizes from 129 down to 3 and selects the finest grid satisfying `lambdaSquared + 4*muSquared < 0.90`. Therefore, a statement that the production A4 path uses six substeps merely because a 129-node grid would need six was incorrect: the actual grid can be coarsened and use one substep. Run 49605351842 reported one substep, but did not print the selected node count. The A4 integration diagnostic was modified to print both `activeSpatialNodes()` and `internalSubsteps()`; this is an observability-only change, not a solver correction.

The source audit also confirms:
- Both string endpoints remain fixed displacement boundaries (`next[0] = next[N-1] = 0`).
- The bridge is coupled through a normalized distributed force footprint centered at 0.92L, not through a moving endpoint.
- The bridge state uses an explicit acceleration/velocity/displacement update; the string and bridge do not share a proven discrete energy identity.
- The bridge mode remains a provisional oscillator with no measured input-admittance fit.

Research review:
- Ege & Chaigne, “End conditions of piano strings” (2012), identifies bridge input admittance as the relevant termination description and validates it against string/beam measurements: https://arxiv.org/abs/1101.4511
- Chabassier, Chaigne & Joly (2014), Part 1, describes a moving bridge-side string condition coupled to the soundboard: https://www.numdam.org/articles/10.1051/m2an/2013136/
- Chabassier, Duruflé & Joly (2016), Part 2, treats time discretization and stability through energy methods: https://www.numdam.org/item/M2AN_2016__50_1_93_0/
- Chabassier & Joly (2010) develops energy-preserving schemes for the nonlinear vibrating piano string: https://doi.org/10.1016/j.cma.2010.04.013

Engineering decision: do not convert the existing 0.92L spring/damper into an endpoint by a superficial coordinate change. The next physical change must formulate the string's bridge-side boundary degree of freedom and bridge mobility together, derive the discrete work/energy exchange, and only then implement and test the coupled update. Until that formulation is derived, retain the current implementation only as a failed diagnostic baseline.

Project verdict for the node-count instrumentation: **FAILED / diagnostic-only / Windows Actions validation pending**. No acoustic claim is made.


## 2026-12-16 — soundboard mode basis and pitch-constrained scale pass

Development branch: `physics/pitch-calibrated-scale`, based on the soundboard redesign.

Changes prepared:
- Replaced the mismatch between half-integer clamped-frequency estimates and integer sine spatial shapes with a single clamped-clamped Euler–Bernoulli beam Ritz basis.
- Solved the clamped beam characteristic roots `cosh(β) cos(β) = 1` and used those same roots for both modal frequencies and spatial shapes.
- Replaced the fixed one-quarter-area modal mass with numerical integration of each peak-normalized mode shape.
- Reused the same spatial shape in bridge-zone forcing, soundboard mobility, and Rayleigh radiation.
- Added boundary displacement, boundary slope, and modal mobility regressions.
- Added a pitch-constrained effective tension calculation for the active FDTD string engine. The source scale tension remains preserved as provenance; the active model solves the tension required to reproduce each row's declared frequency under the stiff-string dispersion equation.
- Added all-88-note effective-tension checks and an A4 bridge-force periodicity test against 440 Hz.
- Corrected the prototype UI text to acknowledge the existing reduced-order soundboard/radiation path and its missing bridge feedback; corrected the microphone reference distance to 1.5 m.

Engineering limits:
- The clamped beam product remains a reduced Ritz approximation, not a measured piano soundboard eigenbasis.
- The current processor still uses provisional one-way bridge-to-soundboard loading; soundboard mobility feedback into the string/course is not yet solved.
- The scale tension is an effective pitch constraint, not a replacement claim for the published static tension.
- The A4 periodicity regression and Windows MSVC build must pass before this change is accepted. Passing them will not establish perceptual piano quality.

No release is approved by this entry. CI and acoustic validation remain separate gates.


## 2026-12-16 — processor-level A4 periodicity gate

Added an additional regression to `gameand_processor_render_tests`. It now retains the actual JUCE `processBlock()` output after MIDI note-on, estimates the A4 period from a steady-state window, and prints estimated pitch plus normalized periodicity. The test requires measurable periodicity and a pitch error below 1% from 440 Hz.

This test observes the complete active string → bridge → soundboard → radiation path rather than only a standalone string solver. It is intentionally a basic pitch gate, not a timbre/decay/acoustic-level acceptance test. Windows CI has not yet executed this change; do not lower its thresholds simply to obtain a passing build.


## Windows Actions run 49640781848 — build 171 compile failure and correction — 2026-12-16

- Branch: `physics/soundboard-modal-redesign`; PR #4 targets `main`.
- Head commit tested: `91f5f23a825c02ed91ccf976ad71b7814260cf1d`; GitHub's pull-request merge checkout was `8c03bf33b90f6455846afe33c9b5b273a8936aa0` (merged against main `59eae5a16fc22023a8f803077d4ccf17848c4607`).
- Windows x64 / MSVC configure completed. The Standalone/VST3 build failed while compiling `source/physics/ModalPiano.cpp`.
- Root compiler error: C2039, `std::vector` is not a member of `std` at line 363. The adaptive Rayleigh quadrature introduced four reusable `std::vector<double>` buffers but the translation unit did not include `<vector>`. The subsequent undeclared-identifier and initialization diagnostics were cascading errors from that missing standard header.
- Physics tests, direct MIDI/processor diagnostics, artifact collection and release publication were skipped. No binary was produced or published by this run. Project verdict: **FAILED**.
- Corrective source commit: `459c8059841171ce5177902c7530299008c24aa6`, adding the explicit `#include <vector>` to `ModalPiano.cpp`. This is a compile correction only; no physical model or acoustic quality claim follows from it.
- Required next evidence: a new Windows Actions run must compile all targets, execute every physics and processor regression, and report diagnostic metrics. Even if all runner steps pass, the resulting artifact remains a rejected diagnostic build until independent physical/acoustic checks and the user's listening approval.



### Active processor vs. isolated course prototype — source audit, 2026-12-16

- Audited `source/PluginProcessor.cpp` at branch head `d1b3d5bc0229063aa6e34e4bf591cf5a758a9abf`.
- **Important separation:** the production MIDI processor still instantiates `StiffString`, `PassiveStringBridge`, and `Soundboard`. It does not instantiate `CoupledPianoCourse`. Therefore the shared-hammer course model currently under test is an isolated mechanics prototype, not the active instrument engine and not the sound source in the Windows plugin binary.
- The production processor still uses a per-string bridge oscillator with provisional mass/frequency/coupling values, sends its force one-way into the soundboard, and omits soundboard mobility feedback into the string/bridge system. It also emits the reduced soundboard radiation proxy directly as the stereo output. These are explicit reasons not to infer piano-quality audio from the processor pitch test.
- `CoupledPianoCourse` does implement a shared hammer over 1/2/3 unison strings and a moving bridge generalized coordinate. Its current contact potential is a conservative power law, not yet a fitted hysteretic felt model. It returns bridge velocity but has no calibrated soundboard/radiation connection. Its role is a mechanics research branch only until independent energy, convergence, and spectral tests are convincing.
- Code review of the course equations: the bridge coordinate includes endpoint kinetic coupling to the sine-string modes and uses a Schur complement to solve the coupled acceleration; this is structurally closer to a moving-endpoint course than the withdrawn near-bridge force-spring approximation. It still requires independent derivation/unit checks of mass coupling signs, energy terms, contact energy transfer, and convergence before production integration.
- This audit changes the development gate: do not wire `CoupledPianoCourse` into the production processor until the course mechanics tests pass, the energy balance is independently verified, and the course output has a defensible bridge force/velocity interface for a coupled soundboard.

### Windows PR candidate build #227 — current observation

- Workflow run: https://github.com/udjd2772/Gameand/actions/runs/49643824250
- Branch/commit: `physics/soundboard-modal-redesign` / `d1b3d5bc0229063aa6e34e4bf591cf5a758a9abf`; PR #4.
- Last observed run state: Configure completed; `Build standalone and VST3` in progress; physics tests, coupled-course diagnostics, moving-bridge diagnostics, actual JUCE MIDI render diagnostics, artifact collection and versioned candidate release had not yet started.
- No build artifact or release from this run was verified at this observation. The run is **IN PROGRESS / NOT APPROVED**; no claim about acoustic quality is made.
- A separate older run #225 was also observed in progress on an earlier commit and is not evidence for the current head. Earlier superseded runs #223/#224/#226 were cancelled; run #222 failed MSVC compilation before the missing `<vector>` correction.

### CI workflow versioning policy implementation

- `.github/workflows/windows.yml` now uses a distinct `windows-validation-v2` concurrency group to avoid collisions with the earlier workflow group.
- Completed pull-request diagnostic builds are configured to publish a uniquely numbered prerelease tag `candidate-build-N`, with an explicit FAILED / NOT APPROVED label and no listening-quality claim. The release step runs only after the build, tests, diagnostics and artifact upload steps succeed.
- This automated prerelease is a traceable engineering artifact, not user acceptance. User listening approval remains a separate mandatory gate. The release policy must never turn runner success into product success.



### Windows candidate build #228 — completed runner diagnostics, 2026-12-16

- Run: https://github.com/udjd2772/Gameand/actions/runs/49644829742
- Branch/commit: physics/soundboard-modal-redesign / 330a0f93760286db3b0e7549b6b2c31128b7360c; PR #4.
- Windows 2022 / MSVC Standalone and VST3 compilation completed. All 8 CTest suites passed; direct coupled-course, moving-bridge, MIDI/soundboard integration and actual JUCE processor render diagnostic steps completed. This is runner status only and not product success or acoustic approval.
- Coupled-course mechanics: temporal error 1x 1.41749e-4, 2x 2.83538e-5; lossless energy range 3.58e-6; peak hammer force 23.52 N; peak bridge velocity 0.0691 m/s. Damped final energy 0.0152855 J from 0.016 J. The diagnostic labels the model failed pending soundboard/radiation and piano validation.
- Moving-bridge string: fundamental 442.783 Hz, 34 modes, 5 substeps; energy range 3.76e-6; peak hammer force 15.03 N; peak bridge velocity 0.0342 m/s; damped final energy 0.01591 J. This remains an isolated mechanics test.
- Active production A4 integration: bridge force peak 0.721653 N; 42 active spatial nodes; 1 internal string substep; bridge energy peak 8.14e-5 J; hammer force peak 29.69 N; zero force-clamp samples; provisional radiation pressure peak 0.036633 Pa and RMS 0.00279009 Pa at 1.5 m. These are uncalibrated model outputs, not SPL evidence.
- Actual JUCE A4 render: peak 0.110356, RMS 0.00836665, adjacent-sample maximum delta 0.00875314, estimated pitch 440.367 Hz, periodicity 0.884274, elapsed 356.539 ms for nominal 1 s (single-note realtime factor 0.356539). This confirms periodic A4 output in the harness only; it does not establish piano timbre, calibrated loudness, polyphonic headroom or listening approval.
- Versioned prerelease: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-228 ; asset Gameand-228-Windows-x64.zip, SHA-256 51150887db077feec06b5fc99be758a797aeaf596bfc8f4dfe1b48923766dd67. Engineering candidate only.
- The release metadata incorrectly used “FAILED” despite runner completion. The next workflow revision changes this to “ENGINEERING CANDIDATE — NOT APPROVED FOR LISTENING”; product verdict remains unchanged.
- Source audit found the A4 integration test computed effective tension before assigning physical steel-core EI, so its setup differed from production. Corrected order: assign EI = E*pi*d^4/64 first, then calculate pitch-constrained tension.
- Added a six-note real processBlock polyphony/performance gate: finite, non-clipping, non-silent output and render time below real time. First Windows result is pending.
- No source change has integrated CoupledPianoCourse into production. The engine still lacks two-way bridge/soundboard feedback, measured hammer hysteresis, calibrated modal shapes and acoustic reference matching. Candidate #228 is NOT APPROVED FOR LISTENING.


### Windows candidate #230 — six-note real-time gate and modal-drive optimization — 2026-12-16

- Actions run: https://github.com/udjd2772/Gameand/actions/runs/49646751279
- Source commit: `e6ba81e71165a01119b3701a309412598cd16e52`; branch `physics/soundboard-modal-redesign`; PR #4.
- Windows 2022 / MSVC Standalone and VST3 build completed. All 8 CTest suites passed. Direct mechanics and processor diagnostics completed; the PR candidate release and 71,046,978-byte ZIP were published at https://github.com/udjd2772/Gameand/releases/tag/candidate-build-230.
- Single-note JUCE A4 render: peak 0.110356, RMS 0.00836665, estimated pitch 440.367 Hz, periodicity 0.884274, 244.602 ms per nominal second (real-time factor 0.244602).
- Six-note JUCE render (MIDI notes 48, 55, 60, 64, 67, 72): peak 0.601709, RMS 0.0962997, 867.375 ms per nominal second (real-time factor 0.867375). It met the current hard gate (<1.0) but has little headroom and tests only one six-note chord for one nominal second. It does not establish sustained polyphonic reliability or piano timbre.
- A4 active integration: bridge-force peak 0.72194 N; 42 active string nodes; one internal substep; bridge energy peak 8.145e-5 J; provisional pressure peak 0.0366137 Pa and RMS 0.00277646 Pa at 1.5 m. These pressure values are uncalibrated model outputs, not SPL.
- The standalone shared-hammer course and moving-bridge mechanics diagnostics remain isolated prototypes. Production still uses `StiffString + PassiveStringBridge + Soundboard`; the soundboard does not feed mobility back into the bridge/string. Fixed string endpoints plus a near-bridge Gaussian force footprint remain in use. The board parameters and modal shapes are not fitted to a measured instrument.
- Candidate #230 release text explicitly says NOT APPROVED FOR LISTENING OR MUSICAL USE. This remains the product verdict.
- Follow-up code audit found the 1083-mode soundboard renderer performed eight zone multiplications per mode even when only one to three zones carried force. A bitmask-based active-zone iteration is now added in the next source commit: it preserves the same modal force sum while skipping zero-force zones. Windows re-benchmark and all regression tests are required before accepting the optimization.
- The six-note performance gate currently measures one short fixed chord; future acceptance must include sustained notes, repeated note-on/off, dense MIDI, all three string-course counts, and enough headroom for host/audio callback jitter.


## Windows candidates #232–#234 — reciprocal modal-port tests and render performance — 2026-12-16

- #232 was superseded/cancelled during Configure by the correction to the modal-port stored-energy accounting; no artifact was produced.
- #233 built successfully. Seven of eight CTest suites passed, including the new reciprocal bridge/soundboard modal-port regression. The full gate failed only at the six-note wall-clock performance assertion. Actual A4: 312.173 ms per nominal second (factor 0.312173); six-note chord: 1393.37 ms (factor 1.39337).
- #234 also built successfully; all seven physics suites passed, including reciprocal bridge/board lossless bounded-energy and positive-damping energy-removal tests. The processor-render suite again failed only on the six-note wall-clock gate. A4: 279.025 ms per nominal second (factor 0.279025); six-note chord: 1207.77 ms (factor 1.20777). Neither run published a candidate ZIP or release.
- The active-zone-index-list optimization improved #234 versus #233 by about 13.3% for the six-note wall time and 10.6% for A4, but the six-note measurement remained slower than real time. Runner wall-time varied; both host scheduling and the real per-sample compute cost must be considered.
- The next hot-path optimization precomputes each soundboard mode's force-to-displacement scale in Soundboard preparation. This removes a constant modal-mass division from every mode on every audio sample. The recurrence remains algebraically identical; Windows measurement is still pending.
- The reciprocal modal-port test uses six published board resonance frequencies/damping ratios, but synthetic modal masses and point residues. It remains an isolated mechanics prototype, not the production soundboard, and no acoustic realism is claimed.


## Windows candidate #236–#237 — modal optimization and string-solver profiling — 2026-12-16

- #236 compiled, and the seven physics suites passed, including the reciprocal bridge/soundboard modal-port test. The six-note processor render gate still failed: A4 264.826 ms per nominal second (factor 0.264826); six-note chord 1193.01 ms (factor 1.19301). No candidate release was published.
- #237 compiled, and the seven physics suites again passed. The two-way bridge/board modal-port lossless energy range was 3.58454072e-6; peak board-point velocity 0.0550538261 m/s; peak contact force 3.33299657 N. With measured-like modal damping and contact dashpot, energy fell from 0.016 J to 0.0157326542 J. Modal masses and point residues remain synthetic, so this validates the reciprocal coupling equations only.
- #237 actual JUCE A4: 245.496 ms per nominal second, estimated 440.367 Hz and periodicity 0.884274. Six-note chord: 1106.18 ms per nominal second (factor 1.10618). The zone-major modal matrix reduced the six-note time from #236's 1193.01 ms by about 7.3%, but still did not pass the real-time gate. No candidate release was published.
- Hot-path source audit found the dominant avoidable cost in StiffString: its implicit tridiagonal Thomas solve recomputed two divisions per interior node per internal substep, despite a constant matrix for each damping state. It also swapped three fixed std::array buffers element-by-element twice per substep. The next implementation precomputes separate sustain/release Thomas factors, reciprocal nodal mass, and interpolation taps, then rotates the three buffers by pointer. This preserves the discrete equation while removing divisions and bulk copies from the audio callback.


## Windows candidate #240 — implicit string solver optimization validation — 2026-12-16

- Windows standalone/VST3 build completed successfully. Seven of eight CTest suites passed, including all StiffString, modal piano, scale, bridge, coupled-course, moving-bridge and MIDI/soundboard integration tests. The only failing gate remained six-note processBlock wall time.
- Actual JUCE A4 render: peak 0.110356, RMS 0.00836665, pitch estimate 440.367 Hz, periodicity 0.884274, 222.981 ms per nominal second (factor 0.222981). Six-note chord peak 0.601709, RMS 0.0962997, 1023.38 ms per nominal second (factor 1.02338). No artifact or release was published.
- The precomputed Thomas factors, pointer-rotated state buffers and prepared interpolation taps reduced the six-note measurement from #237's 1106.18 ms to 1023.38 ms (about 7.5%); A4 improved from 245.496 ms to 222.981 ms (about 9.2%). It is still 2.3% above the hard real-time gate.
- Next optimization specializes the two clamped-boundary finite-difference stencils and fuses RHS generation with the forward Thomas substitution. This removes repeated ghost-sample bounds checks and a second interior-node traversal while preserving the same discrete boundary equations. The three-node limiting grid has a separate explicit branch.


## Windows candidate #241 — real-time six-note gate achieved; extend polyphony gate — 2026-12-16

- Windows 2022 / MSVC standalone and VST3 build passed; all 8 CTest suites passed. The PR diagnostic release and Windows x64 ZIP were published.
- Actual JUCE A4 processBlock: peak 0.110356, RMS 0.00836665, estimated pitch 440.367 Hz, periodicity 0.884274, 168.249 ms per nominal second (factor 0.168249).
- Six-note chord (MIDI 48,55,60,64,67,72): peak 0.601709, RMS 0.0962997, 675.443 ms per nominal second (factor 0.675443). This clears the real-time gate with 32.5% nominal headroom on this runner. It is a single short chord, not a sustained-polyphony guarantee.
- Release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-241 ; asset Gameand-241-Windows-x64.zip, 71,060,914 bytes, SHA-256 f77230c1d373a36996465381bf22b09e7140d34bd33a6e06394581667f6557b4. The release remains explicitly NOT APPROVED FOR LISTENING OR MUSICAL USE.
- The specialized clamped-boundary stencils and fused forward Thomas pass improved six-note wall time from #240's 1023.38 ms to #241's 675.443 ms. Runner variability remains; repeated benchmarks are required.
- Next acceptance step adds a 12-note chord stress gate across low/middle/high registers. A six-note pass alone is insufficient to claim useful piano polyphony.


## Windows candidate #242 — twelve-note test harness stack overflow — 2026-12-16

- The new 12-note performance gate exposed a test-harness fault before any render metrics: CTest process_render_tests terminated with a segmentation fault at startup. The production plugin build and the seven physics suites completed; the 12-note diagnostic did not execute, and no candidate artifact/release was published.
- Root cause identified by source inspection: the test function kept three large GameandAudioProcessor/voice-bank objects alive in one stack frame (single-note, six-note, twelve-note). This exhausted the Windows test-thread stack before the 12-note render. The test now reuses the six-note processor after releaseResources()/prepareToPlay() rather than constructing a third object. This changes only test harness lifetime, not production audio code.
- Candidate #243 must demonstrate the 12-note gate actually runs and report finite/non-clipping output plus real-time factor. If it fails performance, continue engine optimization rather than weakening the threshold.


## Windows candidate #243 — twelve-note gate and stack-safe harness — 2026-12-16

- Windows 2022 / MSVC standalone and VST3 build completed; all 8 CTest suites passed. The render test now reuses the six-note processor object for the 12-note stress test, avoiding Windows test-thread stack exhaustion from three simultaneous processor/voice-bank objects.
- Actual JUCE A4 processBlock: peak 0.110356, RMS 0.00836665, estimated pitch 440.367 Hz, periodicity 0.884274; render time 189.765 ms per nominal second (factor 0.189765). Six-note chord: peak 0.601709, RMS 0.0962997, 759.353 ms (factor 0.759353). Twelve-note chord: peak 0.240487, RMS 0.0433068, 585.037 ms (factor 0.585037).
- Release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-243 ; Windows ZIP Gameand-243-Windows-x64.zip, 71,061,070 bytes. This was a technical candidate only; not approved for listening.
- The 12-note gate is now an explicit hard real-time test. It uses a spread of notes across low, middle and high registers, verifies finite/non-clipping/non-silent output, and requires a real-time factor below 1.0.

## Windows candidate #244 — stiff-string hot-loop specialization — 2026-12-16

- Windows 2022 / MSVC standalone and VST3 build completed successfully. All 8/8 CTest suites passed, including string, modal board, piano scale, passive bridge, coupled course, moving bridge, MIDI/soundboard integration, and actual JUCE processor render tests.
- Actual JUCE A4 processBlock: peak 0.110356, RMS 0.00836665, max adjacent-sample delta 0.00875314, estimated pitch 440.367 Hz, periodicity 0.884274; 128.221 ms per nominal second (real-time factor 0.128221).
- Six-note chord (MIDI 48,55,60,64,67,72): peak 0.601709, RMS 0.0962997, 520.113 ms per nominal second (factor 0.520113). Twelve-note chord (MIDI 36,40,43,48,52,55,60,64,67,72,76,79): peak 0.240487, RMS 0.0433068, 383.825 ms per nominal second (factor 0.383825). Both meet the harness real-time gate on this Windows runner. These are short synthetic MIDI stress renders, not a sustained polyphony or audio-quality acceptance test.
- Compared with #243's recorded single-run timings, #244 was faster by about 32% for A4, 31% for six notes, and 34% for twelve notes. Runner timing varies; the change is a measured improvement in this run, not a universal guarantee.
- Production change: StiffString::advanceString now handles the three-node limiting case and the two clamped boundaries separately, leaving a branch-free stencil loop for interior nodes. It retains the same second-/fourth-difference equations and Thomas recurrence. For the default 2.5 hammer exponent, the hereditary compression powers use sqrt and multiplications instead of two general-purpose pow calls; other configured exponents retain the general formula.
- Candidate release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-244 ; asset Gameand-244-Windows-x64.zip, 71,064,121 bytes, SHA-256 45690f4c8f39d2bb8a89fa905df4d572e5ecb35494a563847f361be8b1244f80.
- Release title/body explicitly state NOT APPROVED FOR LISTENING OR MUSICAL USE. The model's soundboard/modal parameters remain provisional and uncalibrated; the production string-to-bridge-to-soundboard path still lacks soundboard mobility feedback. CI success is not evidence of realistic piano timbre or user listening approval.


## Candidate #246 — baffled-front-face radiation boundary correction — 2026-12-16

- Engineering correction: the previous Rayleigh radiation transfer added a second, delayed, antiphase rear-face source at an arbitrary 0.60 m depth with a 0.60 amplitude. That is not the correct boundary condition for the selected receiver, which is explicitly in the front half-space of a baffled soundboard. A rear-side source cannot be inserted as a universal negative copy in the front-side Rayleigh integral.
- The mode-to-microphone transfer now integrates only the front face using the baffled Rayleigh integral, with the existing spatially varying mode shape, exact source-to-receiver distance, outgoing-wave phase, air density and angular frequency. This is a physical boundary-condition correction, not a scalar output-gain increase. It does not claim to model rear-hemisphere radiation, case diffraction or room acoustics.
- Added a public diagnostic transfer accessor and an independent first-mode quadrature regression. The test reconstructs the front-face integral independently and compares its complex transfer to the prepared mode coefficient at 1e-9 relative tolerance; this specifically prevents reintroduction of arbitrary rear-face cancellation.
- Research basis: Chaigne, Cotté & Viggiano (2013), JASA 133, 2456–2466, DOI 10.1121/1.4794387, validate radiation predictions from measured/calculated soundboard velocity fields; Plath et al. (ISMA 2017) measure the soundboard radiation field with a microphone array and bridge-position excitation. See docs/SOUNDBOARD_MEASUREMENT_AUDIT.md.
- This change still uses the provisional clamped Ritz mode basis and an ideal baffled plate approximation. It is not a fitted grand-piano radiation model and must not be described as acoustically calibrated. Windows CTest and actual JUCE render/performance gates are pending.


## Candidate #246 Windows validation — regression-sign error — 2026-12-16

- MSVC compilation of Standalone/VST3 succeeded. The test phase completed with 7/8 suites passing; `gameand_modal_piano_tests` failed only in the new independent complex Rayleigh-transfer regression. The production implementation's outgoing-wave convention is `exp(-i k r)` multiplied by `+i ρ ω/(2π)`, so the expected real component is `+K·sin(kr)` and the imaginary component is `+K·cos(kr)`. The first test version incorrectly negated the real component. This is a test-oracle sign error, not a compiler error or a production numerical failure. All later diagnostics and artifact/release steps were skipped; no candidate was published.
- Corrected the independent test's real-component sign and updated the MIDI integration diagnostic label from the retired two-face model to the new baffled front-face model. Candidate #247 must now run the complete Windows test suite and processor diagnostics.


## Candidate #247 — corrected baffled Rayleigh regression; Windows diagnostic build — 2026-12-16

**Identity and immutable provenance**
- Candidate version/tag: `candidate-build-247`.
- GitHub Actions run number: **247**; run ID: `49677145339`.
- Workflow: Windows Build and Test; event: pull request.
- Branch: `physics/soundboard-modal-redesign`.
- Tested source commit: `3fdf3d785d87bcdd7ae093beb0dddd0d149ba5dc`.
- Actions: https://github.com/udjd2772/Gameand/actions/runs/49677145339
- Versioned diagnostic Release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-247
- Windows package: https://github.com/udjd2772/Gameand/releases/download/candidate-build-247/Gameand-247-Windows-x64.zip
- Package size 71,064,250 bytes; SHA-256 `d9e8b3960da4066d75395e1ec252d83f3b30885f26b11f39e59352d45e39a692`.
- Uploaded Actions artifact size 71,067,411 bytes; SHA-256 `bd53cd3679cade00fd4c70a8230c18753b149442625f190953c712ddd8a501f8`.

**Problem carried forward from #246**
- The source correction in #246 removed an arbitrary delayed, antiphase rear-face term from a front-half-space baffled Rayleigh radiation integral. The test added to independently verify the complex transfer failed because its expected real component used the wrong sign.
- With the production convention exp(-ikr) multiplied by +iρω/(2π), the expected real component is +K sin(kr), and the expected imaginary component is +K cos(kr). The test oracle had incorrectly used -K sin(kr). This was an independent-test sign error, not evidence that the source implementation itself failed to compile.
- #247 corrects the test oracle sign and updates the MIDI integration diagnostic label to the baffled-front-face model. The regression still compares the complex transfer to an independently evaluated quadrature at 1e-9 relative tolerance.

**Windows runner outcome**
- Windows 2022 / MSVC: configure succeeded; Standalone and VST3 compilation succeeded.
- CTest: **8/8 passed**, 0 failed; total test time 7.48 s.
- Coupled-course, moving-bridge, MIDI/soundboard and actual JUCE processor diagnostics all completed.
- Artifact collection, upload, and versioned candidate Release publication succeeded.
- This is a diagnostic build. The test programs explicitly print that some coupled mechanical and processor render checks remain failed/pending full piano validation. A CTest pass is not a physical/acoustic product acceptance.

**Recorded measurements**
- Stiff string: target f1 120.762 Hz; measured 120.603 Hz; periodicity 0.999785; peak velocity 1.10853; RMS 0.260664.
- Modal piano: f1 110 Hz; periodicity 0.999099; hammer contact 229 samples; maximum hammer compression 0.000771917 m; bridge peak 9.65375; soundboard peak 0.43296123662.
- Coupled-course convergence diagnostic: relative error at 1x 0.000141748994; at 2x 0.0000283537826. Lossless diagnostic energy range 3.57998005e-6; initial energy 0.016 J; peak hammer force 23.5229668 N; peak bridge velocity 0.0691012724 m/s. Damped diagnostic final energy 0.0152855208 J from 0.016 J.
- Synthetic two-way bridge/soundboard modal-port diagnostic: six modes, eight substeps, contact stiffness 4.8e6 N/m, energy range 3.58454072e-6, peak board velocity 0.0550538261 m/s, peak contact force 3.33299657 N; damped final energy 0.0157326542 J from 0.016 J. This is a mechanics fixture, not measured board data or proof of production coupling.
- Moving bridge diagnostic: f1 442.783 Hz; 34 modes; five substeps; initial energy 0.016 J; energy range 3.75775e-6; peak hammer force 15.0286 N; peak bridge velocity 0.0342323 m/s; damped final energy 0.01591 J.
- MIDI string → bridge → soundboard: bridge-force peak 0.72194 N; 42 active spatial string nodes; one internal string substep; bridge-energy peak 8.145e-05 J; hammer-force peak 29.6788 N; no force-clamp samples; pressure peak 0.0336644 Pa and RMS 0.00267748 Pa at 1.5 m; mean mobility 0.00103969 s/kg. Pressure is an uncalibrated model estimate from provisional board geometry and baffled-front-face modal radiation, not a measured SPL.
- Actual JUCE processBlock MIDI render at 48 kHz: peak 0.101517; RMS 0.00807025; maximum adjacent-sample delta 0.00829064; note-on offset 32 samples; note-off at 35,936 samples; estimated A4 440.367 Hz; periodicity 0.927252; render approximately 192 ms per simulated second (real-time factor approximately 0.192).
- Six-note processBlock render: peak 0.433325; RMS 0.0737745; approximately 749 ms per simulated second (factor 0.749).
- Twelve-note processBlock render: peak 0.17664; RMS 0.0311155; approximately 567 ms per simulated second (factor 0.567).
- The log contains both CTest output and separately printed diagnostic-executable output; small timing differences between repeated runs are expected. The values above are short synthetic tests, not sustained-performance guarantees.

**Interpretation and remaining defects**
- The build now passes its independent complex Rayleigh-transfer regression and all eight Windows test suites.
- The 1.5 m pressure estimate is not calibrated against a named grand piano, a reference microphone recording, sound-power measurement, or standardized SPL procedure. It must not be interpreted as evidence of adequate user-perceived loudness.
- The current 1,083-mode orthotropic/clamped Ritz soundboard remains a reduced approximation. It lacks measured mode shapes/residues for a named piano, full rib/bridge/crown/residual-stress representation, complete case/lid scattering, rear-hemisphere radiation, and room acoustics. The chosen clamped beam basis is a Ritz basis, not an exact solution of the full orthotropic plate.
- The standalone synthetic two-way modal-port fixture is not equivalent to a measured bridge admittance or a validated full coupled piano. Production coupling/radiation calibration remains incomplete.
- A4 pitch and short-render real-time factors are narrow diagnostics. They do not validate spectral envelope, attack, decay, unison beating, damper/pedal behavior, register balance, or convincing acoustic timbre.
- User listening acceptance has not been obtained for candidate #247. Therefore the candidate remains **FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE** despite successful CI.

**Next engineering actions**
1. Preserve the independent Rayleigh quadrature test and verify its convergence against finer quadrature, not only a duplicated same-grid implementation.
2. Compare the plate's low-order modal frequencies/damping/spatial shapes with the Suzuki (1986) measured Steinway Model L dataset while explicitly accounting for the different board/rim/brace boundary conditions.
3. Obtain a provenance-tracked measured bridge admittance and soundboard modal/radiation dataset; do not substitute arbitrary synthetic residues for measurements.
4. Validate pressure calibration and spectral/decay behavior across bass, middle, and treble registers with independent references.
5. Profile sustained 88-key/polyphonic workloads and verify audio-thread safety.
6. Keep all candidate builds rejected until physical evidence and user listening acceptance satisfy the release gates.

The cumulative source bibliography and measurement provenance remain in [RESEARCH.md](RESEARCH.md), [SOUNDBOARD_MEASUREMENT_AUDIT.md](SOUNDBOARD_MEASUREMENT_AUDIT.md), and [RESEARCH_AUDIT_2026-12-16.md](RESEARCH_AUDIT_2026-12-16.md). The mandatory recording/build policy is [RECORDING_AND_BUILD_POLICY.md](RECORDING_AND_BUILD_POLICY.md).


## Candidate #248–#252 — successive documentation commits cancelled PR builds — 2026-12-16

Five PR workflow runs were created as successive documentation commits were pushed. Each was cancelled by the next commit before build/test completion. No binary artifact or versioned release was produced by these runs. They must not be described as successful builds:

| Run | Run ID | Source commit | Commit purpose | Outcome |
|---|---:|---|---|---|
| #248 | 49678530672 | 3b48fe48ec75c582303e6858d7d3c89859329349 | Add mandatory research/development/build announcement policy | Cancelled |
| #249 | 49678589347 | fb74c8d39a42e80d8b66c6d78f30dad0a8df2fce | Record candidate #247 in RELEASES.md | Cancelled |
| #250 | 49678628679 | a1cda04ebb0cdf9e13e56ac132437fb9afcaec8c | Record candidate #247 research and full metrics | Cancelled |
| #251 | 49678650597 | b358f613930d98ccb1c0deca015e136d3e6be93e | Record candidate #247 verified result in STATUS.md | Cancelled |
| #252 | 49678681731 | 9af23cf244e5637d864a593ca277220400a6a6d6 | Publish candidate #247 README announcement and policy | Cancelled |

The successive cancellations were caused by committing documentation files one at a time while the PR workflow was running. Future documentation changes are batched into one commit to avoid wasting Windows runner time and to preserve one reproducible source SHA per candidate.

## Candidate #253 — README announcement correction / Windows rebuild — 2026-12-16

- Actions run #253 (run ID 49678695241), source commit 7f01147979424fae230e88b2b52dc7215bc73891, branch physics/soundboard-modal-redesign: https://github.com/udjd2772/Gameand/actions/runs/49678695241.
- The source commit changed README.md only; no production engine code changed relative to #247. Windows 2022 / MSVC Standalone/VST3 build passed and all 8/8 CTest suites passed (7.70 s). All four diagnostics, artifact upload and Release publication completed.
- Actual JUCE A4 processBlock: peak 0.101517, RMS 0.00807025, max adjacent-sample delta 0.00829064, estimated pitch 440.367 Hz, periodicity 0.927252; repeated render times 228.120 ms and 218.744 ms per simulated second (factors 0.228120 and 0.218744).
- Six-note chord: 734.299 ms and 732.146 ms per simulated second (factors 0.734299 and 0.732146). Twelve-note chord: 565.688 ms and 566.781 ms (factors 0.565688 and 0.566781). These are short diagnostics, not sustained-polyphony guarantees.
- MIDI-to-soundboard diagnostic: bridge-force peak 0.72194 N; pressure peak 0.0336644 Pa and RMS 0.00267748 Pa at 1.5 m; mean mobility 0.00103969 s/kg. Pressure is not calibrated SPL.
- Release: https://github.com/udjd2772/Gameand/releases/tag/candidate-build-253 ; ZIP Gameand-253-Windows-x64.zip, 71,064,252 bytes, SHA-256 68fffe7f696a17bda5ace85e7783ef609b442cd87ea541208792c60fe9aa9b1b.
- Actions artifact Gameand-Windows-x64, 71,067,470 bytes, SHA-256 bef9d0cedf82ead74b9d6cbfbb0616ef3203b1e438700a27514bcd27ad61142f, expires 2026-12-30.
- This is a documentation-only rebuild of the #247 engine, not an acoustic improvement. Candidate #253 remains FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE.


## Unbuilt production MIDI course integration — source revision 9472d9dc — 2026-12-16

This is a source-development record, **not a build record**. The production MIDI path was changed after candidate-build-253. Final code source SHA: `9472d9dc0233f07b8715110e5e199fc4bc26ece5`. Full technical audit and commit-by-commit provenance: [PRODUCTION_COURSE_INTEGRATION_AUDIT.md](PRODUCTION_COURSE_INTEGRATION_AUDIT.md).

- Replaced the production voice's three independent `StiffString` + three independent `PassiveStringBridge` objects with one `CoupledPianoCourse` per note. Each course has one hammer state, 1/2/3 modal strings and one course-level bridge coordinate.
- Expanded the production voice pool from 6 to 12. The existing JUCE processor test's 12-note case now occupies all 12 slots; sustained real-time headroom remains unverified.
- The course's net string-to-bridge force is exposed and applied to the single shared soundboard modal bank at the note's spatial key position. This remains one-way coupling. The board is not a global bridge network and does not feed mobility back into the course.
- Added rate-dependent nonlinear felt force using `alpha=0.00025 s` and a 5000 N contact clamp. This is a reduced rate-dependent approximation, not full felt-memory/hysteresis.
- MIDI note-off enables an 18/s modal damping proxy and a five-second voice-retirement timer. This is not a physical damper-contact or pedal model.
- Added regression definitions for nonzero bridge drive, note-off damping, felt dissipation and invalid negative relaxation. The conservative energy test explicitly disables felt relaxation so it remains a lossless reference.
- The source still uses provisional bridge mass/resonance/loss, zero unison detuning, core-only wound-string bending stiffness, and uncalibrated soundboard modal/radiation parameters.

**Validation:** no Actions run exists for source SHA `9472d9dc0233f07b8715110e5e199fc4bc26ece5` (neither push nor pull_request event). The new tests have not run on Windows. There is no candidate-build-254, no Windows binary, and no Release for this source revision. The latest compiled package remains candidate-build-253, which changed README only and did not contain this engine work. Do not label this source change compiled, tested, successful, or accepted.

A temporary validation mirror branch `ci/coupled-course-validation` and draft PR #6 were created at SHA `76c4ec20af435ece5e198ee69b95b61f86093001`; no Actions run was generated and PR #6 was closed to avoid a duplicate open PR. PR #4 remains the active development PR.

The user acceptance rule remains unchanged: **every build not explicitly accepted by listening is a failure**. Runner results are diagnostic metadata only.


## Retrospective engineering report — 2026-12-16 (source SHA bc66ed6)

The consolidated report [ENGINEERING_REPORT_2026-12-16.md](ENGINEERING_REPORT_2026-12-16.md) now records the development chronology, source architecture, research provenance, optimization sequence, failed/cancelled Windows runs, #271 measurements, and remaining physical/acoustic gates. This is a retrospective addition; earlier per-candidate entries are preserved unchanged.

### Windows Actions #271 — current diagnostic baseline

- Run: [49701838913](https://github.com/udjd2772/Gameand/actions/runs/49701838913); source SHA `bc66ed6e6726455dc8a7abf625a68c169c6cdd3e`; Windows 2022/MSVC.
- Configure and Standalone/VST3 build passed; CTest **8/8 passed**; all diagnostic and artifact-upload steps completed.
- Actual JUCE MIDI render (48 kHz): peak 0.204131, RMS 0.0481633, max adjacent delta 0.018845, A4 440.311 Hz, periodicity 0.998856; factor 0.224798.
- Six-note factor 0.612159; twelve-note factor **0.876374**. This is the first recorded current-source short-run 12-note measurement below the 1.0 gate after #264 (1.142) and #269 (1.073) failed. It is not a sustained-performance guarantee.
- MIDI-to-board diagnostic: bridge force peak 0.72194 N; pressure peak 0.0322735 Pa / RMS 0.0025969 Pa at 1.5 m; mean mobility 0.00103969 s/kg. Pressure is uncalibrated model output, not SPL.
- Artifact: [Gameand-Windows-x64, ID 16955173724](https://github.com/udjd2772/Gameand/actions/runs/49701838913/artifacts/16955173724), 71,077,901 bytes, 14-day retention. No versioned Release was published.
- #269 (run 49700045956, SHA `36ffa02`) failed the 12-note gate at 1.073; six-note factor 0.738. #264 (run 49697772857, SHA `28d6c28`) measured six-note 0.827 and twelve-note 1.142. Intermediate #270 was cancelled when the final coefficient-folding commit superseded it.

### Source changes through #271

The latest hot-loop optimization precomputes the complex Rayleigh radiation output scales during soundboard preparation and uses them directly in the per-sample 1,083-mode recurrence. It removes two multiplies per mode per sample without replacing the complex transfer with scalar gain. Commits: `c2eaee8` (add coefficients) and `bc66ed6` (fold factors into coefficients). Earlier commits `f82bfc9`, `28d6c28`, and `36ffa02` reduce scratch clearing, inactive hammer-contact work, and internal course substeps. The temporal-convergence and energy tests were retained.

### Classification

#271 is a Windows build/test pass and a diagnostic artifact, **not an acoustically accepted piano build**. The coupled-course diagnostics still explicitly state pending physical calibration; bridge and board parameters remain provisional; no user listening acceptance exists. Preserve the project's FAILED / NOT ACCEPTED classification until final physical validation and explicit user approval.


## Architecture and research traceability documentation — 2026-12-16

Added [ARCHITECTURE.md](ARCHITECTURE.md) as a source-level explanation of the active production signal path, host/audio-thread boundary, note lifecycle, shared-hammer course, stiff-string subsystem, scale data, 1,083-mode orthotropic board, Rayleigh radiation, research-only bridge prototypes, test coverage and missing physics. Added [RESEARCH_TRACEABILITY.md](RESEARCH_TRACEABILITY.md) to map published sources to design decisions, exact source/test surfaces, change rationale, observed evidence and limitations. These additions are retrospective and refer to the source baseline `bc66ed6`; they do not claim that the documentation commit changed audio behavior.


### 2026-12-16 — Move the coupled-course tension solve out of the MIDI callback

**Source change:** `source/PluginProcessor.cpp`, `source/PluginProcessor.h`.

**Observed engineering risk:** `noteOn()` previously called `coupledCourseTension()`. That routine performs a bounded 56-iteration bisection; each residual evaluation recomputes up to 32 string-mode compliance terms. This work ran synchronously in the audio-thread MIDI event path, creating avoidable note-on CPU spikes and timing risk. This is a real-time scheduling defect even when steady-state render benchmarks pass.

**Modification:** `prepareToPlay()` now computes and caches the 88 key-specific coupled-course tensions for the active sample rate. `noteOn()` reads the precomputed value by MIDI key instead of running the bisection. The physical model and tension equation are unchanged; only the execution phase moved from real-time event handling to preparation. Key-specific tension is recalculated whenever the host prepares the processor at a new sample rate.

**Expected result:** remove the iterative eigenfrequency solve from note-on and make event-time work more bounded. This does not remove the remaining course construction/preparation work from `noteOn()`, and no CPU improvement is claimed until the Windows Actions render/performance diagnostics are rerun.

**Verification status:** source committed; Windows build/test evidence for this exact source commit is pending. Acoustic result: not evaluated and not approved. All build candidates remain failed for project acceptance until listening approval.


### 2026-12-16 — Windows candidate #273: build and render diagnostics

**Source under test:** `5f384dd6b3fbcd1e238ef76095c62bebf6caecde` (the later documentation-only commit does not alter the tested binary). **Actions:** [run #273](https://github.com/udjd2772/Gameand/actions/runs/49704438603). **Result:** Windows 2022 / MSVC Standalone and VST3 compilation succeeded; all 8 CTest targets passed; coupled-course, moving-bridge, deterministic MIDI-to-soundboard, and actual JUCE processor render diagnostics completed; Windows artifact uploaded (artifact ID `16957545039`, 71,079,821 bytes; SHA-256 `4539a4599ba80fe1ab3d980b67698b6d5395b0a555dbc9a7a3fcd7684c3c7b86`). The run was a branch push, so the workflow's PR-release step was skipped; the artifact is available from the Actions run, not a published GitHub Release.

**Actual processor render measurements:** at 48 kHz, A4 estimate 440.311 Hz, periodicity 0.998856, peak 0.204131, RMS 0.0481633, maximum adjacent-sample delta 0.018845. Six-note render factor 0.611 (peak 0.375132, RMS 0.0799362); twelve-note render factor 0.905 (peak 0.426868, RMS 0.085297). The twelve-note gate passed (<1.0) but has only about 9.5% measured timing margin in this run. Compared with run #271 (0.876), this is not an observed speed improvement; timing variation and the new change's impact cannot be isolated from one run. Do not claim a performance gain.

**Physical/model diagnostics:** the MIDI-to-soundboard integration reported bridge-force peak 0.72194 N, bridge energy peak 8.145e-05 J, hammer-force peak 29.6788 N, zero hammer-force clamp samples, and provisional baffled-front Rayleigh pressure at 1.5 m of 0.0322735 Pa peak / 0.0025969 Pa RMS. These pressure values use provisional board geometry and are not calibrated SPL. Course and moving-bridge diagnostic output explicitly labels full piano validation as pending. CTest passing means the programmed assertions passed; it does not establish an acoustically convincing piano. **Listening status: not approved / not evaluated.**

**Next source change (not part of #273):** commit `6c82dce9967bf727f32e845d5e663589a0cecd8f` prebuilds and validates all 88 per-key `CoupledPianoCourse` states during `prepareToPlay()`, stores them in a heap-owned cache, and copies the selected prepared state into a voice at MIDI note-on. This moves the remaining expensive modal setup/validation loops out of the real-time event callback. This change has not yet been built or tested; its new Windows Actions run is the required gate.


### 2026-12-16 — Windows candidate #275 and top-register regression gate

**Source:** `6c82dce9967bf727f32e845d5e663589a0cecd8f`. **Actions:** [#275](https://github.com/udjd2772/Gameand/actions/runs/49705369389). **Result:** Windows 2022 / MSVC Standalone + VST3 build succeeded; CTest 8/8 passed; coupled-course, moving-bridge, MIDI-to-board and actual JUCE processor diagnostics passed; artifact upload succeeded (ID `16957108252`, 71,087,799 bytes, SHA-256 `89dbda7eb8e2d6ff0c04c187f7ea66e62c10e3bff70130d557952994f1ca5bae`). PR release publication was skipped because the event was a branch push.

**Real-time change validated:** all 88 per-key coupled-course configurations are prepared in `prepareToPlay()`; `noteOn()` copies the prepared course state and strikes it. The processor no longer constructs modal coefficients, chooses integration substeps, or performs the 56-step tension solve during MIDI note-on. This change compiled and passed the existing suite.

**Actual render metrics:** A4 440.311 Hz, periodicity 0.998856, peak 0.204131, RMS 0.0481633. Explicit six-note factor 0.605327 and twelve-note factor 0.865826. Against #273's explicit twelve-note factor 0.905382, this is about 4.4% less render time per simulated second in this run. It is a measurable improvement on this harness, not a guarantee across hosts or a proof of acoustic quality. The 12-note test remains close enough to real time that further optimization is still required. Pressure estimate remains 0.0322735 Pa peak / 0.0025969 Pa RMS at 1.5 m with provisional geometry; not calibrated SPL. Listening acceptance remains outstanding.

**Next regression:** commit `6a27ffc8db7eafcbd5d1e67656f0af38b62d6833` adds actual processor-output checks for MIDI notes 105–108. This was added after #275 and is being validated by Actions #276. The high-register test is intended to detect silently rejected top keys; no result is claimed before the run completes.

## 2026-12-16 — High-register preparation and measured hammer-velocity input

- Source change `f239802809339622fed2773001f330bc754b482e`: `CoupledPianoCourse::prepare()` now accepts a string bank with any positive retained mode count. The prior minimum of four modes incorrectly rejected physically valid top-register strings when the 0.30 × sample-rate anti-alias cutoff retained only three partials. The cutoff itself was not raised; no extra aliased partials were admitted.
- Source change `1d9487a13c0b6821ff699e28ebe0c7fee1296f05`: processor render fixtures moved to heap ownership to avoid constructing the large processor/voice bank on the Windows test thread stack.
- Source change `911a929254bbff4f121ddd29c28d12c0054a10ae`: corrected the remaining pointer accesses in the twelve-note test after converting its processor fixture to `std::unique_ptr`.
- Actions #276 (`49706394428`, source `6a27ffc8db7eafcbd5d1e67656f0af38b62d6833`) built Standalone/VST3 successfully and passed physics tests 1–7, but the actual processor render test terminated with a Windows segmentation fault before its diagnostics. It is a failed candidate, not a usable build. The heap-fixture correction is being validated by the subsequent Windows run.
- Research review identified that production note-on used the arbitrary affine hammer-speed mapping `0.55 + 4.0 × normalizedVelocity`. New research entries 13–16 in `RESEARCH.md` document the measured Disklavier calibration of Goebl & Bresin (2001), Bensa et al. (2003), Palmer & Brown (1991), and the 2013 high-speed hammer/string study.
- New `PianoDynamics` component implements the inverse of the instrument-specific measured fit `MIDI = 57.96 + 71.3 log10(v_h)`, bounded to the model's 0.15–7.0 m/s input domain. MIDI velocity 0 produces no strike; MIDI 1 is approximately 0.17 m/s; MIDI 80 is approximately 2.02 m/s; the high end is capped at 7.0 m/s. This is a provisional measured-instrument profile, not a universal MIDI standard.
- The calibrated hammer speed is now used as the initial hammer velocity in the production course model. The nonlinear felt/contact model then generates velocity-dependent compression and spectral excitation; no output gain or post-render loudness multiplier was added.
- New scale/dynamics tests assert zero-velocity behavior, soft and mezzo-forte anchors, bounded maximum speed, and monotonicity across all 127 MIDI velocities.
- Source commits: `b6d21658782796562f84ba8365f5e70e71321a15`, `841aada91cecaac71a87147d16134c942802a619`, `bf108f130af7cbb66ce33cc3dc90c649fde162e0`, `1ea7d53b0b044705b39d7d57068fac1c6cb3fffd`, `a195b147a79e2de689a245ef0db94c1039f29446`, `2cf3414434a681267f4ca590f8d79411572f57c9`, and `757351769231bd7f67d6d382bcd2112057c4a304`.
- Validation state: the newest source requires a fresh Windows build and all CTest suites. No acoustic acceptance is claimed; no build is approved until the user listens.

## 2026-12-16 — Measured key-dependent string loss law

- Research inspection of Bensa et al. (2003), JASA 114(2), Table I and Eqs. 36–37, identified empirical fits `b1 = 4.4e-3 f0 - 4e-2` s^-1 and `b2 = 1.0e-6 f0 + 1.0e-5` m^2/s. Their Table I C2/C4/C7 values independently validate these fits.
- The production engine previously used the same `sigma0=1.2 s^-1` and `sigma1=2e-5 m^2/s` for every piano key. This contradicted the measured register dependence: the cited fit predicts approximately (0.25, 7.54e-5) at C2, (1.11, 2.72e-4) at C4, and (9.17, 2.10e-3) at C7.
- New `PianoStringLoss` class implements the empirical key-dependent coefficients from the scale fundamental. Production `CoupledPianoCourse` already computes modal loss as `sigma(k)=sigma0+sigma1*k^2` and `c_n=2*m_n*sigma(k_n)`, so this change replaces the uncalibrated per-key constants without changing the modal damping equation.
- New scale tests compare C2/C4/C7 against Bensa Table I and check finite, nonnegative, nondecreasing coefficients across all 88 keys.
- Source commits: `cea0f30d5a37c65280180f52ec7f98c14b36d42c`, `db191f2101b03bd1c989846ea0f8b1145ef46c50`, `b41e9efae34df7579716fbc0eba66bd9044f1e3b`, `22995e90d275c923cd7f808df42a632b9e01abd1`, and `738710a5b56fcacf083ea032a9c56029755a9fca`.
- This is a measured fit transferred from one grand piano and is not universal. Wound-string construction and spatially varying bridge/soundboard impedance remain unresolved. No timbre acceptance is claimed.
- Windows Actions for the final source SHA `738710a5b56fcacf083ea032a9c56029755a9fca` is queued; build and tests remain pending.

## 2026-12-16 — Hereditary hammer-felt model implemented

- Added PianoHammerFeltCalibration with Stulov (1995) medium-hammer epsilon/tau anchors at A0, A3 and A6. Interpolation is clamped to the measured anchor span; the top octave uses the A6 endpoint rather than extrapolating.
- Replaced the production compression-rate/dashpot proxy with a per-string exponential memory state. The state update uses the exact first-order-hold solution over each internal substep, preserving stability when tau is shorter than the integration interval.
- Applied calibrated epsilon/tau per MIDI key during prepareToPlay; existing felt force scale and exponent are unchanged pending independent calibration.
- Added anchor/interpolation tests and a course-level regression for hereditary energy dissipation and nonnegative contact force.
- Rationale: the prior term tau*d(u^p)/dt is only a local rate approximation and cannot reproduce Stulov's exponential history kernel. The state-space realization explicitly retains recent compression history.
- Limitation: the free-energy expression is for the unclipped constitutive law. Production unilateral clipping/separation can change energy accounting; numerical tests are necessary but do not establish an instrument fit.
- Source changes: PianoHammerFeltCalibration.{h,cpp}, CoupledPianoCourse.{h,cpp}, PluginProcessor.cpp, CMakeLists.txt, and two physics test files. Windows Actions #300 / run 49713812859 is in progress; do not treat it as successful until final result is checked.

- Verification correction: Actions #300 was superseded/cancelled after a final source-call signature correction; Actions #302 (49714148490), source SHA 86dbf52294b96d37cc6582ee49a6602a9380db0c, is the authoritative Windows validation attempt.

## 2026-12-16 — Stulov dimensional correction

A second pass through the original paper established that the felt force scale is not unusable: Stulov defines y=U/d, with d the string diameter, and provides A0/A3/A6 d, F0 and p values in Tables I–II. Earlier notes correctly warned against applying F0 directly to metre compression but were too restrictive in implying it could not be transferred at all. The present source still applies only epsilon/tau0; F0/p/d normalization is now the next planned physics implementation. This must be tested against published contact force/time cases before it is considered calibrated.

## 2026-12-16 — Hereditary felt model validation and force-scale correction

- Actions #302 (49714148490), source SHA 86dbf52294b96d37cc6582ee49a6602a9380db0c: Windows Standalone/VST3 compilation succeeded; CTest 7/8. The only failure was the twelve-note actual JUCE render real-time gate: 1.17174x, while six notes measured 0.793545x. A4 peak 0.0380337, RMS 0.00696107, periodicity 0.98306. No artifact was uploaded because the workflow gates artifact collection on all tests passing.
- The A4 amplitude/periodicity regression showed that applying Stulov epsilon/tau to the old unnormalized 2e8 N/m^p force coefficient was physically inconsistent and too weak. This was not treated as a successful model.
- Re-read Stulov (1995): y=U/d, with d in Table I and F0/p in Table II. Implemented key-dependent F0 (kN converted to N), compression diameter d, exponent p, epsilon and tau0; log interpolation is used for positive scale parameters and linear interpolation for p/epsilon. Total hammer force is distributed across the active course strings.
- Optimized the exact hereditary solver by precomputing exponential update coefficients and computing felt compression power once per state. This is a computational refinement of the same physical law, not a gain increase.
- Current source SHA fe518732f090936443d81d24bd46e3745376e6bc; Windows Actions #314 / run 49715538807 is in progress. Do not claim success until all eight tests and actual processor diagnostics complete.

- Verification correction: Actions #314 failed while compiling PianoScaleTests.cpp due two malformed newline literals introduced during test editing. The production code's compile status must still be rechecked in the retry. Corrected in commit 9ee4d67decbd72ab083d9a030387ee1c22863a62; Windows run #315 (49716244353) is pending.

## 2026-12-16 — Windows candidate #315: dimensional felt model passes

- Source SHA: 9ee4d67decbd72ab083d9a030387ee1c22863a62.
- Actions #315 / run 49716244353: Windows x64/MSVC Standalone and VST3 build passed; CTest 8/8 passed; all physics diagnostics and actual JUCE processor MIDI rendering passed; Windows artifact uploaded.
- A4: estimated 440.414 Hz, periodicity 0.996829, peak 0.326358, RMS 0.0585484.
- Six-note realtime factor 0.489872; twelve-note factor 0.727274. The 12-note test completes below real time in this runner.
- Top register MIDI 105–108 peaks: 0.0417339, 0.0396123, 0.0375583, 0.0406805.
- Artifact Gameand-Windows-x64, ID 16961527303, 71,394,786 bytes, SHA-256 294125000f0fe6e987593461e1ffc1f513a15fc8d1318b8e77354dce4e01dd85.
- The normalized Stulov F0/d/p transfer restored the amplitude lost in the epsilon/tau-only candidate. This is a successful CI candidate, not an acoustically approved piano; actual listening and instrument calibration remain outstanding.

## 2026-12-16 — Per-string unison detuning added

- Added PianoUnisonTuning with a smoothed literature-derived spread profile: 1 cent through MIDI 50, 2 cents at F6/MIDI 89, and 5 cents at C8/MIDI 108.
- Three-string courses use symmetric offsets [-spread/2, 0, +spread/2]; two-string courses use [-spread/2,+spread/2]; one-string bass courses remain undetuned.
- The frequency ratios preserve the geometric mean, so the scale's central pitch is unchanged.
- Replaced the production hard-coded detuningRatio=1.0 in PluginProcessor with the per-note/per-string profile.
- Added tests for monotonic spread, bounds, symmetric offsets and geometric-mean pitch invariance.
- Research: Kirk 1959 preferred 1-2 cent maximum deviations; a Hamburg dissertation reports 1-2 cents through F6 and up to 5 cents in high treble. This is an envelope, not measured target-piano data. Bridge anisotropy can produce false beats (Capleton 2004), so the next physical step is shared bridge coupling/feedback and measured per-string tuning.
- Current Windows validation: run #320 (49717274532), source SHA aa95683e5011e6426bdfac0b9b87e3b73961f946, pending.

## 2026-12-16 — Unison detuning candidate #320 passes Windows validation

- Source SHA aa95683e5011e6426bdfac0b9b87e3b73961f946; Actions #320 / 49717274532.
- Windows x64/MSVC Standalone/VST3 build passed; CTest 8/8 passed; actual JUCE MIDI processor diagnostic passed; artifact uploaded.
- A4 439.584 Hz, periodicity 0.999127, peak 0.326241, RMS 0.0579981.
- Six-note realtime factor 0.677941; twelve-note factor 0.896937.
- Top-register MIDI 105–108 peaks: 0.0417338, 0.0396122, 0.037549, 0.0405908.
- Artifact Gameand-Windows-x64 ID 16961738577, size 71,494,529 bytes, SHA-256 8c12e20ea94aa799f6c6395d0525a3756c51605fc3eff673a5fbea1717e27079.
- The key-dependent unison detuning is integrated and validated. The profile is literature-derived and still requires per-instrument tuning measurements and acoustic audition.

## 2026-12-16 — Reciprocal shared-board coupling implemented

- Added eight reduced bridge-port displacement/velocity outputs to Soundboard. They are accumulated from the lowest 64 sorted plate modes inside the existing 1083-mode update loop, avoiding a second full modal-bank traversal.
- Added an external board-port input to CoupledPianoCourse. The local course bridge now reacts to the shared board through a provisional 4.8e6 N/m spring and 0.25 Ns/m damper; the equal-and-opposite contact force is returned to the shared board.
- Changed production renderVoiceMix ordering: each active course reads the same previous-sample board state, renders, and adds its contact reaction to the board; Soundboard then advances once after all voices. This creates cross-note coupling.
- Added soundboard port force/reset tests and course external-port reciprocal-force tests.
- Numerical caveat: this is a staggered one-sample partitioned coupling, not a monolithic passive solve. The port uses 64 low modes for feedback while all 1083 modes remain in the sound/radiation model. The contact stiffness/damping are provisional.
- Current source commit 555a1bfc28f3d2f1a0f86fdca21a9c90d846a4f7; Windows x64/MSVC build and actual processor diagnostics pending.

- Shared-board feedback attempt #321 (49718891705): Windows Standalone/VST3 build passed; CTest failed 2/8. ModalPianoTests stack-segfaulted after adding a fourth large Soundboard object; six-note processor output clipped with 4.8e6 N/m one-sample feedback stiffness and A4 shifted to 438.016 Hz. Corrected the test allocation to heap and reduced provisional staggered-port stiffness to 4.8e5 N/m with damping 2.5 Ns/m. Retry #322 (49720121400) is pending.

## 2026-12-16 — False-beat research review

Capleton (2004), DOI 10.1121/1.1636461, reviewed in detail. The paper's central point is that anisotropic reactive bridge admittance can split each string partial into two transverse-polarization modes, producing false beating even when one string is played alone. The coupled-unison response is a matrix problem, not just scalar string detuning. Current production model has one polarization per string and one scalar bridge port per zone, so this effect is not yet implemented. Planned next: dual-polarization modal states and 2x2 bridge admittance, calibrated from measured or fitted mobility. Do not choose arbitrary split values.

## 2026-12-16 — Reciprocal shared-board candidate #322 passes

- Source SHA 4610989c150a516f4d0f53f19087ff77e074d5fe; Actions #322 / 49720121400.
- Windows Standalone/VST3 build passed; CTest 8/8 passed; actual processor diagnostics passed; artifact uploaded.
- A4 441.976 Hz, periodicity 0.998727, peak 0.286449, RMS 0.0298388.
- Six-note peak/RMS 0.194389/0.0375444, realtime factor 0.635494.
- Twelve-note peak/RMS 0.372743/0.0620737, realtime factor 0.917009.
- MIDI 105–108 peaks: 0.0131523, 0.0125981, 0.0118992, 0.0113942.
- Artifact Gameand-Windows-x64 ID 16963561786, 71,502,790 bytes, SHA-256 55cc91b5ace21770bd18ef121b26310c11c25e87eca769814d292357c7244e44.
- Reciprocal shared-board feedback now passes the software stability/polyphony gates at 4.8e5 N/m and 2.5 Ns/m. The stronger 4.8e6 N/m attempt clipped six-note output. A4 is 1.98 Hz sharp and RMS is lower than the one-way build, so the port impedance remains provisional and requires measured mobility calibration.

## 2026-12-16 — Stulov per-string force normalization correction

A source reread of Stulov (1995), DOI 10.1121/1.411912, Section V, Fig. 4 revealed that the A3 example models the medium hammer against one string of a three-string set. The fitted F0 therefore belongs to each local string contact. The prior production code divided F0 by the course string count, causing the summed hammer reaction to remain roughly constant between one-, two- and three-string courses. Corrected CoupledPianoCourse::evaluate to apply full F0 per string and corrected the stored hereditary free-energy sum accordingly. Added a regression requiring a three-string course to produce approximately three times the initial contact force of an otherwise identical one-string course. This is a constitutive-model correction, not an arbitrary gain increase. Windows run #333 (49795818102) tests the exact source SHA 02ad32e58c4c97ed0b088d15b99dba47eea7104f; do not claim validation until it completes.

## 2026-12-16 — Finite-width hammer/string excitation

Added a compression-dependent spatial hammer contact window to the production course. Prior behavior projected the total hammer force onto each string mode at one point using sin(n*pi*x0/L). New behavior uses Stulov key-dependent hammer crown radii (A0/A3/A6 = 17/11/5 mm) and circular-crown indentation geometry a=sqrt(2Ru-u^2), with 0<=u<=R. A uniform spatial pressure window across the contact segment projects to sin(n*pi*x0/L)*sinc(n*pi*a/L). This retains the total per-string contact force and centre-point felt compression while reducing high-partial coupling as the contact patch widens.

Research basis: Chaigne & Askenfelt (1994), JASA 95(2), DOI 10.1121/1.408459, Eqs. 4–5 on spatially distributed hammer force; Stulov (1995), Proc. Estonian Acad. Sci. Eng. 1(2), DOI 10.3176/eng.1995.2.05, Table 1 for A0/A3/A6 hammer crown radii. The uniform window/circular profile is a reduced approximation; measured pressure distribution and individual hammer voicing remain uncalibrated.

Source SHA under Windows validation: 262ecdded23c86b5570ccb760135ce4e26b022ae. Actions run #343 (49797419206) is the current build/test for this change. The prior source candidate #333 (49795818102) passed Windows Standalone/VST3 and CTest 8/8, including the new Stulov per-string force regression (three-string/one-string total force ratio 2.89902771). Its actual JUCE A4 diagnostic was 441.803 Hz, periodicity 0.99874, peak 0.292026, RMS 0.0304904; six-note and twelve-note realtime factors were 0.631185 and 0.928615. Artifact 16996684375, SHA-256 c786ef3dfe3a52a9987764a3697bbc98d4a74c556c21e7d5822418c26c36ed31. The artifact predates finite-width excitation and is not the current build.


## 2026-12-16 — Finite-width damper mechanics

Replaced the old uniform immediate note-off damping (18 s⁻¹ on every partial) with a finite-width dashpot model. Each string mode now receives a damping rate based on the average squared modal displacement under the damper pad and the string characteristic impedance. MIDI note-off ramps damper contact exponentially with a 15 ms time constant; note-on assumes the key action has lifted the damper before hammer contact.

The provisional values (pad at 0.14L, width 20 mm, impedance ratio 0.1, no damper above MIDI 86) are from the Unsampled Piano model and are not target-piano measurements. Bank's thesis specifically cautions that physical damper parameter calibration is difficult and that empirical damper data are sparse. Added regression checks for independent pad-average calculation, mode dependence, release timing and disabled damping. Source changes: CoupledPianoCourse.h/.cpp, PluginProcessor.cpp, CoupledPianoCourseTests.cpp. Validation is pending Windows Actions.


## 2026-12-16 — MIDI sustain and half-pedal

Added key-down state to each processor voice and MIDI CC64 handling. The normalized pedal value controls the released-note damper target continuously, so full pedal holds dampers clear and intermediate values provide half-pedal. Damper lift and fall are integrated with separate exact exponential time constants of 5 ms and 15 ms. Pedal-up only re-engages dampers on released keys. Added a processor-level comparison of late release RMS with sustain pedal held versus pedal up. Source changes: CoupledPianoCourse.h/.cpp, PluginProcessor.h/.cpp, CoupledPianoCourseTests.cpp, ProcessorRenderTests.cpp. Windows Actions run 49802097852 was superseded/cancelled by later source commits; run 49802565243 validates the combined update.


## Sustain lifetime and free-decay CPU correction — 2026-12-16

Source audit found that MIDI CC64 lifted the damper but the processor still retired released voices after five seconds. A pedal held longer than that could therefore become silent despite the damper remaining lifted. Full CC64 now suspends the retirement countdown; releasing the pedal starts the normal release-tail countdown. Half-pedal retains its finite release behavior and partial damper contact.

The coupled-course modal evaluator also computed the hammer contact-patch sinc for every partial on every integration substep after the corresponding string's contact force had become zero. The evaluator now skips the contact-patch square-root/sine work when there is no positive hammer force; the free-decay modal force equation is unchanged.

A processor-level regression now holds CC64 beyond five seconds and measures the final 250 ms before pedal release. Windows Actions validation is required. No CPU improvement or acoustic acceptance is claimed until the 12-note real-time gate and listening/physical validation are complete.

 
## Validation correction — Actions #49802565243

Windows configuration succeeded but the build stopped in PluginProcessor.cpp because JUCE 8 does not expose MidiMessage::controllerSustain as a class member. The MIDI controller number is the standardized literal 64. Replaced the unavailable symbol with the explicit CC64 number in commit 9f5fb77f9c2536a0fb415c3f245449e8465eca9a. No test was reached in run #49802565243; the corrected Windows run #49803364390 is pending. 


## 2026-12-16 — Longitudinal string model review

Reviewed Chabassier, Chaigne & Joly (2013), JASA 134, DOI 10.1121/1.4809649, and Bank & Sujbert (2005), JASA 117, DOI 10.1121/1.1868212. Both establish that transverse string motion can excite longitudinal waves through geometric strain; the coupled system contributes phantom partials/precursors, especially in the bass. Production has transverse modal states only. A standalone nonlinear tension correction would not reproduce longitudinal resonances, so it is not being passed off as a complete solution. Planned next architecture: energy-consistent longitudinal/transverse modal coupling and longitudinal bridge-force/radiation channel. This research milestone is documentation only.


## Windows Actions #356 failure analysis and half-pedal test correction — 2026-12-16

Run #356 (49803364390), source `9f5fb77f9c2536a0fb415c3f245449e8465eca9a`: Windows configure and Standalone/VST3 compilation passed. CTest passed 6/8. The sustain-pedal processor regression passed after holding CC64 beyond five seconds; top-register notes 105–108 were non-silent. The half-pedal mechanics test failed because its setup struck the course (damper contact=0) and then raised the target to 0.5, which is a damper fall, while the assertion incorrectly expected the lift time constant. The test now starts from the prepared fully seated damper (contact=1), lowers the contact target to 0.5, and checks the exact lift exponential; it then checks return to contact=1 against the separate fall exponential. The production model equations are unchanged by this test correction.

The actual twelve-note processor test measured 1123.19 ms per simulated second (real-time factor 1.12319), above the hard 1.0 gate. Six-note factor was 0.772401. The single-note MIDI render factor was 0.258451, A4 estimate 441.799 Hz, periodicity 0.998741, peak 0.292087 and RMS 0.0304987. These are signal-path diagnostics only; they do not establish timbre quality. The twelve-note gate remains failed. Next engineering step is to isolate the shared 1083-mode soundboard cost from the twelve active course solvers before making any stability or physical-parameter compromise. No release or listening candidate is approved from #356.


## Windows Actions #357 — 2026-12-16 — test correction confirmed, realtime gate still fails

Run #357 (49808404145), source `9edc0d8e83d4050f07d487847ed7820ab0fafd6f`: Windows 2022/MSVC configuration and Standalone/VST3 compilation passed. CTest passed 7/8. The corrected half-pedal lift/re-engagement regression passed, confirming that the prior failure was the test's reversed initial condition rather than a production time-constant defect. The sole remaining failure is the twelve-note processor realtime gate: measured render factor 1.11897 (1118.97 ms per simulated second), still above 1.0. Six-note factor was 0.770556; single-note factor was 0.264567. The processor render diagnostic measured A4 441.799 Hz and periodicity 0.998741; these do not establish piano timbre or acoustic realism. Since CTest failed, later diagnostics, packaging, artifact upload and release publication were skipped. No build artifact was produced or approved.

### Source optimization after #357

The hot modal loop previously recalculated `2 * modalMass * damperDecayRate` for every active string mode at every integration evaluation, although both factors are invariant after `prepare()`. The coefficient is now precomputed once per mode as `damperDampingCoefficient = 2 * modalMass * damperDecayRate`. The evaluator checks damper contact once and uses the original baseline damping directly when contact is zero; when contact is nonzero it applies the same coefficient multiplied by the current contact amount. This preserves the physical damping law and all modal counts, sample rates, and integration substeps; only invariant arithmetic is moved out of the sample loop. This is a performance hypothesis, not a measured improvement until the next Windows run. Next validation must compare the 12-note realtime factor and all mechanics/energy/convergence tests. No acoustic claim is made.


## Windows candidate #359 — 2026-12-16 — CI PASS / NOT LISTENING-APPROVED

- Actions: https://github.com/udjd2772/Gameand/actions/runs/49810140301
- Source commit: `fb9c59504c857926a01a88e1a290f12ef6ba2a6e`
- Windows 2022 / MSVC: Standalone and VST3 compiled; all **8/8 CTest suites passed**.
- Twelve-note processor gate: **0.76859×** realtime (768.59 ms per simulated second); separate post-test diagnostic: 0.773374×. Six-note gate: 0.54890×; separate diagnostic: 0.548668×.
- Single A4 processor diagnostic: estimated 441.799 Hz, periodicity 0.998741, peak 0.292087, RMS 0.0304987. These are signal-path measurements only, not timbre or acoustic validation.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49810140301/artifacts/17007576015), 71,512,672 bytes; SHA-256 `6011023283f419d1d3f64fe221b35821448b88cd7bedbedc148189bcc15d6851`.
- The PR-release step was skipped for this push-triggered run. This is an Actions artifact, not a published GitHub Release.
- **Verdict: engineering candidate only.** No acoustic validation or user listening approval. The diagnostic labels “FAILED pending … validation” in the test output denote unresolved product-validation gates, not failed CTest assertions.


## Soundboard/bridge regime and production-port audit — 2026-12-16

Source reviewed: `source/physics/ModalPiano.cpp`, `ModalPiano.h`, `CoupledPianoCourse.cpp`, and `PluginProcessor.cpp` at the current branch snapshot.

1. The radiation renderer advances all 1,083 global clamped-Ritz modes (up to 20 kHz), but the bridge displacement/velocity feedback port is accumulated from only the first 64 frequency-sorted modes. Re-evaluating the source's own generic plate constants gives mode 64 at 1,433.6067 Hz and mode 65 at 1,439.9779 Hz. This is a model cutoff, not a measured piano frequency.
2. Boutillon & Ege (2013), *Journal of Sound and Vibration* 332, 4261–4279, DOI [10.1016/j.jsv.2013.03.015](https://doi.org/10.1016/j.jsv.2013.03.015), describe an approximately 1.1 kHz transition from global/sub-plate behavior to localized inter-rib waveguides, with a 1–1.5 kHz transition zone. Their high-frequency local point impedance uses the three adjacent waveguides (Z_{i-1}+Z_i+Z_{i+1}), not an indefinitely extended homogeneous global-plate modal basis. The current 64-mode port cutoff sits inside that transition, while the global modal radiation bank continues to 20 kHz. This is a structural-model limitation; merely increasing the 64-mode count would not fix it.
3. In the production route, each note still has its own reduced bridge coordinate. It is coupled to the shared board through provisional constants (k_c=4.8\times10^5\,\mathrm{N/m}) and (c_c=2.5\,\mathrm{N\,s/m}). The course samples the shared board port once per output sample; its internal substeps hold that port state, and the reaction is applied to the board's next sample. This is a delayed, sample-held reciprocal approximation, not a simultaneous shared bridge/board solve.
4. `Soundboard::mobilityAt()` is a separate frequency-domain sum over the active modal bank; the production audio path does not use it to generate the time-domain bridge-port state. Its positive-conductance test therefore does not prove passivity or energy consistency of the production sample-held coupling.
5. No measured bridge transfer mobility, bridge attachment residues, actual rib spacing/guide lengths, named-board modal fit, or full production course+board energy ledger is present. The present spring/dashpot values and generic board constants remain provisional.

### Required next engineering gate

Do not tune these constants by ear or by output gain. First add a production-route regression that records course energy, board modal energy, interface spring energy and interface work over a lossless isolated strike; then quantify the energy residual and time-step dependence of the current sample-held port. In parallel, separate the soundboard into (a) a measured/validated low-frequency sub-plate model, (b) an explicit 1–1.5 kHz transition, and (c) a point-specific three-adjacent-waveguide high-frequency mobility model. The high-frequency radiation field must be derived from localized structural motion rather than reusing global plate modes by assumption. Preserve this as an unvalidated research branch until the passivity, convergence, mobility and pressure comparisons pass.

Additional evidence:
- Boutillon & Ege (2013) full paper: https://ppi-lms.polytechnique.fr/xavier.boutillon/Annexes/Boutillon2013.pdf
- Chaigne, Cotté & Viggiano (2013), JASA 133, 2456–2466, DOI [10.1121/1.4794387](https://doi.org/10.1121/1.4794387), report rib-spacing-driven localization and bridge spatial filtering: https://pubmed.ncbi.nlm.nih.gov/23556610/
- Miranda Valiente, Squicciarini & Thompson (2024), JASA 155, 3213–3232, DOI [10.1121/10.0025925](https://doi.org/10.1121/10.0025925), compare soundboard models and their influence on string vibration: https://pubmed.ncbi.nlm.nih.gov/38742965/


## External production-port energy-ledger correction — Windows candidate #362 pending

Source commits:
- `da30de867630692ee4258a27cf3d1c9b42310a66`: `CoupledPianoCourse::storedEnergyJoules()` now includes the recoverable interface-spring potential when the course uses the production external shared-board port and has no private board modal bank.
- `0792e131ee9a18a08d5cbd53293071378ea2f851`: corrected the class-level architecture comment to describe the sample-held external board port accurately; the production coupling is reciprocal in force routing but is not a measured simultaneous mobility solve.
- `d423b59063af05bc2d849607912dc088e91da3dc`: added a regression that holds the external board port at 1 mm displacement with the course otherwise at rest and checks the exact spring energy (E=\frac12 k_c\Delta x^2). With the current provisional (k_c=480,000\,\mathrm{N/m}), the expected stored energy is 0.24 J.

This fixes an energy-accounting omission in the diagnostic API; it does not change the audio render equations or establish production-port passivity. The external board's own modal energy is still outside the course-only energy function. A full coupled energy residual and substep-convergence test remain required.

**Windows Actions #362:** https://github.com/udjd2772/Gameand/actions/runs/49812807150 — pending on source head `d423b59063af05bc2d849607912dc088e91da3dc`. Do not claim the regression or build passes until CTest completes. The previous #359 remains the latest completed Windows candidate.


### Additional soundboard mobility audit finding — 2026-12-16

The source audit found a mismatch: the time-domain soundboard bank uses per-mode loss factors (0.064 for its first mode and 0.025 for higher modes), while `Soundboard::mobilityAt()` currently hard-codes 0.02 for every mode. Consequently, its positive-conductance/mean-mobility test is not a frequency-domain evaluation of the exact time-domain modal bank. The current 0.00075–0.00120 s/kg mean-conductance window is only a generic scalar sanity envelope, not a measured complex-FRF fit. This is documented in `docs/BRIDGE_PORT_AUDIT_2026-12-16.md`.

Next source task after Windows #362 completes: use each prepared `mode.lossFactor` in `mobilityAt()` and add a regression proving the frequency-domain response uses the same damping parameters as the time-domain bank. Do not alter the runtime renderer's damping until independent measurements justify it.


## Windows candidate #362 — 2026-12-16 — CI PASS / NOT LISTENING-APPROVED

- Actions: https://github.com/udjd2772/Gameand/actions/runs/49812807150
- Source: `d423b59063af05bc2d849607912dc088e91da3dc`
- Windows 2022 / MSVC: Standalone and VST3 compilation passed; **8/8 CTest suites passed**.
- The new production external-port energy regression passed: 1 mm held board displacement with the course at rest produced the expected interface spring energy **0.24 J** for the provisional 480,000 N/m spring.
- Twelve-note processor gate: **0.785525×** realtime (separate post-test diagnostic 0.790021×). Six-note gate: **0.533465×** (separate diagnostic 0.535635×). Single-note A4 processor render: 0.172415×.
- A4 estimate 441.799 Hz, periodicity 0.998741, peak 0.292087, RMS 0.0304987. These remain signal-path diagnostics, not acoustic/timbre evidence.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49812807150/artifacts/17006739947), 71,512,944 bytes; SHA-256 `6e453aac4e248b257a4ba5b4743353aaaac1304bfee8c8134ec63bc41bd9e21e`.
- Release publication steps were skipped for this push-triggered run. This is an Actions artifact, not a published GitHub Release.
- **Verdict: engineering candidate only.** No acoustic validation or user listening approval. “FAILED pending … validation” diagnostic labels are explicit product-validation gates, not failed CTest assertions.

## Source changes under Windows candidate #366 — PENDING

- `8791430e5ac53de32826073b68576f34fc668cc5` exposes the prepared soundboard modal mass for independent frequency-response diagnostics.
- `52434876ca913f5bd3712b36309c6dd40e8a2fdf` fixes `Soundboard::mobilityAt()` to use each mode's prepared loss factor instead of a second hard-coded 0.02 damping value. The time-domain renderer is unchanged.
- `c05a7691060008f2654f083f06242ec49996ae31` adds an independent full-complex mobility reconstruction using each prepared mode's frequency, modal mass, shape and loss factor. It detects future divergence between the frequency-domain diagnostic and the time-domain modal bank.
- `dd696a1243dca4317bfa455ce2163e8f0cf6417f` corrects diagnostic line endings in the external-port energy regression.
- Windows Actions #366: https://github.com/udjd2772/Gameand/actions/runs/49814096214 — pending. Do not claim these source changes pass until this run completes.


## Documentation consolidation and automation — 2026-12-16

Audited the active PR branch and default branch. The active branch already contains the cumulative architecture, research, traceability, engineering report, measurement audits, status, listening protocol, scale data and recording/build policy. Added a central index and historical reconciliation; copied the root release chronology into canonical `docs/RELEASES.md`; retained root RELEASES.md as a pointer. Added root AGENTS.md, PR template, checker and GitHub Actions policy workflow. The workflow checks PRs and pushes; changes under source/, tests/, scripts/, .github/workflows/ or CMakeLists.txt must update both this log and STATUS or CI fails. Research records must include provenance and implementation/test traceability. PR #4 is open with 377 commits at audit time. GitHub Wiki is flagged enabled, but Gameand.wiki/Home.md returned 404; no wiki pages were available to migrate. Actions #366 (run 49814096214, source dd696a1243dca4317bfa455ce2163e8f0cf6417f) was still compiling Standalone/VST3 when checked; outcome pending. The policy checks presence of record changes, not scientific truth. Uncommitted files, inaccessible external material and uninitialized wiki content cannot be reconstructed and must not be fabricated.



## Windows candidate #366 — 2026-12-16 — CI PASS / NOT LISTENING-APPROVED

- Actions run: [#366 / 49814096214](https://github.com/udjd2772/Gameand/actions/runs/49814096214)
- Source commit: `dd696a1243dca4317bfa455ce2163e8f0cf6417f` on `physics/soundboard-modal-redesign`.
- Windows 2022 / MSVC: Standalone and VST3 build succeeded; **8/8 CTest suites passed**; coupled-course, moving-bridge, MIDI/soundboard and actual JUCE processor diagnostics completed.
- Actual JUCE A4 MIDI render: peak 0.292087, RMS 0.0304987, estimated pitch 441.799 Hz, periodicity 0.998741; single-note realtime factor 0.23895.
- Six-note render: peak 0.204227, RMS 0.0387904, realtime factor 0.632402. Twelve-note render: peak 0.388103, RMS 0.0636844, realtime factor 0.902294.
- MIDI → string → bridge → soundboard diagnostic at 1.5 m: pressure peak 0.0322735 Pa, RMS 0.0025969 Pa; bridge-force peak 0.72194 N; mean mobility 0.00103617 s/kg. Board geometry/radiation remain provisional.
- External shared-board port spring-energy regression: 0.24 J for 1 mm displacement at provisional 480,000 N/m stiffness. This verifies the interface-spring term only, not complete course+board passivity.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49814096214/artifacts/17008126896), 71,512,876 bytes; SHA-256 `55e746cb65c0801cdf939269d52073bf4d000fc567033b011325fc67ef8a002b`; expires 2026-12-30.
- Versioned Release publication steps were skipped for this push-triggered run. This is an Actions artifact, not a GitHub Release.
- **Verdict: engineering candidate only.** No user acoustic listening approval. Diagnostic output itself retains “FAILED pending … validation” labels; passing CTest does not resolve the physical-model or sound-quality gates.


## Synchronize documentation after default-branch consolidation — 2026-12-16

The documentation policy and historical records were merged into `main` by documentation-only PR #7. This branch now mirrors the canonical #366 build record, release status, README announcement, index and historical inventory. The source changes in PR #4 are already represented by the cumulative chronology and research/architecture/audit documents now present on `main`; this dated synchronization entry ensures the PR diff itself also carries the required cumulative record update under the newly active documentation gate. No DSP source changed in this synchronization. PR #4 remains an unmerged engineering proposal and its soundboard/bridge limitations remain open.


### 향판-브리지 피드백의 모달 범위 수정 — 2026-12-16

**발견**
- 기존 Soundboard::render()는 음압 출력에 1,083개 활성 향판 모드를 모두 사용했지만, 현 코스에 되돌려 주는 브리지 포트 변위/속도는 bridgePortModeCount = 64로 제한되어 있었다.
- 따라서 현이 보는 향판의 기계적 입력 임피던스는 실제 음압 계산에 사용하는 향판 모달 뱅크와 일치하지 않았다. 이 64모드 절단은 물리적 경계조건이나 측정 근거가 없는 구현 편의상의 제한이었다.

**변경**
- Soundboard가 활성 코스가 조회한 브리지 공간 구역을 비트마스크로 기록하도록 변경했다. 조회 함수는 const 인터페이스를 유지하되 해당 포트 관심 마스크만 mutable 상태로 표시한다.
- 다음 render()에서 실제 요청된 구역만 계산하되, 해당 구역의 합산에는 64개가 아니라 전체 활성 모드(현재 1,083개)를 사용한다. 따라서 사용하지 않는 모든 공간 포트의 합산 비용은 피하면서 피드백 대역의 임의 절단을 제거했다.
- 준비/리셋 시 요청 마스크를 초기화한다.
- ModalPianoTests.cpp에 독립 회귀 계산을 추가했다. 정지 상태에서 구역에 임펄스 힘을 가한 첫 샘플의 변위는 F/Fs² × Σ(phi_i²/m_i)여야 하므로, 공개된 모달 질량과 모드형상으로 전체 모드 합을 계산해 실제 포트 출력과 비교한다. 이전 64모드 구현은 이 검사를 통과할 수 없다.

**물리적 의미와 한계**
- 이 수정은 피드백 포트의 모달 범위를 음압 출력과 일치시킨다. 전체 시스템이 에너지 보존형으로 해결된 것은 아니다.
- 현 코스는 직전 샘플의 향판 포트 상태를 읽고, 코스 반력은 향판의 다음 샘플 입력이 된다. 따라서 1샘플 stagger/hold가 남아 있고, 결합 스프링·댐퍼의 양 계 work balance 및 시간 수렴성을 별도 검증해야 한다.
- 현재 향판의 리브/브리지/케이스 경계, 모드 질량/형상/손실, 방사 계수는 특정 피아노 실측 데이터에 맞춰 피팅되지 않았다. 청취 승인이나 피아노 음질 개선을 주장하지 않는다.

**검증 계획**
- Windows x64/MSVC Actions run [49818282803](https://github.com/udjd2772/Gameand/actions/runs/49818282803), source `3b4b18aaabefd1d5395d90afe6414d8a074863c8`.
- 이 기록 작성 시점에는 실행이 pending이다. 완료 후 빌드, CTest, 실제 JUCE MIDI 렌더 수치와 산출물을 확인해 결과를 추가한다.

### 브리지–향판 접촉 댐퍼의 순간 소산 전력 계측 — 2026-12-16

**발견 및 동기**
- 기존 외부 공유 향판 포트는 접촉 스프링의 저장 에너지를 storedEnergyJoules()에 포함했지만, 인터페이스 댐퍼가 실제로 제거하는 전력을 별도로 노출하지 않았다.
- 따라서 스프링의 저장 에너지와 댐퍼의 소산을 분리해 검토하기 어려웠다. 상대 속도의 부호가 바뀌어도 점성 손실은 음수가 될 수 없다는 불변식을 회귀 테스트로 고정할 필요가 있었다.

**물리식과 코드 변경**
- 인터페이스 상대 속도를 v_r = v_bridge - v_board로 정의한다. 인터페이스 힘은 F_c = k(x_bridge-x_board) + c v_r이다.
- 대시팟의 순간 소산 전력은 P_d = c v_r^2 >= 0이다. 스프링 항은 저장/반환 에너지이고, 대시팟 항만 항상 비음수의 손실이다.
- CoupledPianoCourse::evaluate()가 접촉력을 계산하는 동일 평가 시점의 상대 속도도 함께 반환하도록 했다. 마지막 force-evaluation 상태의 상대 속도를 저장하고 bridgeContactRelativeVelocityMetresPerSecond() 및 bridgeContactDissipationWatts()로 노출한다.
- reset()은 마지막 상대 속도를 0으로 초기화한다. 외부 포트 및 내부 board-mode 접촉 모두 동일한 계산 경로를 사용한다.
- 회귀 테스트는 production과 같은 외부 공유 향판 포트, c=2.5 Ns/m, 이동 보드 속도 조건에서 P_d=c v_r^2와 비음수 조건을 확인한다. 기존 인터페이스 스프링 저장 에너지 테스트는 유지했다.

**해석 및 한계**
- 이 검사는 접촉 대시팟의 국소 구성식과 부호를 검증한다. 전체 현–브리지–향판 계의 에너지 보존을 검증하지 않는다.
- 생산 오디오 경로는 여전히 한 샘플 간격으로 향판 상태를 읽고 코스 반력을 다음 향판 갱신에 적용한다. 샘플-홀드 결합에서 생기는 에너지 잔차는 별도의 동시 결합/시간수렴 검증이 필요하다.
- 실제 악기에서 측정한 브리지 속도/임피던스와의 적합, 향판의 실측 모드 및 방사계수 보정, 청취 승인은 미완료다.

**검증 상태**
- Source commits: d908ecd (API), ceaab56 (evaluation plumbing), 0067d39 (relative-velocity getter), 0b5fc60 (regression).
- Windows x64/MSVC build/test will be triggered by this branch update. Results are pending and must be recorded separately; no pass is claimed in this entry.
### Incremental CI / documentation-gate coordination — 2026-12-16

- During sequential source commits for the interface dissipation diagnostic, the policy workflow ran immediately on each intermediate commit before the required cumulative docs updates had landed. The intermediate policy checks failed on runs 49819706089, 49819733087, 49819761104, 49819827389 and 49819836126. These were documentation-ordering failures, not compiler or test failures.
- After DEVELOPMENT_LOG.md, STATUS.md and the specialist architecture/audit/traceability documents were updated, the cumulative policy checks passed on runs 49819903446, 49819912529, 49819943584, 49819953195, 49819964659 and 49820056923.
- The Windows builds triggered by intermediate commits were cancelled by the workflow's same-branch concurrency policy as newer commits arrived (runs 49819706042, 49819733124, 49819760819 and 49819827437). The consolidated source/test head 0b5fc60445307aa8ece7701d81290b4533d15a7c is being validated by Windows run 49819836128. At the time of this record, CMake Configure is still running; build and tests have not started. This must not be counted as a pass or failure.

### Windows 12-note realtime regression and bounded integration-step experiment — 2026-12-16

**Observed failure**
- Windows Actions run [49819836128](https://github.com/udjd2772/Gameand/actions/runs/49819836128), source `0b5fc60445307aa8ece7701d81290b4533d15a7c`, compiled Standalone and VST3 successfully.
- CTest passed 7/8. The only failing test was `gameand_processor_render_tests`: 12-note render took 1,134.33 ms for approximately 1 second of audio (real-time factor 1.13433). Six-note render was 744.786 ms (0.744786).
- Single-note JUCE MIDI output remained finite and periodic (A4 441.887 Hz, periodicity 0.998831; peak 0.280905, RMS 0.030139). These are signal/continuity diagnostics, not acoustic-quality acceptance.
- Since CTest failed, later dedicated diagnostics and artifact upload were skipped. This run is not a successful build candidate.
- The same test reported the 1083-mode board MIDI integration pressure diagnostic at 1.5 m as peak 0.0322735 Pa and RMS 0.0025969 Pa; the geometry/radiation model is still provisional, so these numbers are not a calibrated SPL claim.

**Source experiment**
- Raised the stability-selected maximum substep cycles from 0.10 to 0.125 (eight integration points per highest retained modal cycle), a bounded 25% step-count reduction where the selected count changes from four to three.
- This is an experiment to address the measured 12-note overrun, not a relaxation of the realtime test. The existing convergence, energy, and production MIDI render gates remain mandatory.
- Source commit: `c054d6444c1eef4f7c3f5f501b5511133f027bdb`.
- The new Windows build must determine whether this integration step is numerically acceptable and whether the 12-note render meets real time. No pass is claimed until that run completes.


### Rejection of coarse integration-step experiment; modal hot-path audit — 2026-12-16

- Windows run [49821985539](https://github.com/udjd2772/Gameand/actions/runs/49821985539), source `c054d6444c1eef4f7c3f5f501b5511133f027bdb`, built Standalone and VST3 successfully but failed CTest 7/8.
- The twelve-note render regressed to 1,395.75 ms per approximately 1 second of audio (real-time factor 1.39575); six-note render was 916.886 ms (0.916886). This is worse than the prior 0.10-cycle result (12-note 1.13433), so the 0.125-cycle experiment is rejected.
- The 0.10 cycles/sample maximum substep criterion has been restored in source commit `2eb3d136daf46b77b5a6ea70fbaf151235742b4b`. No performance gate was weakened.
- Inspection of the production path found the dominant structural cost candidate: every active note runs an independent three-string modal course, with up to 32 retained modes per string; each internal substep evaluates the coupled equations twice (kick-drift-kick). At 12 voices this means thousands of modal force/acceleration operations per output sample, before the shared 1,083-mode soundboard update. This is a code-path complexity estimate, not a profiler measurement.
- The shared soundboard port already updates its modal bank once per sample and aggregates forces by eight precomputed bridge zones. Its two getter calls per voice only set a zone bit and read cached values; they are not the 1,083-mode repeated loop.
- Next optimization must profile or isolate the per-course modal hot loop, preserve all retained modes and the current integration accuracy, and compare single/six/twelve-note timings. Do not claim a measured CPU hotspot without profiler evidence.
- The latest run did not reach later diagnostics or artifact upload because the 12-note real-time assertion failed. The compiled binaries from that run are not packaged artifacts and are not a releasable build.


## Product ceiling raised: float32 / 384 kHz / 256 voices — 2026-12-16

User requirement: design the Windows instrument for up to 32-bit floating-point audio, 384 kHz sample rate, and 256 simultaneous voices. This is a product target, not a claim that the current engine meets real-time performance or acoustic acceptance at that ceiling.

### Source changes

- GameandAudioProcessor::maximumPolyphony is now the explicit public capacity constant 256; the voice bank uses that capacity instead of the former hard-coded 12.
- Added a compact active-voice index. The sample renderer now visits only active voices, not all 256 allocated slots on every sample. This avoids making the 256-slot capacity itself multiply idle per-sample scanning cost. The note-on free-slot search and full-capacity voice-steal search remain event-path linear scans and should be measured separately.
- Active indices are appended when a free slot is activated, retained when an active voice is stolen, and removed by swap-with-last when a voice reaches its retirement deadline. Prepare/release reset the active count.
- Added a compile-time 256-voice capacity assertion and a production processBlock(AudioBuffer<float>) smoke regression at 384,000 Hz. It checks finite, coherent, non-silent float32 output. The test does not claim 256 voices at real time; it checks one-note format operation at the maximum rate.
- The physics state remains double precision internally; the host output path is 32-bit float. This distinction is deliberate: 32-bit float output does not imply reducing internal numerical precision.

### Required validation still outstanding

- Windows/MSVC build and all existing physics/energy/convergence tests.
- 384 kHz one-note and multi-register frequency/decay comparisons against equivalent physical-time renders at 48/96/192 kHz.
- 256-note stress at 384 kHz, including worst-case note-on bursts, sustain, note-off, voice stealing, bounded memory, and measured real-time factor. The current 256-voice target is not yet certified for real-time execution.
- Float32 output headroom and clipping tests at dense chords; no per-chord gain normalization may conceal physical-model errors.
- 32-bit output path is implemented; a separate float64 host output path is not part of this user requirement and must not be implied.

No claim is made that 256 voices at 384 kHz currently meet real time. The earlier 12-note benchmark already exceeded the real-time budget, so this specification requires substantial algorithmic and scheduling work. Do not relax the 0.10 cycles/sample integration ceiling, reduce modal counts, or remove physical coupling to make the benchmark pass. No acoustic listening approval is implied.


### 384 kHz regression ordering correction — 2026-12-16

The 384 kHz float32 smoke check is placed before the 12-note real-time assertion in the processor regression executable. This ensures the maximum-rate format path is exercised and its diagnostics are emitted even when the later, known-difficult polyphony gate fails. Its one-note result remains separate from the 256-voice real-time acceptance gate.


### Documentation gate follow-up — 2026-12-16

The first documentation-policy run for the regression-ordering-only test commit failed because its push range contained only the test file; the required cumulative log/status files had been committed in earlier pushes and therefore were outside that range. The current follow-up commit changes both mandatory cumulative records together so the policy gate sees them in the same comparison range. This is a documentation sequencing correction, not a source-code failure.


### Audio output format selection requirements — 2026-12-16

The user specified selectable application output rates of **44.1, 48, 96, 192 and 384 kHz**, and selectable output precision of **16, 24 and 32 bit**. These are required user-visible choices, not merely internal constants. Keep the engine's physical state in double precision; host/plugin processing remains float32 unless a separate host format is genuinely negotiated. Integer device/output conversion must occur only at the final output boundary, with documented rounding and dither behavior; never quantize internal string, hammer, bridge or soundboard states.

Important host boundary: a VST3 processor does not own the host audio device. Its sample rate is supplied by the DAW, and its processBlock buffer is float32 in the current implementation. A plugin UI must not pretend it can change the DAW device rate or physical device bit depth. The Windows standalone application must expose only rates/formats that the selected device actually supports, and the plugin must report the active host rate. The standalone output-device route and integer PCM negotiation/conversion are not yet implemented or verified. Do not mark these choices implemented until actual Windows device output is tested.

The prior 384 kHz smoke-test target is superseded as a user-selectable product rate by the explicit four-rate list above. The 384 kHz test was also not successful: candidate #385's float32 processor output was silent at that rate. Do not retain 384 kHz as a supported/advertised rate based on a configuration value alone.

### Windows candidate #385 failure — 2026-12-16

- Actions run [#385 / 49828809465](https://github.com/udjd2772/Gameand/actions/runs/49828809465), branch `physics/soundboard-modal-redesign`, tested source `191cb738502f1ee22a0011ae3ad25b26ad124a77`; Windows Server 2022 / MSVC 19.44.
- CMake configure and Standalone/VST3 compilation succeeded.
- CTest: **7/8 passed**. `gameand_processor_render_tests` failed because the one-note 384 kHz float32 processor smoke test produced silent output (required peak > 20 µPa). The preceding 48 kHz A4 render was finite and non-silent (peak 0.280905, RMS 0.030139, estimated 441.887 Hz, periodicity 0.998831); this does not validate the silent 384 kHz path.
- Diagnostics, packaging and artifact upload were skipped. No artifact exists. This candidate is **FAILED / NOT APPROVED**.
- Follow-up requirement: replace the unsupported 384 kHz smoke assumption with explicit physical-time render coverage at 44.1/48/96/192/384 kHz, and test actual output-format selection separately at the Windows standalone device boundary. Preserve the 256-voice real-time gate as an independent unmet requirement.


### Four selectable host-rate smoke regressions — 2026-12-16

Replaced the failed 384 kHz-only smoke test with a production `processBlock(AudioBuffer<float>)` non-silence/finite/stereo-coherence check at each requested host rate: 44.1, 48, 96, 192 and 384 kHz. This validates that the current float32 processor path can render a note at each rate; it does not implement a rate selector, negotiate an audio device, validate physical-time equivalence, or certify real-time performance. The user-requested 16/24/32-bit standalone PCM output selection remains unimplemented pending a real device-output integration; the VST3 plugin remains host-controlled.


### Windows candidate #386 started — 2026-12-16

- Actions [#386 / run 49830855233](https://github.com/udjd2772/Gameand/actions/runs/49830855233), source `325c3d4bb27e8641f070897c2f30ce39244ac9f6`, Windows x64 / MSVC.
- Scope: replace the failed 384 kHz-only smoke test with non-silent finite float32 processBlock checks at each requested rate (44.1/48/96/192/384 kHz).
- At this entry the Windows run is **in progress**; build, CTest, diagnostics and artifact status are pending. Do not infer a pass.
- Documentation policy run [49 / 49830855220](https://github.com/udjd2772/Gameand/actions/runs/49830855220) for the source/test documentation update completed successfully.


### Expanded output encoding matrix — 2026-12-16

The user accepted the addition of floating-point output choices alongside integer PCM. The required UI matrix is now:

- Sample rates: 44.1, 48, 96, 192 and 384 kHz.
- Integer PCM: 16, 24 and 32 bit.
- Floating point: 32-bit float and 64-bit float.
- Internal physical state, force/energy calculations and mixing remain float64. Float64 output is intended to avoid narrowing only when the host/device actually accepts that format; otherwise conversion is deferred to the final output boundary and the negotiated format must be shown.

Do not conflate 32-bit integer PCM with 32-bit float. VST3 double processing is host-negotiated; standalone device support must be queried and negotiated. The output UI, JUCE double callback path, Windows endpoint format negotiation, integer conversion, and actual loopback verification are still implementation tasks, not completed features. The float64 option must never be presented as conversion-free when the downstream path silently converts it.


### JUCE float64 host-processing path — 2026-12-16

Implemented a separate AudioBuffer<double> processor callback and advertised JUCE double-precision processing support. Both float32 and float64 callbacks share the same sample/event renderer; the physical model and pressure mix remain double, and the double callback writes directly to the host's double buffer without a float32 intermediate. Added production processor smoke checks for non-silent, finite, stereo-coherent double output at all four requested sample rates (44.1/48/96/192/384 kHz). This proves the processor's double callback path in the test harness only; it does not prove that a particular VST3 host negotiates double processing or that a Windows hardware endpoint accepts float64. Integer PCM 16/24/32, float32 standalone endpoint negotiation, and device loopback verification remain outstanding.


### Float64 regression sample-rate fixture correction — 2026-12-16

The new float64 regression now owns a local four-rate fixture instead of referencing the later float32 test fixture. This is a test-scope ordering correction; Windows compilation and execution are pending. The test exercises the double callback at 44.1/48/96/192/384 kHz, but host-side negotiation and hardware output remain unverified.


### Corrected selectable sample-rate ceiling — 2026-12-16

The complete requested sample-rate set explicitly includes **44.1 / 48 / 96 / 192 / 384 kHz**. The prior output matrix accidentally omitted 384 kHz when describing selectable rates; this correction makes 384 kHz a selectable target as well as the previously documented product ceiling. Float32 and float64 processor smoke tests now include 384,000 Hz. This is a test target, not a claim of real-time performance, endpoint support, or acoustic acceptance at 384 kHz. Integer PCM 16/24/32 and Windows device negotiation remain outstanding.


### Audio reliability requirement and initial callback audit — 2026-12-16

**User requirement.** Maximum 384 kHz, float64, and 256 simultaneous notes need not work on every CPU. The non-negotiable requirement is that internal engine problems must not cause audio to stutter, stop, or run late when the machine has CPU headroom and the audio device buffer is adequately configured.

**Engineering interpretation.** The acceptance target is deadline-safe playback within an explicitly measured workload envelope, with graceful capability limits outside it. Average CPU utilization and aggregate render-time averages alone are insufficient. A callback deadline is blockSize / negotiatedSampleRate; measure per-block duration distribution, maximum/tail latency, and deadline misses. A large device buffer does not excuse callback blocking or unbounded work.

**Source audit at branch head 3e65551f8a1ed764e3ccfd9d80d8f379663239e9.** processBlockImpl() runs the physical model synchronously on the host callback. noteOn() copies a prepared fixed-size CoupledPianoCourse into the selected voice on that callback; this is bounded and currently allocation-free but needs worst-case measurement. Full-pool voice stealing scans 256 slots. MIDI iteration has no explicit per-block event budget. No callback deadline telemetry, callback-side lock/allocation regression gate, or real Windows device loopback dropout test is present. The current aggregate six-/twelve-note timing test cannot detect every individual callback overrun or scheduler-jitter spike.

**Required design constraints.** No allocation/free, contended locks, waits, sleeps/yields, file/UI/log I/O, lazy initialization, or unbounded loops in the audio callback. Preallocate all playback memory and state; use bounded lock-free cross-thread communication with explicit overflow policy. Keep critical note-off/panic/pedal-release handling ahead of optional new voices. Measure callback duration against each block deadline, record max and high percentiles, and run dense MIDI, voice-steal, sustain, long-release, repeated device restart and Windows loopback stress. If the CPU cannot sustain a requested workload, choose/report a safe lower voice/quality profile rather than silently overrun.

**Guarantee boundary.** No software can absolutely prevent dropouts caused by arbitrary OS preemption, broken drivers, device loss, or hardware faults. The testable product commitment is zero internally induced deadline misses within a documented supported CPU/device/workload envelope. This entry is a requirement and audit only; no implementation or dropout-free result is claimed yet.


### User clarification: no automatic quality/capacity reduction — 2026-12-16

The user clarified that automatic safe limiting is unnecessary. They will lower output settings themselves to suit the CPU. Therefore do not automatically lower sample rate, precision, polyphony, or model quality, either at startup or during playback. Keep the user's selected options unchanged; diagnostics may explain measured limits and recommend manual changes. Continue to eliminate internal callback stalls and deadline misses directly. This supersedes the earlier audit wording suggesting automatic workload selection or runtime quality/polyphony reduction.


### User-requested 384-voice selectable capacity — 2026-12-16

**Requirement.** Raise maximum polyphony from 256 to 384 and expose user choices 32, 64, 128, 256, and 384.

**Implementation.** Increased the fixed, preallocated voice bank and active-index array capacity to 384. Added an atomic selected-polyphony setting with a 128-voice default. Added a GUI selector. MIDI note-on searches for an inactive slot only inside the selected prefix and, when full, steals the oldest voice only within that same prefix. Unsupported values are ignored rather than rounded or silently substituted. No automatic workload or quality reduction was added.

**Lowering behavior.** Voices already sounding outside a newly reduced prefix are allowed to complete their existing release tails; new note allocation obeys the new ceiling. This can cause a temporary tail overlap above the newly selected count, deliberately avoiding abrupt voice cuts.

**Verification scope.** Added compile-time checks for 384-slot capacity and the exact choice list, plus runtime checks that all five settings are retained and an invalid value does not alter the selection. This does not yet demonstrate 384 simultaneous audible voices or real-time operation. The next acceptance work must stress 384 concurrent notes, dense MIDI bursts, voice stealing, long release tails, and per-block callback deadlines on Windows. Build/CTest and acoustic listening approval remain separate gates.


### User-requested default change — 2026-12-16

Changed the initial polyphony selection from 256 to **128** in the processor's atomic setting. Updated the processor regression test to require 128 at construction. The five explicit user choices and 384-slot maximum remain unchanged. This is a startup default only, not a runtime limiter; no automatic quality or voice-count reduction was added.

### Corrected lower-level 192 kHz preparation ceiling — 2026-12-16

**Defect found.** A direct source audit compared the user-facing sample-rate matrix (44.1/48/96/192/384 kHz) with the actual preparation guards. `CoupledPianoCourse::prepare()`, `ModalString::prepare()`, and `Soundboard::prepare()` each rejected rates above 192,000 Hz. The processor tests already attempted 384 kHz, but the coupled-course cache and shared soundboard could fail preparation, resulting in a silent/incomplete output path even though the UI/test matrix advertised 384 kHz.

**Correction.** Raised all three lower-level maximum-rate guards to 384,000 Hz. No interpolation shortcut, quality reduction, rate coercion, or automatic fallback was added. The selected sample rate remains unchanged.

**Verification required.** The existing Windows processor regression exercises both float32 and float64 processing at 384 kHz and requires a non-silent finite output. The new commit's Actions result must be checked before considering the code change technically verified. Windows endpoint negotiation, per-callback deadline measurements, real-device loopback, and acoustic listening remain separate gates; this change alone is not a listening-approved build.


## Engineering continuation — 2026-12-17

Audited the active production renderer, course model, shared soundboard and Windows Actions #392. Corrected the earlier one-way-coupling description: current `PluginProcessor.cpp` reads each active course's shared-board displacement/velocity, feeds them to `CoupledPianoCourse::setExternalBoardPortState`, then routes the course/board contact reaction back to the shared 1,083-mode board. This is reciprocal force routing with an eight-zone, sample-held port, not yet a simultaneous globally energy-preserving solve. The latest Windows run compiled Standalone/VST3 but CTest failed 7/8 because the 12-note render took 1,132.55 ms per approximately one second of audio (RTF 1.13255). No artifact was uploaded and the candidate remains FAILED / NOT APPROVED. Added a two-direction force-sign/antisymmetry regression for the external bridge port; it still requires Windows Actions validation. Full details and next physical-model gates: [Engineering report 2026-12-17](ENGINEERING_REPORT_2026-12-17.md).


## Documentation policy correction — 2026-12-17

The external bridge-port force-sign regression and its cumulative engineering records are now committed together in one Git tree update. Earlier split commits caused the repository's range-based documentation gate to report missing `docs/DEVELOPMENT_LOG.md` and `docs/STATUS.md`; this combined update corrects the sequencing error without changing or weakening the policy. The Windows source/test validation remains a separate gate.


## Real-time profiling follow-up — 2026-12-17

The Windows run #49839609492 compiled the VST3 and Standalone targets and passed 7/8 CTest cases. The new external bridge-port sign/symmetry regression passed. The remaining failure is the 12-note processor render: 1,359.98 ms for approximately 1 second of audio (real-time factor 1.35998); the six-note render was 875.997 ms (factor 0.875997). The 1-note processor diagnostic was 336.377 ms for the test's approximately one-second render. The failure is therefore specifically the higher-polyphony production path, not a missing note or silent output.

A semantics-preserving soundboard hot-loop optimization was committed: decode the requested bridge-port zone bitmask once per sample rather than re-running the bit scan for each of the 1,083 retained board modes. Every requested port still accumulates every retained mode; no mode count, physical coefficient, integration substep, sample rate, or output level was reduced. This is a targeted CPU optimization hypothesis and remains unverified until the next Windows timing run. See the engineering report for full context.


## Research review — soundboard calibration and coupled energy — 2026-12-17

Reviewed four primary studies relevant to the current board/bridge subsystem: Miranda Valiente et al. (2024) on how model complexity changes string decay and bridge force; Corradi et al. (2017) on experimental modal updating and measured bridge mobility; Chabassier et al. (2013) on energy-preserving global piano coupling; and Chaigne et al. (2013) on rib-induced spatial localization and bridge filtering. The conclusions are now traced in `docs/RESEARCH_TRACEABILITY.md` (A10) and `docs/RESEARCH.md`. The immediate research consequence is to fit complex point mobility at multiple bridge locations and test discrete interface work; increasing modal count without measured residues/phase is not an adequate calibration strategy.


### Numerical precision is a non-degrading physical invariant — 2026-12-17

The user explicitly clarified that physical-engine precision and realistic reproduction are the core purpose of Gameand: precision may be raised, but must not be lowered. This is now a binding engineering rule, not a tuning preference.

- FP64 is the minimum internal precision throughout the complete physical simulation: string/course state, nonlinear hammer/felt contact, material and damping calculations, bridge and soundboard modal states, coupled interface forces/work, and acoustic pressure accumulation.
- Any FP32 conversion is restricted to the final user-selected output encoding boundary. Output conversion must never be reused as simulation state or fed back into the solver.
- Higher precision may be investigated if numerical conditioning, stability, convergence, or physical fidelity justify it. Such changes require dedicated reference and regression tests; they are not assumed to be beneficial merely because the type is wider.
- Throughput improvements must preserve FP64 semantics and physical order/accuracy. Preferred avenues include algorithmic simplification, cache locality, data-oriented layout, allocation removal, safe parallelism, and elimination of redundant calculations.
- Prohibited shortcuts include FP32 internal state, reduced modal order, fewer physical substeps, weakened accuracy thresholds, silent rate/polyphony/quality fallback, or output-level manipulation to hide a defect.
- A machine that cannot render a selected configuration in real time must report that limitation. The user may manually choose a lower sample rate or polyphony; the engine must not lower its internal physical precision.

This rule applies to all future code reviews, benchmarks, architecture decisions, and release gates. A build passing compilation or timing alone is not proof of physical realism or listening acceptance.


### Processor output-boundary audit — 2026-12-17

Inspected the full per-sample render section of `source/PluginProcessor.cpp`. `renderVoiceMix()` returns FP64 acoustic pressure. The templated `processBlockImpl<Sample>` retains that pressure and the pascal-to-full-scale calibration as double, multiplies them in double, and performs the sole host-sample conversion with `static_cast<Sample>` at the final output-buffer assignment. Both JUCE float and double callbacks use this same implementation. No output sample is read back into simulation state. This verifies the processor audio-path boundary, not every DSP source file and not acoustic fidelity. The Windows workflow supports manual dispatch, but no dispatch operation is exposed by the connected GitHub toolset in this session; no build was started or claimed.


### Full production physics-directory precision sweep — 2026-12-17

Inspected all production files in `source/physics/` (MovingBridgeString, PassiveStringBridge, PianoDynamics, PianoHammerFeltCalibration, PianoScale, PianoStringLoss, PianoUnisonTuning, StiffString, CoupledPianoCourse and ModalPiano; headers and implementations). No FP32 declarations, float complex types, float state containers or explicit float casts were found in that directory. All reviewed physical model APIs/state/calculations are double, with complex modal/acoustic quantities represented as `std::complex<double>`. In the plugin/editor entry files, float is limited to the host's float buffer overload and the MIDI normalized-velocity ingress API; both boundaries convert to/from double as already documented. The audit is source-level only and does not prove solver accuracy, acoustic fidelity, or performance. It is recorded as a type-policy compliance result, not a quality pass.


### Correct stale StiffString sample-rate ceiling — 2026-12-17

The full physics-source audit found `StiffString::prepare()` still rejected sample rates above 192000 Hz, inconsistent with the user-selected 384000 Hz maximum and the already-updated coupled/modal path. Raised only this accepted-input ceiling to 384000 Hz and added a high-register 384 kHz prepare/render-finiteness regression (4096 samples). This does not change solver precision or lower model quality. The standalone solver is compiled/tested but is not the active plugin's current voice path. Windows build/CTest has not been run; keep this change pending until CI executes.


### Windows run #399 analysis — 2026-12-17

Run: https://github.com/udjd2772/Gameand/actions/runs/49845568338 (head `6ae039a9810890a5826b53b1ec23f0305b7559ac`). MSVC configure and Standalone/VST3 build passed; 7 of 8 CTest executables passed. `StiffString` high-register 384 kHz prepare/render regression passed. The only failing test was `gameand_processor_render_tests`: six-note render 890.016 ms / RTF 0.890016; twelve-note render 1368.73 ms / RTF 1.36873. The twelve-note benchmark rendered 1 second of 48 kHz audio and exceeded the hard real-time threshold by 36.873%. Single-note diagnostic was 324.056 ms / RTF 0.324056, but multi-note scaling is the blocker. 384 kHz float32 processor diagnostic was finite/non-silent (peak 0.243815); all five selectable rates emitted finite/non-silent output. Sustain and top-register diagnostics also completed. Since CTest failed, subsequent standalone diagnostic steps, artifact upload, and release steps were skipped. Do not label this run successful or acoustically accepted.


### Modal hot-loop reduction attempt — 2026-12-17

After inspecting the failed 12-note benchmark, the coupled-course evaluator was found to accumulate each string-to-bridge modal load twice per mode: once into the bridge right-hand side and once into the diagnostic string-drive total. The source now accumulates all hammer and modal string-drive terms once into the diagnostic total, then adds that aggregate once to the bridge RHS after the modal loop. This is algebraically the same force balance and retains every mode, force, damping term, FP64 operation, and integration substep; only floating-point summation grouping changes. It is intended to remove one dependent scalar accumulation from the innermost modal loop and may improve compiler vectorization. It is an unverified optimization hypothesis until the full Windows physics suite and 6-/12-note timings from run #400 are available.

### Windows Actions #400 — performance candidate rejected by benchmark — 2026-12-17

Inspected the completed Windows job logs for [run #400](https://github.com/udjd2772/Gameand/actions/runs/49855544076), testing source commit `b7d64cd341b1344ff6c37c44ba7b0704ed8effe7`. CMake configure and both Standalone/VST3 builds succeeded. CTest passed 7/8: all physics/unit/integration checks passed, including the 384 kHz StiffString regression. The only failing case was the real JUCE processor render test. Measured timings: 1 note 330.675 ms (RTF .330675), 6 notes 921.277 ms (RTF .921277), 12 notes 1,399.55 ms (RTF 1.39955). The 12-note test requires less than 1,000 ms for approximately one second of audio. The workflow consequently skipped later diagnostics, artifact upload and release publication.

The candidate optimization moved the bridge RHS update out of the modal loop after accumulating the same string-drive terms. It retained all force terms, modal states, FP64 arithmetic and integration substeps. The result does not show a timing win: #399 measured 324.056 / 890.016 / 1,368.73 ms at 1 / 6 / 12 notes, respectively. An earlier run measured 238.95 / 632.402 / 902.294 ms, showing that hosted runner timing can shift materially across the entire workload. The #399/#400 similarity means there is no evidence the accumulation rewrite fixed the scaling issue; the earlier faster run is not a valid proof of improvement either.

Engineering response: keep the hard real-time gate, retain all raw measurements, and profile the two major production costs independently—the per-voice coupled-course solver (three internal substeps and two force evaluations per substep) and the shared 1,083-mode soundboard update/port projection. Do not reduce FP64, modes, substeps, or user-selected polyphony to force a pass. The run produced no artifact and is not a successful or listening-approved build.

### Shared soundboard FP64 structure-of-arrays optimization — Windows run pending

The shared 1,083-mode soundboard hot path has been reorganized from an array-of-structures recurrence into contiguous FP64 structure-of-arrays state and coefficient buffers. Bridge-zone transfer shapes are now stored zone-major, and each requested port is projected as a contiguous reduction across modes. The modal force projection is expressed as an explicit ordered eight-zone sum. The governing recurrence, all 1,083 modes, eight bridge zones, complex Rayleigh radiation coefficients, sample rate, and FP64 state are retained. No model order, physical coefficient, or integration accuracy was reduced. The intended benefit is improved cache locality and MSVC auto-vectorization of the long modal and port-projection loops; this is a hypothesis, not a measured gain. Windows Actions must compile and run the full physics suite, compare the same 1/6/12-note timings, and preserve pressure/port regression results before this change can be accepted.

### Windows Actions #401 and #402 — soundboard storage diagnosis — 2026-12-17

Run [#401](https://github.com/udjd2772/Gameand/actions/runs/49860870959) compiled successfully but passed only 5/8 CTest cases. The modal piano and MIDI/soundboard integration test processes crashed, while the processor performance gate measured 330.405 ms (1 note), 781.364 ms (6 notes), and 1,115.62 ms (12 notes). This led to inspection of `Soundboard` object layout: the 1,083-mode state and multiple large arrays were inline members, creating a large stack-resident object when test fixtures instantiate it. The state was moved into a `std::unique_ptr<Storage>` allocated during `prepare()` (never in the audio render path), with a regression asserting `sizeof(Soundboard) < 16 KiB` and safe reset/render before preparation.

Run [#402](https://github.com/udjd2772/Gameand/actions/runs/49864424587) verified the stack change: MSVC Standalone/VST3 compilation succeeded, both previously crashing tests passed, and the compact-object/pre-prepare-reset regression passed. Overall CTest was 7/8 because the six-note production processor benchmark measured 1,002.87 ms / RTF 1.00287, just above the strict real-time threshold. Single-note timing was 413.749 ms / RTF .413749. Twelve-note timing was not reached because the six-note assertion stopped the test. No artifact was uploaded and no release was published. This run verifies the stack-related test failures are gone but does not meet the full performance gate.

### Fused soundboard modal and bridge-port traversal — 2026-12-17

After #402, inspection of `Soundboard::render()` showed one full pass to advance all retained modes and compute pressure, followed by a separate full pass over the same mode arrays for each requested bridge port. The render path now accumulates requested-port displacement and velocity from each mode's `next` and old displacement during the recurrence pass. The identity is unchanged: displacement uses the newly updated modal coordinate, and velocity uses `(next - oldDisplacement) * sampleRate * shape`, matching the prior post-update projection. All requested zones remain represented, all 1,083 modes and FP64 state are retained, and no approximation or reduced integration is introduced. Source commit: `121d7526a9cc6628dee8a896ca0a65615a756fda`. Windows build, full tests, bridge reciprocity and real-time timings are pending; this is not yet a demonstrated speedup.


### Windows Actions #410 — fused soundboard projection experiment

Source commit `121d7526a9cc6628dee8a896ca0a65615a756fda` fused bridge-port projection into the soundboard modal recurrence traversal. Windows Actions #410 built successfully; 7/8 tests passed. Modal-piano and MIDI/soundboard integration tests passed, but the 12-note real processor render failed at 1,307.12 ms / RTF 1.30712 (one note 358.498 ms; six notes 896.007 ms). No artifact was uploaded. Because the experiment did not establish a real-time improvement and the mode-major inner projection loop may inhibit the contiguous zone-wise reductions' vectorization, it was reverted. The current renderer retains the FP64 SoA state and separate zone-major projection passes. Future optimization must be driven by component-level measurements, not assumed loop-count savings.

### Windows Actions #411 — source restore built, 12-note performance still fails

Actions run [#411](https://github.com/udjd2772/Gameand/actions/runs/49869905610) checked source commit `8c5df24231e2d09c369f985049a45df49a1b5eee`. Windows x64/MSVC Standalone and VST3 compilation succeeded. CTest passed 7/8: string, modal-board, scale, passive-bridge, coupled-course, moving-bridge and MIDI/soundboard integration tests passed. The processor render test failed at twelve notes (1,270.26 ms / RTF 1.27026); one note was 395.001 ms and six notes 880.176 ms. The twelve-note render emitted peak 0.396096 and RMS 0.0666347, so it was not silent, but timing exceeded real time. No artifact/release was produced. Modal and MIDI/soundboard integration tests passed, confirming the stack-storage fix remains effective. Hosted-runner timing varies materially, so this single result is not proof of a source regression.

### Soundboard research audit — instrument-specific structure is missing

A 2026-12-17 literature review of Berthaut et al. (2003, DOI 10.1016/S0003-682X(03)00065-3) and Corradi et al. (2017, DOI 10.1016/j.apacoust.2017.04.010) found that the current clamped orthotropic rectangular Ritz basis omits explicit instrument-specific ribs, bridges, rim/support, crown and manufacturing residual stresses. The literature validates detailed numerical models against experimental modal shapes and bridge point mobility; a generic plate is not a substitute. The current modal frequencies differ from a Suzuki comparison list, but the compared board configurations are not proven identical, so this is a calibration warning rather than a quantitative model-error claim. No hand-tuned frequency patch or arbitrary modal oscillator was added. The next physical-model milestone is a measured modal basis for a specified instrument/configuration or a geometry-informed reduced FE/substructure model, calibrated against complex bridge mobility at multiple positions and validated with held-out data. The current board remains provisional and has not received acoustic acceptance.



## Isolated physics-component profiling harness — 2026-12-17

Base commit: `a7ce6c04b71df8cf5e475522e466b9927f1303b9`. Diagnostic source commit: `c6d415fe28470f9b1dbbef9b9589483e0064f7c4`.

The previous real-time gate measured the complete JUCE `processBlock()` path only. It could not distinguish per-course string/hammer/bridge work from the shared 1,083-mode soundboard work. No production-loop optimization was justified by that aggregate number alone.

Changes:
- Added `tests/processor/PhysicsComponentProfileTests.cpp`.
- Added the `gameand_physics_component_profile_tests` CMake/CTest target.
- The diagnostic prepares 1, 6, and 12 representative three-string courses at 48 kHz and measures one second of course integration separately.
- It records each course's bridge-contact force trace, then independently times the shared soundboard while replaying those traces and requesting the corresponding bridge ports. It verifies the board retains more than 1,000 active modes and that its pressure accumulator remains finite.
- The course values are a representative diagnostic setup, not a calibrated per-key piano parameter set. This is component timing evidence, not acoustic validation.
- No timers or profiling branches were inserted into the production audio callback. No precision, mode count, substep count, sample rate, or polyphony was reduced.

Windows validation:
- Actions Windows Build and Test run #414, ID `49873387890`, commit `c6d415fe28470f9b1dbbef9b9589483e0064f7c4`: in progress at the time of this entry; configure/build/CTest and profiling measurements not yet available.
- Documentation policy run #125, ID `49873387921`: runner reported success.
- The preceding Windows run #413 was cancelled by the subsequent source commit; it is not a valid build result.
- No artifact or release is claimed from this diagnostic change.
- Project judgement remains **FAILED / acoustic acceptance pending**. A timing breakdown, even if measured, does not establish piano realism or user listening acceptance.



## Additional soundboard prestress literature review — 2026-12-17

Reviewed Mamou-Mani, Frelat & Besnainou (2008), “Numerical simulation of a piano soundboard under downbearing,” *JASA* 123(4), 2401–2406, DOI 10.1121/1.2836787 (PubMed: https://pubmed.ncbi.nlm.nih.gov/18397042/).

The paper models string downbearing through prestress theory in a finite-element board that includes ribs, bridges and crown. It compares linear and nonlinear prestress calculations and evaluates modal-frequency and mobility changes, including the role of initial crown.

Engineering consequence: a few manually shifted resonant frequencies cannot stand in for the prestressed tangent stiffness of a crowned, ribbed board. A future instrument-specific board model must represent a defined equilibrium/downbearing state before modal extraction, or consume a measured modal basis whose piano and stringing state are documented. No production source change was made from this literature review.

Documentation commits: `478542dfad96a82ee938950fd1ca9f1366fdfee7` and `ca5c4c0bf648ec31694f3b5781bd4a4a02f472ec`. Their documentation-policy runs #129/#130 were queued at entry time. Windows run #414 remains in progress; no build or profiling result is claimed.


## 병합 충돌 해결 및 FP64 성능 최적화 — 2026-12-17

### 병합 충돌 해결

- PR #4 대상 main은 브랜치보다 두 커밋 앞서 있었으며, 공통 조상 이후 README.md에 후보 빌드 #247 공지 한 건만 추가되어 있었다.
- 작업 브랜치에는 더 최신 후보 #253 공지와 이후의 연구·개발 기록이 존재했다. 오래된 #247 공지를 되살리지 않고 브랜치의 최신 README와 전체 트리를 보존한 병합 커밋 6970b9a613e065c2be34f2fa188ed286f78220df를 생성했다. 부모는 기존 브랜치 헤드 24d0623337f8bb203d8b0cf0e8f092355dc3b530와 당시 main 헤드 7089528e752dc802e30117f4a54b220a12efd141이다.
- 브랜치 ref는 기대 헤드 SHA를 지정한 non-force 업데이트로 이동했다. 이후 GitHub PR #4는 mergeable=true를 반환했고, 상태는 CI 검사 진행 중인 unstable이었다. 이는 충돌이 해결되었다는 뜻이며, PR 자체를 병합했다는 뜻은 아니다.

### 기준 프로파일 — Windows Actions #414

- 실행: https://github.com/udjd2772/Gameand/actions/runs/49873387890
- Windows x64/MSVC Standalone 및 VST3 빌드 성공, CTest 9/9 성공, 진단 아티팩트 업로드 성공. Release 게시 단계는 건너뜀.
- 48 kHz, 48,000 샘플, 3현 코스 기준 독립 프로파일:
  - 1 voice: 코스 109.790 ms, 보드 199.408 ms.
  - 6 voices: 코스 672.847 ms, 보드 291.281 ms.
  - 12 voices: 코스 1,367.630 ms, 보드 446.606 ms.
- 12 voices에서 코스 비용은 voice-sample당 2.37436 μs, 공용 보드 비용은 출력 샘플당 9.30430 μs였다. 이 분리 측정에서는 코스가 더 큰 병목이다.
- 프로파일은 코스들을 독립적으로 실행한 뒤 힘 이력을 보드에 재생하는 방식이다. 실제 폐루프 피드백을 재현하는 end-to-end 수치가 아니며, 악기 음질의 검증도 아니다.

### 정밀도를 보존한 최적화

- source/physics/CoupledPianoCourse.cpp: 각 스트링의 모달-브리지 힘 합산을 네 개의 독립 FP64 누산 경로로 분할하고 고정된 쌍별 합산으로 결합했다. 모든 모드는 오름차순으로 한 번씩 계산하며 모달 힘, 감쇠, 가속도 및 브리지 결합 항은 유지했다.
- source/physics/ModalPiano.cpp: zone-major 브리지 포트 투영을 유지하면서 변위와 속도 합산을 각각 네 개의 독립 FP64 누산 경로로 분할했다. 모든 요청 포트와 1,083개 모드를 유지했다.
- 변경 커밋: 4cc1959a0293c71a26adce2884ce574f992e02f0, c247b227475123a25b65e6e92a8342e746790722.
- FP32 경로로 내부 계산을 이동하지 않았고, 모드 수·서브스텝·샘플레이트·폴리포니를 낮추지 않았다. 누산 순서만 변경되므로 결과의 회귀 및 오차 허용도는 Windows CTest와 프로파일 비교로 확인해야 한다.

### 검증 상태

- 최종 최적화 커밋 c247b227475123a25b65e6e92a8342e746790722의 Windows Actions #418 (49875643957)은 Configure 진행 중으로, 아직 빌드·CTest·새 프로파일 결과를 확인하지 못했다. 선행 코스 변경 #416 (49875627698)도 진행 중이다.
- 따라서 최적화 효과, 실시간 성능 개선, 음향 개선은 아직 입증되지 않았다. 사용자의 청음 승인도 없다. 다음 단계는 #418의 전체 로그와 새 1/6/12 voice 프로파일을 확인하고 기준치와 직접 비교하는 것이다.

## Windows Actions #420/#421 및 자유진동 FP64 경로 — 2026-12-17

- 이전 문단의 #418 진행 중 표시는 이후 #420/#421 결과로 대체한다. #420 (49878037788)은 MSVC Standalone/VST3 빌드는 성공했으나 CTest 8/9였고, 12음 processBlock이 1,100.37 ms(실시간 계수 1.10037)로 실패했다. 같은 소스 SHA의 PR 검사 #421 (49878047861)은 빌드 성공, CTest 9/9, 아티팩트 업로드 및 후보 릴리스 생성에 성공했다. 12음 processBlock은 880.95 ms(0.88095)였다. 이 차이는 실행 환경/부하에 따른 편차 가능성을 보여주므로 한 번의 통과만으로 성능 여유를 확정하지 않는다.
- #421 독립 프로파일(48 kHz, 48,000 samples): 1 voice course 86.286 ms / board 232.647 ms; 6 voices course 519.298 ms / board 361.319 ms; 12 voices course 1,039.46 ms / board 539.083 ms. #414 기준과 비교하면 코스 계산은 개선된 반면 보드 측정은 더 높게 나왔다. 이 프로파일은 분리 측정이며 폐루프 end-to-end 동작을 대체하지 않는다.
- #420의 별도 프로파일은 코스 1,364.6 ms / 보드 625.907 ms(12 voices)였으며, processBlock은 1,100.37 ms였다. 같은 커밋에서도 측정 변동이 커서 결과를 단정하지 않는다.
- source/physics/CoupledPianoCourse.cpp 커밋 a2dd6f82d9629f29a985aecf446771c27f5faff3에서 hammer contact와 damper contact가 모두 없는 자유진동 구간을 별도 FP64 모달 경로로 분리했다. 이 경로는 각 모드의 강성·기본 감쇠·역모달질량·브리지 결합을 모두 계산하고 4-lane 고정 합산을 유지한다. 비활성 해머 felt 형상 및 댐퍼 분기만 모드 루프 밖으로 제거했으며 모드 수, 물리 항, 서브스텝, 샘플레이트, 정밀도를 낮추지 않았다. 접촉이 활성화되면 기존 contact-aware 계산을 그대로 사용한다.
- 새 Windows Actions #422 (49880046849)는 위 커밋을 대상으로 실행 중이며, 빌드·CTest·프로파일 결과는 아직 확인되지 않았다. 문서 정책 실행 #144 (49880046918)는 성공했다.
- #421은 엔지니어링 후보일 뿐 음향 승인 빌드가 아니다. 후보 릴리스도 청음 승인/음악적 사용 승인을 명시적으로 보류한다. 실제 피아노 음색의 물리적 타당성과 사용자의 청음 평가는 여전히 미완료다.

## Windows candidate #424 — 2026-12-17 — CI PASS / NOT LISTENING-APPROVED

- Actions PR validation: [#424 / run 49880263535](https://github.com/udjd2772/Gameand/actions/runs/49880263535); source SHA: `3419874c01aec07acd1ba64e2dea9215bd57619d` on `physics/soundboard-modal-redesign`.
- Windows x64 / MSVC: Standalone and VST3 compiled; **CTest 9/9 passed**; diagnostic artifact uploaded and versioned prerelease published.
- Actual JUCE processor: A4 estimate 441.887 Hz, periodicity 0.998831, peak 0.280905, RMS 0.030139. Six-note render 585.61 ms (RTF 0.58561; repeated diagnostic 0.58643). Twelve-note render 827.338 ms (RTF 0.827338; repeated diagnostic 0.828843). One-note render 296.623 ms (RTF 0.296623).
- Independent 48 kHz / 48,000-sample profile: 1 voice course 75.3338 ms / board 228.928 ms; 6 voices course 451.833 ms / board 359.661 ms; 12 voices course 903.222 ms / board 532.922 ms. At 12 voices this is 1.56809 microseconds per course-sample and 11.1025 microseconds per board output sample. This harness isolates the components and is not a closed-loop timing measurement.
- Relative to baseline #414, 12-voice isolated course time fell from 1,367.630 ms to 903.222 ms (about 34.0%); board time rose from 446.606 ms to 532.922 ms (about 19.3%). The current measured course path remains the larger isolated cost; board cost remains significant. Compare repeated runs because #420/#421 already showed material runner variation.
- The temporal-convergence regression reported relative errors 0.00100766425 at 1x and 0.000201733197 at 2x. Mechanical-only reciprocity/sign and non-negative interface dissipation diagnostics passed. The coupled course/board diagnostics still explicitly say FAILED pending measured residues/full piano validation; the 0.24 J interface-spring check validates only that stored-energy term.
- Output-rate smoke diagnostics covered 44.1/48/96/192/384 kHz in float32 and float64 processor paths. The 384 kHz float32 4,096-sample smoke render took 22.6397 ms; this is not proof of sustained 384 kHz real-time operation or Windows endpoint format negotiation.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49880263535/artifacts/17036884172), 71,560,399 bytes; SHA-256 `88e0a10d8ca2e9d9a1633968363aacbf972052168ebcfc09a0e5c0811c83570e`; expires 2026-12-30.
- Versioned diagnostic prerelease: [candidate-build-424](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-424).
- **Verdict: CI PASS / engineering candidate only.** No acoustic calibration, measured piano soundboard fit, listening approval, or musical-use approval. The benchmark is not a substitute for full physical validation.

## Windows candidate #425 and next soundboard profiling experiment — 2026-12-17

- Actions #425 / run 49883827665, source SHA `f246ee20ee41e9870bb053eeef9818216d37f4d0`, Windows x64/MSVC: Standalone and VST3 compiled; CTest 9/9 passed; all diagnostic steps, artifact upload and versioned PR prerelease succeeded.
- Actual JUCE processor A4 diagnostic repeated the prior signal-path result: peak 0.280905, RMS 0.030139, estimated 441.887 Hz, periodicity 0.998831. Six-note render 456.720 ms (RTF 0.456720); twelve-note render 637.818 ms (RTF 0.637818). These are runner diagnostics, not calibrated SPL or acoustic approval.
- Independent 48 kHz / 48,000-sample profile: 1 voice course 59.175 ms / board 179.553 ms; 6 voices course 382.567 ms / board 257.388 ms; 12 voices course 722.806 ms / board 359.935 ms. At 12 voices, normalized course cost 1.25487 microseconds per voice-sample and board cost 7.49864 microseconds per output sample. This harness isolates the course and board and does not include closed-loop feedback.
- Compared with #424, the 12-voice isolated course time fell from 903.222 to 722.806 ms (about 20.0%), and board time fell from 532.922 to 359.935 ms (about 32.5%). Actual JUCE 12-note render fell from 827.338 to 637.818 ms (about 22.9%). This is one CI runner sample; repeatability and real host callback margin remain to be established.
- #425 output-rate diagnostics produced nonzero float64 peaks at 44.1/48/96/192/384 kHz (0.280737/0.280905/0.281642/0.281851/0.243815). Float32 4,096-sample smoke renders also produced nonzero peaks; they do not demonstrate sustained maximum-rate realtime operation or Windows device negotiation.
- Coupled mechanical/acoustic validation remains explicitly failed/pending: coupled-course and damped course diagnostics are not physically calibrated; the two-way board-port test remains pending measured modal residues and full piano validation. The spring-energy and reciprocity checks cover only their stated mechanical regressions.
- Artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49883827665/artifacts/17039669290), 71,560,495 bytes; SHA-256 `313e009c5937154612058e636c41d5733f55086ddca4f9955cea25070d6bccb4`; expires 2026-12-30. [candidate-build-425](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-425).
- **Verdict: CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.**

A new diagnostic-only test change at `46149c349aca7886475ff0b3245b03b54403f52b` adds a controlled 12-voice soundboard profile with 0/1/4/8 requested reciprocal bridge-port zones. It keeps all 1,083 modes and identical forcing, to isolate the cost of the requested-port projection pass from the modal recurrence. Results are pending a new Windows Actions run; do not infer the outcome before that run completes.



## Elastic felt potential added to the course energy ledger — 2026-12-17

Source commit: `e1b9041bd3c2f83ab5c02cc87fbdcf15e68b5efd`.

### Finding

A source audit of `CoupledPianoCourse::storedEnergyJoules()` found that the per-string felt-contact free-energy expression was added only when `feltHysteresisRatio > 0`. That incorrectly omitted the recoverable elastic felt compression potential for the default non-hereditary case (`epsilon = 0`). The contact force still contains the elastic term `F = F0 u^p`, so its potential `V_f = F0 delta0 u^(p+1)/(p+1)` must be present even when the hereditary memory correction is disabled.

### Change

The complete per-string potential is now included unconditionally:

`V_f = F0 delta0 [u^(p+1)/(p+1) - epsilon u z + epsilon p z^((p+1)/p)/(p+1)]`.

For `epsilon = 0`, this reduces to the required elastic compression potential rather than zero. The state equations, felt force law, integration scheme, modal coefficients, FP64 state, and audio rendering path are unchanged; only the diagnostic stored-energy accounting was corrected.

### Verification status

The existing lossless course energy-range regression now evaluates the corrected complete ledger for the default `epsilon = 0` case. Windows Actions validation for source commit `e1b9041bd3c2f83ab5c02cc87fbdcf15e68b5efd` has been triggered by the source change; build, CTest and the updated energy-range result are **pending**. No physical passivity, full shared-board energy conservation, acoustic calibration, or listening approval is claimed. If the regression fails, investigate the energy balance and integration/coupling terms rather than relaxing its tolerance.


### Build failure and source correction — 2026-12-17

Windows Actions #433 (run 49896982534) configured successfully but failed during MSVC compilation of `CoupledPianoCourse.cpp` at line 596 with C2181 (illegal `else` without matching `if`). The energy-ledger edit had made the old `else if (compression > 0)` fallback unreachable syntactically; the fallback duplicated the elastic potential and was no longer needed. Commit `ceb41fc41e6c4914c5f3ecca26949ec64cebdb46` removes only that obsolete branch. No tests ran in #433 and no artifact was produced. The corrected source requires a fresh Windows build and the energy regression remains unverified.

## Windows Actions #437 failure, #439 repeat validation, and bridge-port projection experiment — 2026-12-17

Source before optimization: `ceb41fc41e6c4914c5f3ecca26949ec64cebdb46`.

- Actions #437 (run `49897972501`) compiled Standalone/VST3 successfully and ran all 9 CTest targets. Eight passed; `gameand_processor_render_tests` failed only the strict 12-note real-time gate: 1,005.87 ms per 1,000 ms render (RTF 1.00587). The same run's six-note RTF was 0.70805. It uploaded no artifact. This is a genuine failed CI run; do not erase it.
- The independent PR validation #439 (run `49898021933`) built the same source tree at docs-only head `9b8857e0314602670c09da176bdb2c33e816609b`. CTest passed 9/9; 12-note RTF was 0.826915 and repeated at 0.826639. A4 estimate was 441.887 Hz with periodicity 0.998831. This confirms runner timing variation can move the strict gate across 1.0; it does not make #437 pass or prove robust CPU headroom.
- #439 artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49898021933/artifacts/17046821471), 71,560,318 bytes, SHA-256 `0c5575880c6f6789b94582635dec09bb9eb32b84ff1803d38ae21bcfd80ecdd6`; release [candidate-build-439](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-439). It remains NOT APPROVED FOR LISTENING.

### Measured bottleneck and source experiment

#437's isolated 12-voice profile measured course integration 1,177.55 ms and shared board 625.303 ms per 48,000 samples. Its 8-zone bridge-port projection was 12.9665 microseconds/output sample, compared with a zero-zone baseline of 4.80060 microseconds. #439's same-source run measured 953.766 ms course, 533.058 ms board, and 11.2128 microseconds/output sample at 8 zones. The difference between these runs reinforces that runner timing is variable; the projection still has a clear zone-count-dependent cost.

Source commit `4b58a9b5c5f2090539b49753d7ea1d7a900f3086` changes only the full-mode bridge-port reduction in `source/physics/ModalPiano.cpp`: displacement and velocity reductions are unrolled into four independent FP64 accumulators, with every active soundboard mode retained. No modal count, coefficient, state precision, integration step, or physical force is changed. The summation order changes, so numerical regressions must be checked. Windows Actions #440/#441 are the required validation for this experiment; results are pending at the time of this entry. If accuracy checks or repeatable performance do not improve, revert the experiment rather than keep it on speculation.

The lossless coupled-course and board-port diagnostic labels remain explicitly pending broader physical validation; CTest pass does not establish global energy conservation, calibrated acoustic radiation, or piano realism.


## Windows Actions #440 / #443 — four-lane port projection experiment — 2026-12-17

Source experiment: `4b58a9b5c5f2090539b49753d7ea1d7a900f3086` in `source/physics/ModalPiano.cpp`. The bridge-port displacement and velocity projections use four independent FP64 accumulation lanes and a scalar tail. Every active mode remains included (1,083 soundboard modes); state precision, physical coefficients, integration step, and coupling forces were not reduced or changed. This changes summation order, so the measurements below are accompanied by the existing regression suite rather than treated as bitwise equivalence.

- Windows x64 / MSVC Standalone and VST3 builds succeeded in Actions [#440](https://github.com/udjd2772/Gameand/actions/runs/49899996599) and [#443](https://github.com/udjd2772/Gameand/actions/runs/49900281716). Both runs passed CTest **9/9**. #441 was cancelled during configure and is not a source failure.
- The actual JUCE processor diagnostics were stable in signal characteristics: A4 estimate 441.887 Hz, periodicity 0.998831, peak 0.280905, RMS 0.030139. In #440, six-note RTF was 0.5490 and twelve-note RTF 0.7644 (repeat 0.7613). In #443, six-note RTF was 0.5955 and twelve-note RTF 0.8409. These are hosted-runner diagnostics; runner variation is material and they do not prove robust production callback headroom.
- Isolated 12-voice / 48 kHz / 48,000-sample profile in #440: course 950.710 ms; shared board 430.505 ms; 8-zone projection 8.87518 microseconds/output sample. Relative to #439's 11.2128 microseconds, this run is about 20.8% lower. However #443 measured 9.40485 microseconds at 8 zones, so the gain is not yet a repeatably isolated 20.8% improvement. The 0-zone baseline was 3.95340 microseconds in #440 and 3.98512 in #443.
- The four-lane source experiment is retained as a measured candidate, not declared a proven optimization. Next work must repeat identical-source profiles and compare 0/1/4/8-zone slopes, inspect compiler output/vectorization, and check summation residuals against a higher-precision/reference reduction. Revert if repeatable improvement or numerical tolerance cannot be demonstrated.
- #443 artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49900281716/artifacts/17045109469), 71,562,380 bytes; uploaded ZIP SHA-256 `0944aefcfcad8290e545de85fdcca569e4b0c99ab686ea49f5281d69564e2389`. Versioned prerelease: [candidate-build-443](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-443).
- #440 artifact: [Gameand-Windows-x64.zip](https://github.com/udjd2772/Gameand/actions/runs/49899996599/artifacts/17046263970), 71,562,429 bytes; uploaded ZIP SHA-256 `60d639df7ace40d5b3d73db5e6b1d49bcb29da956aefaa03e795703776c8acf0`. The artifacts are diagnostic candidates only.
- Physical-validation warnings remain unchanged: coupled-course and two-way board-port diagnostics still print FAILED/pending physical-calibration labels; the 0.0322735 Pa peak / 0.0025969 Pa RMS at 1.5 m uses provisional board geometry and is not calibrated SPL. CTest pass does not establish global discrete-time energy conservation, a measured piano-board fit, acoustic realism, or user listening approval.

**Verdict: Windows CI PASS for #440/#443; NOT APPROVED FOR LISTENING OR MUSICAL USE.**


## Higher-precision bridge-port reduction regression — 2026-12-17

Test commit `4be9af587c9b7e70ddb20a7bac867c9c1425aa68` changes only `tests/physics/ModalPianoTests.cpp`: the independent expected first-sample displacement for the full 1,083-mode bridge port is now accumulated in Neumaier-compensated FP64 before comparison with the production FP64 four-lane reduction. This avoids validating the optimized sum against a reference that uses the same FP64 summation precision/order. The physical model and rendered audio are unchanged.

Windows PR Actions [#447](https://github.com/udjd2772/Gameand/actions/runs/49902875685) is running against this test commit. At the time of this entry, configure succeeded and Standalone/VST3 compilation was in progress; CTest, diagnostics, and artifact status remain pending. Documentation-policy check [#201](https://github.com/udjd2772/Gameand/actions/runs/49902875526) passed. Do not claim the new regression passes until #447 completes.


### Run scheduling correction — Windows test build #447 / #446

PR validation [#447](https://github.com/udjd2772/Gameand/actions/runs/49902875685) was cancelled during the build when newer commits arrived on the branch; it did not reach CTest and is not a source failure. The push-triggered Windows run [#446](https://github.com/udjd2772/Gameand/actions/runs/49902865314), on the same test commit `4be9af587c9b7e70ddb20a7bac867c9c1425aa68`, remains in progress after configure and while building Standalone/VST3. CTest and the long-double regression result are still pending.


### MSVC reference-precision correction — 2026-12-17

A platform audit caught that MSVC implements long double with the same precision as double. The initial test-only reference update therefore did not provide the intended extra precision on the required Windows compiler. Before treating it as validated, commit `eb4b7296af523a33e593da2d92e34d7eb5b7447a` replaces it with a Neumaier-compensated FP64 reference sum, which reduces accumulation error without relying on extended long-double support. This remains a test-only change. The previous build run #446 targets the earlier long-double test commit and is not sufficient to validate this correction; a new Windows run for the compensated version is required.


### Port velocity reduction regression added — 2026-12-17

Test commit `cc33c7c4a58e3bb1cb979376888b103f622ab556` extends the independent compensated full-bank impulse check to both port outputs. For the first impulse sample, the velocity reference is derived from the displacement reference multiplied by the sample rate; the test now verifies displacement and velocity separately at a relative tolerance of 1e-10 (with absolute floors). This specifically covers the four-lane velocity reduction as well as the displacement reduction. The test remains pending a completed Windows run.


## Windows verification of compensated port regression — #455 and repeat #457 — 2026-12-17

The corrected test commit `cc33c7c4a58e3bb1cb979376888b103f622ab556` was validated by Windows x64/MSVC run [#455](https://github.com/udjd2772/Gameand/actions/runs/49903723915): Standalone and VST3 built successfully, CTest passed 9/9, and the full-modal bridge displacement and velocity checks passed. The run's 12-note actual JUCE render was 607.107 ms per 1 s audio (RTF 0.6071); six-note RTF was 0.4410. A4 estimate 441.887 Hz, periodicity 0.998831. The Windows ZIP artifact is [#455](https://github.com/udjd2772/Gameand/actions/runs/49903723915/artifacts/17050255318), 71,562,387 bytes, SHA-256 `1da69e404826d5afebf05292f3e4540b1829bc748025a1153d554a8588788c17`.

PR validation [#457](https://github.com/udjd2772/Gameand/actions/runs/49903781658), on docs-only head `3fa7dee0066d3cb7978a5472c3cd199abd104b97` with identical engine/test source, also passed Windows build and CTest 9/9 and published [candidate-build-457](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-457). Its 12-note RTF was 0.9218 (repeat 0.9250), six-note RTF 0.6605. However its 8-zone isolated projection measured 10.5041 µs/output sample versus 7.42383 in #455; its 0-zone result was 4.85174 versus 3.28036. This spread on identical source demonstrates substantial hosted-runner noise. Therefore the four-lane reduction's apparent speedup is not yet repeatably established; do not report a fixed percentage improvement. Preserve the implementation only provisionally pending same-runner controlled A/B or repeated interleaved baseline/experiment trials.

#455's full profile at 12 voices: course 697.567 ms, board 344.917 ms, 8-zone projection 7.42383 µs/sample. #457: course 1,183.06 ms, board 502.972 ms, 8-zone projection 10.5041 µs/sample. These isolated measurements are not the real-time callback budget.

Both runs include diagnostic labels explicitly stating coupled-course / bridge / acoustic physical validation remains FAILED or pending final acceptance. #455's actual JUCE MIDI diagnostic also carries "FAILED pending final acceptance"; CI pass must not be read as acoustic approval. Pressure output remains provisional (0.0322735 Pa peak, 0.0025969 Pa RMS at 1.5 m) and is not calibrated SPL. No global discrete-time energy proof or user listening approval exists.

**Verdict: Windows CI PASS for #455/#457; numerical projection regression passes; performance gain remains inconclusive; NOT APPROVED FOR LISTENING.**


## Projection benchmark methodology revision — 2026-12-17

The #455/#457 same-source comparison showed large runner variation, so the one-shot 0/1/4/8-zone profile was not sufficiently controlled. Test commit `5ada1d374ba1e469c0d1d4c85af0f1f355a76daf` replaces the single pass with three warmed trials per zone count, rotates the zone-count order between rounds, and reports median/min/max rather than one elapsed time. Each trial uses a fresh 1,083-mode board, 4,096 untimed warm-up samples, then 48,000 timed samples with the same deterministic 12-voice bridge-force pattern. The engine implementation, FP64 modal state, coefficients and output path are unchanged.

A source-level escaped-newline typo in the first benchmark commit was corrected immediately in `e57a74b548fa06be9598c2aef7cdecdeb506bae0`. Windows run #460 targets the first commit and is not authoritative for the corrected source; Windows run #462 targets the corrected source and is pending. Do not claim benchmark results until #462 finishes.


## Production course–soundboard coupling audit — 2026-12-17

Source audit commit `4ee1ec10fad68f9ff978bcbb90b08112be5db774` adds `docs/PRODUCTION_COUPLING_AUDIT_2026-12-17.md`. The audit traces `GameandAudioProcessor::renderVoiceMix()`, `Soundboard::render()`, `CoupledPianoCourse::evaluate()` and `renderOneSample()`. It confirms that the active production path routes equal-and-opposite interface forces but holds the previous soundboard port state throughout the course's multiple internal substeps; the shared soundboard advances only after all courses. This is staggered sample-held coupling, not a simultaneous discrete-time energy-conserving solve.

The local course energy ledger includes its held interface-spring potential but not the shared board's modal energy and exact discrete interface work. Thus it cannot prove global production energy balance. The new audit specifies a measured energy/work ledger, scale-aware residual checks, substep/sample-rate convergence, and single-course → two-zone → chord test progression. A passive discrete-time mobility interconnection or monolithic solve is the redesign direction, but solver selection is deferred until residuals and conditioning are measured.

This is documentation/source-trace work only; no DSP source, FP64 state, modal count, or rendered audio was changed. The corrected warmed/repeated projection benchmark remains pending Windows Actions #462/#464 at the time of this entry. No acoustic or listening approval is claimed.


## Corrected repeated projection benchmark and audit build — 2026-12-17

The corrected warmed/repeated benchmark source `e57a74b548fa06be9598c2aef7cdecdeb506bae0` passed Windows x64/MSVC in [Actions #462](https://github.com/udjd2772/Gameand/actions/runs/49906577111): Standalone/VST3 built and CTest 9/9 passed. Three warmed trials per zone count (4,096 warm-up samples and 48,000 timed samples per trial, rotated order) yielded medians 4.15371, 4.85305, 6.92258, and 9.69051 µs/output sample for 0/1/4/8 zones respectively. The 8-zone trial range was 9.68954–9.72360 µs/sample. This indicates the repeated measurement itself is stable within that run, but does not prove an optimization speedup because no same-runner serial baseline was collected. Artifact: [#462 ZIP](https://github.com/udjd2772/Gameand/actions/runs/49906577111/artifacts/17048443192), 71,562,559 bytes, SHA-256 `8787987eb7d42e23e53ab910bddf01c62350cf21b8e14d867ccd298d945f5e55`.

The production coupling audit and docs commit `72b5baad26b83143b1712a78dddbb0873170a734` passed [Windows Actions #467](https://github.com/udjd2772/Gameand/actions/runs/49907531473): Standalone/VST3 and CTest 9/9. Actual JUCE MIDI render: 12-note RTF 0.763513 (repeat 0.762220), six-note 0.5464, A4 441.887 Hz, periodicity 0.998831. Repeated projection medians for 0/1/4/8 zones were 3.95258/4.58412/6.57468/8.90733 µs/sample; 8-zone range 8.884–8.969 µs/sample. The difference between #462 and #467 remains exposed as runner allocation variance; do not claim a fixed percentage gain without interleaved same-runner baseline/experiment runs.

#467 artifact: [ZIP](https://github.com/udjd2772/Gameand/actions/runs/49907531473/artifacts/17050627806), 71,562,379 bytes, SHA-256 `c95c1b2b02bcfac19e7584b928a84de0b53c83e5a9613795877117d36a1343d7`; [candidate-build-467](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-467). Diagnostics continue to mark physical/acoustic acceptance as failed or pending; the 0.0322735 Pa peak / 0.0025969 Pa RMS pressure result is provisional and not calibrated SPL. No listening approval exists.

The full production coupling audit remains: reciprocal force signs alone do not prove discrete energy conservation when course substeps hold a stale board port and the board advances after all courses. Next work is an explicit combined course+board energy/work ledger, scale-aware residual and substep convergence tests, followed by a passive discrete-time coupling redesign. No DSP or physical parameters changed in these audit/benchmark documentation updates.


## Full soundboard modal-energy diagnostic added — 2026-12-17

Source/test commits `efa0bc21c34098f869dac0c7ec67f719e57df431`, `3f1cf2ebdd3a08b6ed4ed2262ed4f54e673a73cb`, and `23c7719ffdccfb2394b64939fd7ad3b02e320588` add `Soundboard::modalEnergyDiagnosticJoules()`. It traverses the complete active modal bank in FP64 and reports the mechanical proxy Σ[0.5 m v² + 0.5 m ω² q²], with velocity estimated from the recurrence's backward difference. Tests verify zero energy after prepare/reset, positive finite energy after force excitation, and zero after reset.

This is deliberately named and documented as a diagnostic proxy, not an exact invariant of the damped second-order recurrence. It does not yet include a discrete recurrence-consistent energy correction, radiation/damping work, or the course/board interface work. It is an enabling measurement API, not a claim that the coupled system now conserves energy. It does not modify audio rendering, recurrence coefficients, FP64 precision, or the 1,083-mode bank. Windows x64/MSVC validation is pending.


## Shared-board bridge reaction changed to a substep-integrated sample average — 2026-12-17

Source/test commits:
- `b6803aa936963be444c7afcd559e708802321332`: add the sample-average interface reaction API to `CoupledPianoCourse`.
- `91170af9fc19ae91fbf80203f6bc2e1a5d897d5e`: integrate the spring/dashpot reaction over every internal substep using trapezoidal quadrature and expose its output-sample average.
- `0b1724d5d2f2b0d58998afb02d74f1e6f1e46de4`: send that sample-average reaction, rather than only the final substep's instantaneous force, to the once-per-sample shared soundboard.
- `d8f91984d315633fbbf2fb3df41b62b575373cf4`: add an external-port regression requiring a finite positive substep-integrated reaction.

For each course output sample, the model now accumulates `0.5 * (F_start + F_end) * dt_substep` across its internal substeps and divides by the full output-sample duration. The resulting force has the same integrated impulse as the trapezoidal substep force history. This is a more faithful temporal reduction when the shared board consumes one force value per output sample; it avoids discarding all but the last substep's force sample. The existing instantaneous force getter remains available for diagnostics.

This is a targeted coupling correction, not a complete energy-conserving interconnection. The external board displacement/velocity is still held during the course's internal substeps, and the shared board still advances after all courses. The force average alone does not prove work conjugacy or global passivity; the next gate remains a measured course+board energy/work residual with interface power quadrature and substep/sample-rate convergence. No modal count, material parameter, integration precision, or output gain was reduced. Course and soundboard state remain FP64; all 1,083 board modes remain active.

Windows x64/MSVC validation for final source/test head `d8f91984d315633fbbf2fb3df41b62b575373cf4` is pending Actions #477 (run `49911307246`). Earlier source-triggered runs #474 and #475 were cancelled by subsequent commits; they are not test failures. The preceding candidate #473 (run `49909671489`, source `29cd3a945fcb50db15baf24513934aba6d4ef0a5`) passed Windows Standalone/VST3 and CTest 9/9, but that build predates this force-averaging change. Candidate #473 is explicitly not approved for listening: 12-note RTF was 0.6095 and the JUCE diagnostic itself retains its pending-final-acceptance label. Artifact: [#473 Windows ZIP](https://github.com/udjd2772/Gameand/actions/runs/49909671489/artifacts/17052185699), uploaded ZIP digest `c7ea1043203113e7f1ac857044c34547a92de8b92e737d10ec769719c7f3dcfa`; release [candidate-build-473](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-473).

**Current verdict: source change implemented; final Windows build/test pending; no global energy-conservation, acoustic-calibration, or listening approval claimed.**


## Windows #477 regression failure and test-fixture correction — 2026-12-17

- Run: [#477](https://github.com/udjd2772/Gameand/actions/runs/49911307246)
- Tested source: `d8f91984d315633fbbf2fb3df41b62b575373cf4`
- Windows MSVC compilation: passed for Standalone, VST3 and test executables.
- CTest: **8/9 passed; `gameand_coupled_piano_course_tests` failed**. No artifact was published.

Root cause was in the newly added regression setup, not yet evidence of a production force-integration defect: the test called `setExternalBoardPortState()` and then `strike()`; `strike()` intentionally calls `reset()`, which clears `externalBoardPortActive`. The test therefore measured a course without the external port and got a zero interface reaction. Corrected order is now strike first, then establish the external port state. The test was not weakened and the production algorithm was not altered by this correction.

Correction commit: `6f21169cc20266bfe673a0250bb05fe98e78c456`. Windows validation for this correction is pending the next Actions run. Earlier #477 output also showed 12-note JUCE processor RTF 0.94029 (one diagnostic run) and component profile board cost increasing from 5.45 to 10.57 µs/output sample between one and twelve voices; these are runner-specific diagnostic observations, not a controlled performance comparison or acceptance result.

**Verdict:** #477 is a failed test run; the added regression fixture had a lifecycle-order bug. The force-average production change remains unvalidated until the corrected regression passes Windows CTest. No listening, physical passivity, global energy conservation, or acoustic acceptance is claimed.


## Corrected external-port regression and full Windows validation — Actions #483 — 2026-12-17

The corrected source/test head `d0113906613b08fa12c049e88b70cefeede930b9` passed Windows x64/MSVC in [Actions #483](https://github.com/udjd2772/Gameand/actions/runs/49913050134). Standalone and VST3 compilation passed; physics unit tests passed; shared-hammer coupled-course, isolated moving-bridge, deterministic A4 contact/bridge, and actual JUCE processor MIDI-render diagnostic steps all completed successfully. Artifact collection and upload succeeded, and the PR diagnostic release [candidate-build-483](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-483) was published. Documentation policy [#280](https://github.com/udjd2772/Gameand/actions/runs/49913050514) also passed.

Artifact ID `17051739004`, 71,562,829 bytes, GitHub artifact digest `sha256:d5ab03a50dd2e1cb33e916aba822968e36fd2aec71a72b095a8b0372e8f08941`. Release ZIP digest: `sha256:2c77d7383295c0dad4f2fb8b0758c9efde2275059fc7f9f6b5d7a38e86ece3f3`. The release is explicitly marked **NOT APPROVED FOR LISTENING OR MUSICAL USE**.

This run verifies the sample-averaged external bridge reaction and the corrected regression fixture on Windows. It does not establish global course-plus-board energy conservation, passive simultaneous coupling, measured soundboard/acoustic calibration, or user listening acceptance. The sample-held port remains a known architecture limitation. The next required implementation gate is a discrete-time, sign-consistent global energy/work ledger with separate course/board energy, interface work on both sides, damping/radiation losses, and substep/sample-rate convergence. Only after measuring its residual should a synchronized monolithic or passive discrete-time mobility interconnection be selected. Keep FP64 and all 1,083 active soundboard modes; do not weaken the physical model or quality settings.

Detailed record: [WINDOWS_VALIDATION_2026-12-17_483.md](WINDOWS_VALIDATION_2026-12-17_483.md).

**Verdict: Windows build/test PASS for `d011390`; physical/acoustic acceptance remains NOT APPROVED.**


## Shared-board discrete-time energy ledger design — 2026-12-17

Inspected the actual production implementation at source baseline `0d937360e08467c4f9c4abdc55810be4d5a012c1`, including `CoupledPianoCourse::renderOneSample()`, `CoupledPianoCourse::storedEnergyJoules()`, `Soundboard::render()`, and `Soundboard::modalEnergyDiagnosticJoules()`. The production path is confirmed to be sample-held/partitioned: each course advances its internal substeps against a held external board displacement/velocity; course bridge-contact force is trapezoidally averaged over the output sample; the shared board advances once afterward. Thus the existing force averaging is a useful correction, but it is not a synchronized port solve.

The course energy getter includes its own string/bridge/hammer and contact terms, while its external board displacement is imposed. The board diagnostic uses a backward-difference velocity proxy and explicitly is not the recurrence's exact discrete energy invariant. Adding these two numbers cannot establish a global energy/work balance. The interface dashpot's `c*v_relative^2` is a valid local non-negative loss diagnostic, but does not close the spring-port work identity.

Added [SHARED_BOARD_PORT_ENERGY_LEDGER_DESIGN_2026-12-17.md](SHARED_BOARD_PORT_ENERGY_LEDGER_DESIGN_2026-12-17.md): explicit port force/velocity sign convention, discrete ledger terms, synchronized monolithic versus passive discrete-time interconnection candidates, and single-course/two-zone/multi-note/convergence regression matrix. It records an implementation sequence and acceptance boundary. **This is documentation/design only; no source behavior or engine precision changed.**

Windows Actions #486 (run `49915147264`) completed successfully on docs head `0d937360e08467c4f9c4abdc55810be4d5a012c1`; this is the same engine source baseline already validated by #483, with documentation-only commits. Documentation policy #288 also passed. Neither run validates a new engine implementation because none was changed in this step.

**Verdict: design audit documented; discrete energy ledger and synchronized coupling remain unimplemented. No global passivity, acoustic calibration, or listening approval is claimed.**


## Recurrence-consistent soundboard modal storage diagnostic — 2026-12-17

Implemented a new read-only `Soundboard::modalDiscreteStorageDiagnosticJoules()` alongside the pre-existing backward-difference mechanical-energy proxy. For each damped modal recurrence
`q[n+1] = 2 r cos(phi) q[n] - r^2 q[n-1]`, the diagnostic evaluates the positive quadratic storage
`S[n] = q[n]^2 + r^2 q[n-1]^2 - 2 r cos(phi) q[n] q[n-1]`, scaled by `0.5 m omega^2 / sin(phi)^2`. Under free decay this storage obeys `S[n+1] = r^2 S[n]` exactly in real arithmetic. It uses the actual stored recurrence coefficient, radius and FP64 state for all active modes.

The new value is deliberately a **state-storage diagnostic only**. It does not accumulate external force work, damping work, radiation work, or course/board interface work; it is not a complete global energy ledger and is not a claim of calibrated acoustic joules. The old diagnostic remains unchanged for compatibility.

Added a regression in `tests/physics/ModalPianoTests.cpp`: after a force excitation, the full 1,083-mode recurrence storage must be finite and positive, then strictly decrease over 128 unforced samples, and return to zero after reset. No precision, mode count, recurrence coefficient, or audio rendering behavior was reduced or altered.

Commits: `42939f196e4b5b2db8ea20825e3d76fd1a11f655` (API), `911f6e2dde7dbeeaf18afaa20710aaecebe6650d` (implementation), `b5df7561e1d06cb2dff4212a736f1a77bf02f778` (regression). Windows Actions #494 (run `49919250405`) is queued for the final code/test head; #493/#492 are earlier intermediate commits and must not be treated as validation of the final test commit. Final acceptance awaits #494.

**Verdict: recurrence-storage diagnostic and regression implemented; Windows build/test pending; forced-work balance, global coupling passivity, acoustic calibration and listening acceptance remain open.**

## Opt-in recurrence work ledger and Windows regression recovery — 2026-12-17

The initial forced-work extension evaluated recurrence storage/work terms for every active board mode on every rendered sample. Windows run #503/#504 exposed a real-time regression in the six-note JUCE render (about 1.032 s to render 1.000 s at 48 kHz), so that implementation was not accepted as a production audio-path change. The ledger is now explicitly opt-in via `Soundboard::setDiscreteEnergyLedgerEnabled(true)`; it remains disabled by default, and the dedicated ledger regression enables it explicitly. This removes the extra per-mode square-root/division and energy-accounting work from normal rendering without reducing FP64 precision, changing the modal recurrence, or removing any of the 1,083 board modes.

Windows x64/MSVC Actions [#507](https://github.com/udjd2772/Gameand/actions/runs/49923255200) on source head `ba969afa450aaf6bde2c1897bf033aa329638257` completed successfully: Standalone/VST3 build, CTest **9/9**, all diagnostic executables, and Windows artifact upload. The full 48 kHz processor render reported six-note RTF 0.442788 and twelve-note RTF 0.607959; the processor's A4 estimate was 441.785 Hz with periodicity 0.998846. The component profile reported a 12-voice isolated course+board sum of 1,092.72 ms per 48,000-sample second, and the 8-zone board projection median was 7.79696 µs/output sample. These are hosted-runner measurements, not guaranteed device performance or an acoustic-quality metric.

The diagnostics themselves retain explicit failure/pending-acceptance labels: lossless coupled-course, damped coupled-course calibration, two-way bridge/soundboard calibration, moving-bridge full-piano validation, and actual JUCE MIDI-render final acceptance are **not accepted** merely because their diagnostic executables exited successfully. The MIDI render printed peak 0.280964, RMS 0.0296588, estimated A4 441.785 Hz and periodicity 0.998846, but this does not demonstrate a convincing piano sound or measured-piano calibration.

Uploaded artifact: [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49923255200/artifacts/17056007777), 71,564,550 bytes, SHA-256 `916325a6a01e0f974238b76dddd6727018e4704092b6c46dd0b9fefadfe11761`, retention through 2026-12-30. It is a CI diagnostic artifact, not a listening release.

**Verdict: Windows compile/tests pass and the opt-in ledger avoids the previous real-time regression; global course/board passivity, calibrated piano acoustics, and listening approval remain open.**


## Sparse bridge-force zones and superposition regression — Windows Actions #519 — 2026-12-17

Source head `822d9f6d74b8d4b406e8d1e1966e6825f365aa34` passed the Windows x64/MSVC Standalone/VST3 build and CTest **9/9** in [Actions #519](https://github.com/udjd2772/Gameand/actions/runs/49932688346). The multi-zone regression compares a board driven simultaneously at two distinct bridge zones with the sum of two independently driven boards, checking radiated pressure and bridge displacement/velocity at both ports. The cancellation-safe relative scale is based on the sum of magnitudes of the independent responses, preventing near-cancellation from producing an artificially tiny tolerance. The test passed.

The source optimization uses an 8-bit pending-force-zone mask and enumerates only zones receiving a nonzero submitted force before traversing the complete active modal bank. It does **not** truncate modes, change modal recurrence, reduce FP64 precision, or omit contributions from active zones. The requested bridge-port projections remain full 1,083-mode reductions.

Measured in this hosted Windows runner:
- Actual JUCE 12-note render: 976.561 ms for the approximately 1-second test segment, RTF **0.976561** (under 1.0, but close to the threshold); a repeated diagnostic invocation reported 980.302 ms / 0.980302.
- Six-note render: 665.066 ms / RTF 0.665066 (repeat 657.916 ms / 0.657916).
- 12-voice isolated course + board profile: 1,806.59 ms per 48,000-sample second; board portion 632.502 ms. This component-isolated profile is not the same measurement as the processor's actual render.
- Soundboard port projection at eight requested zones: median 631.512 ms per 48,000 samples, or 13.1565 microseconds/sample; three-trial range 627.868–694.319 ms.

The sparse-force optimization substantially improves the processor's measured 12-note render versus the earlier #513 result (RTF 1.1895), but the #519 result has limited headroom and hosted-runner variability. Do not interpret one pass just below 1.0 as robust 384 kHz/maximum-polyphony capability or a device guarantee. The 1,083-mode bank and FP64 path remain intact.

The MIDI diagnostic reports peak 0.280964, RMS 0.0296588, A4 estimate 441.785 Hz and periodicity 0.998846. It still labels final JUCE MIDI acceptance **FAILED pending final acceptance**. Coupled-course lossless energy conservation, damped physical calibration, two-way bridge/soundboard calibration and moving-bridge full-piano validation also remain explicitly pending/failed. CTest 9/9 means coded regressions passed; it does not establish physical calibration, acoustic realism, or user listening approval.

Windows artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49932688346/artifacts/17060608349), ID `17060608349`, 71,565,402 bytes, SHA-256 `a44539fb7e6e4dc48466182a5c14f54d7e10f7237d069ec3de44245f0929b3b4`, 14-day retention.

**Verdict: Windows build and coded tests PASS; sparse multi-zone superposition regression PASS; 12-note real-time diagnostic narrowly PASS on this runner; physical/acoustic calibration and listening approval remain NOT ACCEPTED.**


## Bridge projection cache warning cleanup and Windows Actions #535 — 2026-12-17

Source commit `ea7a361b9e3809853e29062062349ff2dc596ba0` makes the already range-safe eight-bit bridge-port mask assignment explicit with `static_cast<std::uint8_t>`. This is a type-warning cleanup only; it does not change the mask's valid 0–255 value, bridge projection equations, modal state, or numerical precision. The previous MSVC C4244 warning at ModalPiano.cpp line 687 is absent from the #535 build log.

Windows x64/MSVC [Actions #535](https://github.com/udjd2772/Gameand/actions/runs/49936976186) completed successfully: Standalone/VST3 build, CTest **9/9**, diagnostic suite, and Windows artifact upload. Actual JUCE MIDI render measured 6-note RTF **0.494330** (repeat 0.493934) and 12-note RTF **0.714926** (repeat 0.718395). A4 diagnostic remains 441.785 Hz with periodicity 0.998846. Soundboard port projection profile: 0/1/4/8 requested zones = 5.64755/5.96805/6.91261/8.13379 microseconds per output sample; all 1,083 board modes are retained. These hosted-runner measurements are not device guarantees.

Windows artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49936976186/artifacts/17064140764), ID `17064140764`, 71,565,089 bytes, SHA-256 `4be62cb388d5701a94fce6756e7423894d13223191812bd2f037c58b5a32124b`, expires 2026-12-31.

The diagnostics still explicitly mark coupled-course energy conservation, damped physical calibration, two-way bridge/soundboard measured calibration, moving-bridge full-piano validation, and final JUCE MIDI acceptance as failed/pending. CTest 9/9 is coded-regression success only; this build is not acoustically calibrated or approved for listening.

**Verdict: explicit mask conversion warning cleanup PASS; Windows build and coded tests PASS; 12-note realtime diagnostic PASS on this runner; physical/acoustic acceptance remains NOT ACCEPTED.**


## Hammer contact-separation correction and Windows candidate #543 — 2026-12-17

The intermediate source head `a358078474e3952d1d00dcda20bbdc3eee544162` built successfully but failed the physics test step in Windows runs [49940529247](https://github.com/udjd2772/Gameand/actions/runs/49940529247) and [49940521507](https://github.com/udjd2772/Gameand/actions/runs/49940521507). The failure was not relabelled as a pass. The subsequent commit `7425db9e73675a4f45c3675378e564d565b72a06` changes hammer-separation detection to use the contact-force transition.

Windows x64/MSVC run [49942020431](https://github.com/udjd2772/Gameand/actions/runs/49942020431) passed Standalone/VST3 compilation, CTest **9/9**, and the diagnostic executables. Candidate [#543](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-543) was published as a diagnostic prerelease. Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49942020431/artifacts/17065702209) is 71,565,039 bytes, SHA-256 `43b9ea75baf0e86893178a3b723edb852eab88bc5d5fe5f37ce404c96a4ec0d0`, with expiry 2026-12-31.

The latest actual JUCE render diagnostics are A4 estimate 441.785 Hz, periodicity 0.998846, peak 0.280964 and RMS 0.0296588. Six-note and twelve-note RTF were 0.601545 and 0.818438. The 1,083-mode board projection cost for 0/1/4/8 requested zones was 6.87457/7.26565/8.36788/9.92844 microseconds per output sample. These are hosted-runner diagnostics, not acoustic calibration, user listening approval, or hardware guarantees. All internal mechanics/DSP remain FP64 and all 1,083 board modes remain active.

The diagnostics still explicitly classify lossless coupled-course validation, damped physical calibration, two-way bridge/soundboard calibration, moving-bridge full-piano validation and final JUCE MIDI acceptance as failed/pending. The production shared-board interface remains sample-held and staggered. The next engineering gate is an allocation-free production-port ledger and a synchronized one-course/one-board reference step, followed by two-zone and multi-note residual/convergence tests. Do not claim global passivity or acoustic success before those gates and explicit listening review.

**Verdict: Windows CI PASS / NOT APPROVED FOR LISTENING OR MUSICAL USE.**


## Candidate #619 — isolated Windows render gate and reciprocal-port diagnostics — 2026-12-17

Source `1830e046c6297d206091a56f341dce3a31ba1631` built Standalone and VST3 on Windows x64/MSVC. Actions #619 passed CTest 9/9 in 60.28 s. The JUCE processBlock six-/twelve-note real-time factors were 0.624745 and 0.921349 with the hard <1.0 thresholds unchanged and the benchmark serialized against other CPU-heavy tests. A4 periodicity was 0.998846 at 441.785 Hz. The 12-voice component profile for 48,000 samples was 1,069.7 ms course and 621.26 ms board with all 1,083 soundboard modes active.

This candidate demonstrates a successful Windows build and the recorded performance gates only. It is not acoustically calibrated or approved for listening. The production course/board port remains staggered: held board state is consumed by the course and the course's sample-average force is submitted to the board for its once-per-sample update. The board's exact recurrence work is conjugate to a discrete-gradient velocity, not automatically to the instantaneous modal velocity projection. The existing partitioned work residual around 2.6414e-05 J must not be described as a conservation pass or as a proven energy leak.

The new regression records same-sample RMS/max differences between these two port-velocity definitions through the actual course and full soundboard APIs at 1x/2x/4x. It is diagnostic only and leaves the production path unchanged pending an independently derived synchronized coupling map.

## Windows Actions #622 — production port-velocity observation — 2026-12-17

Source head `f8e887b588b29a0eeb3e4dbcec2757705e51d891` passed Windows x64/MSVC Standalone/VST3 build and CTest **9/9** in [Actions #622](https://github.com/udjd2772/Gameand/actions/runs/49969724782). The documentation policy workflow also passed ([run #474](https://github.com/udjd2772/Gameand/actions/runs/49969724763)).

The new observational regression exercises the actual CoupledPianoCourse and full Soundboard APIs, collecting same-sample projected modal velocity and board recurrence discrete-gradient velocity at the loaded bridge zone. RMS projected/discrete-gradient/difference and maximum absolute difference (m/s) were:

- 1x: 0.00514539285 / 0.00535045172 / 0.000305858788; max 0.000891750419.
- 2x: 0.00514471714 / 0.00534976017 / 0.000305847515; max 0.000891742422.
- 4x: 0.00514470819 / 0.00534975364 / 0.000305854210; max 0.000891740435.

The mismatch is nearly unchanged by this oversampling sweep. The test does not assert equality, does not feed the discrete-gradient velocity back into the course, and does not change production audio. It supplies evidence that simply increasing internal substeps is unlikely to resolve this particular interface-definition mismatch.

The production partitioned work residual remains 2.64140803e-05 J / 2.64114386e-05 J / 2.64107791e-05 J at 1x/2x/4x. This is not a conservation pass or a measured physical leak. The eight-zone board ledger identity still closes to 5.42101e-20 J with aggregate and summed-zone input work both 3.8698e-05 J.

The actual JUCE processBlock diagnostics measured six-note RTF 0.623111 and twelve-note RTF 0.920712; A4 estimate 441.785 Hz, periodicity 0.998846. These are single hosted Windows runner measurements. The processor diagnostic still explicitly says final acceptance is pending. CTest passed 9/9; physical calibration and listening approval are not established.

Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49969724782/artifacts/17077672873): 71,570,582 bytes; SHA-256 `2ec96617a368971aa7f2ea286a353f5f9dda672328de0e6e85b87314111f2470`; expires 2026-12-31.

**Verdict: Windows build/test PASS; observed discrete-port mismatch documented; production course/board energy conservation NOT PROVEN; acoustic/listening acceptance NOT APPROVED.**

## Windows Actions #628 — eight-zone force-affinity regression — 2026-12-17

Source commit 87b3ecefa55ffbc47b64c6be7b07b4644356fa0c passed Windows x64/MSVC Standalone/VST3 and CTest 9/9 in [Actions #628](https://github.com/udjd2772/Gameand/actions/runs/49971348002). The documentation policy workflow for the PR revision also passed.

The new regression exercises the full Soundboard recurrence (all 1,083 modes) across all eight bridge-force zones. Three identical excited pre-step states receive a common per-zone force vector scaled by 1, 2, and 3. The second finite difference of the per-zone discrete-gradient port velocities is checked; maximum residual is 8.23994e-18 m/s. This supports the expected fixed-state affine force dependence. It does not solve the coupled course/board unknowns and is not a global conservation proof.

Modal piano diagnostic: f1=110 Hz, periodicity=0.999099, contactSamples=229, maxCompression=0.000771917 m, bridge peak=9.65375, soundboard peak=0.406813. ProcessBlock single-note/six-note/twelve-note RTF = 0.289591 / 0.622351 / 0.926914; A4 estimate 441.785 Hz, periodicity 0.998846. CTest passed 9/9; the processBlock diagnostic itself remains pending final acceptance. Build/test success is not acoustic approval.

Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49971348002/artifacts/17079197101), 71,570,695 bytes, SHA-256 d03cd59327a645c91f35f4256c383c1276e934e6571d7adc50a6ce8d20c07bd2, expires 2026-12-31.

**Verdict: Windows build PASS; CTest 9/9 PASS; fixed-state eight-zone force-affinity PASS; synchronized course/board energy conservation NOT PROVEN; acoustic/listening acceptance NOT APPROVED.**


## Windows Actions #636 — synchronized eight-port reference implementation — 2026-12-17

Commit 5eeee80c3c3018508f6e8a97741c14c243e3ea5d adds a next-sample discrete-gradient port-velocity offset to the full soundboard recurrence. The offset is evaluated from the post-update modal state, avoiding reuse of the previous-sample intercept when constructing the next simultaneous coupling solve. The existing symmetric 8x8 force-velocity compliance matrix is unchanged.

A new eight-port reduced reference test uses all 1,083 board modes and eight independent course bridge point-mass/spring coordinates. It assembles and solves one simultaneous 8x8 implicit system per output sample, applies all eight forces, and advances the board recurrence. Windows x64/MSVC built Standalone and VST3 successfully; CTest passed 9/9 in 62.09 seconds.

Recorded maxima over 512 samples: board port-work residual 3.64806502471e-19 J; coupled course/board energy-step residual 4.91279109407e-19 J; spring equation residual 2.6645352591e-15 N. Aggregate predicted/measured board work was 8.99293303166e-05 J / 8.99293303166e-05 J. This is a roundoff-level closure result for the reduced point-mass/spring reference and full soundboard recurrence only. It is not a full CoupledPianoCourse energy proof and does not change production audio coupling.

Production staggered port residuals remain 2.64140803e-05 J (1x), 2.64114386e-05 J (2x), and 2.64107791e-05 J (4x). They remain an unresolved discrepancy between course-side and board-side discrete work definitions. Do not label it as damping or as a proven physical leak.

ProcessBlock performance diagnostics on this hosted Windows runner: single-note RTF 0.293085, six-note 0.644824, twelve-note 0.944874; A4 estimate 441.785 Hz, periodicity 0.998846. Twelve-note output was finite and non-silent (peak 0.389043, RMS 0.0634513). Twelve-note RTF is close to the <1.0 gate and should be treated as a narrow, machine-specific pass. The processor diagnostic remains explicitly pending final acceptance. The 12-voice 48k profile measured 1,087.98 ms course and 665.311 ms board for 48,000 samples; all 1,083 board modes remained active.

Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49977866366/artifacts/17082430516): 71,580,974 bytes, SHA-256 d1b83ed10d3c105b54a7aec9bedf555eedff6ba39cb90e7f21499ca7dadd0f94.

**Verdict: Windows build PASS; CTest 9/9 PASS; reduced eight-port reference energy closure PASS; full production course/board energy conservation NOT PROVEN; acoustic calibration/listening acceptance NOT APPROVED.**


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


## Windows #655 rerun — 2026-12-17

Actions #655 attempt 1 exceeded the processor timing threshold on the hosted runner (12-note RTF 1.1172). The same job was rerun without source modifications. Attempt 2 passed Windows x64/MSVC Standalone/VST3 build and CTest **9/9**. Actual JUCE processBlock RTF: single-note 0.200696, six-note 0.435783, twelve-note 0.59261. Twelve-note peak/RMS 0.389043/0.0634513; A4 estimate/periodicity 441.785 Hz/0.998846.

The actual-course synchronized discrete power-port test passed with maximum fixed-point force residual 7.29665217e-11 N, maximum port-work residual 2.57286258e-19 J, and at most six iterations. Scope remains one actual course against the full 1,083-mode board, with sample-held displacement. It does not establish interface-spring potential closure or production global energy conservation.

Artifact: [Windows Actions #655](https://github.com/udjd2772/Gameand/actions/runs/49984878394/artifacts/17085569483), 71,580,957 bytes, SHA-256 80c4962d15ffcd09a6aeb974720cef75b5d00a199cf5ea0c99958da075644b0d. [Candidate release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-655).

Interpretation: the timing gate's failure was not reproduced on an unchanged rerun, so do not treat the first result as a source regression or the second as a stable machine-independent guarantee. Preserve the full FP64 model and use repeated serialized Windows measurements. Acoustic and listening acceptance remain pending.


## 2026-12-17 — Eight actual piano courses with synchronized full soundboard

- Source under validation: `21663aab5ef6aa4678a7ce7417ba3ee65d9d5fd1` (eight-course diagnostic and newline-literal correction).
- Windows Actions #660 (`49992426199`) and #661 (`49992433029`) both completed successfully; each built Standalone/VST3 and reported CTest 9/9 passing.
- New regression uses eight actual `CoupledPianoCourse` instances, each retaining three stiff-string modal states, against the complete 1,083-mode `Soundboard`. Eight spatial bridge zones are solved simultaneously using the board's next-sample discrete-gradient velocity offset and 8×8 compliance map. The Jacobi fixed-point reference runs 512 samples, up to 32 iterations/sample, with integration oversampling 2 and bridge-contact damping 2.5 Ns/m. It does not modify the production audio path.
- Windows measurements: maximum fixed-point force residual = 9.9919184e-11 N; maximum course/board port-work residual = 3.12555158e-19 J; maximum iterations = 7. The 8-port reduced analytical reference also remains at board work residual 3.64806502471e-19 J, coupled-step residual 4.91279109407e-19 J, and spring-solve residual 2.6645352591e-15 N.
- Existing partitioned production-path course/board work residual remains approximately 2.6411e-05 J. This is still a known staggered/sample-held coupling discrepancy, not a conservation pass. The synchronized reference still holds bridge displacement over the sample and does not close the complete interface spring-potential/global course-plus-board energy ledger.
- The JUCE MIDI render diagnostic on both Windows runs measured 48 kHz, estimated A4 441.785 Hz, periodicity 0.998846, peak 0.280964, RMS 0.0296588, and realtime factor about 0.252. Its log explicitly labels acoustic acceptance as pending. Build/test success is not listening approval or proof of realistic piano timbre.
- Windows artifacts: #660 artifact 17088490146 (71,580,971 bytes; ZIP SHA-256 `499c47153a5b4690042b6e07b2005ee3b41fce3314cdcd4ab456591c9c812a42`); #661 artifact 17087614819 (71,580,952 bytes; ZIP SHA-256 `e2d366e3800e3537d734d5a1e1c053700454b3b686294a280bf64a1e92d71d3c`).
- Next engineering gate: integrate the synchronized multi-course solve into a production-appropriate coupling design only after accounting for per-course internal spring/interface storage and sample-varying bridge displacement; then measure full-system energy balance and real-time cost. Preserve FP64, all 1,083 modes, and configured substeps.


## 2026-12-17 — Windows Actions #662 and soundboard model audit

- PR #4 source head validated: `1db17c68752e62cc9df3d8b3473099b6162fd380`; the commit's source implementation includes the eight-course/full-board synchronized reference, but that reference remains test-only.
- Windows x64/MSVC Standalone/VST3 build completed; CTest **9/9** passed. Actions: https://github.com/udjd2772/Gameand/actions/runs/49993814116.
- Actual JUCE render: A4 estimate 441.785 Hz, periodicity 0.998846; one-note RTF 0.292620; twelve-note RTF 0.941501. The twelve-note result is close to the real-time limit and leaves inadequate robustness margin.
- Separate component profile at 12 voices: course 1,135.59 ms and board 530.206 ms per 48,000 samples; 8-zone projection median 10.6775 microseconds/output sample. These isolated profile measurements are not the end-to-end processBlock time and must not be summed as if they were.
- Full 1,083-mode/eight-port synchronized diagnostic: maximum fixed-point force residual 9.9919184e-11 N; maximum port-work residual 3.12555158e-19 J; maximum iterations 7. This is a test-only power-port result. It does not close interface spring storage or production global energy conservation.
- Production partitioned course/board work residual remains 2.64140803e-05 J in the 1x case and remains essentially unchanged under course oversampling 2x/4x. The measured work gap is explained by the mismatch between the held geometric board velocity and the recurrence's force-conjugate discrete-gradient velocity; it is not a conservation pass.
- The log includes C4456 variable-shadow warnings in `CoupledPianoCourseTests.cpp`; compile and tests still completed. This cleanup is secondary to the physical model defects.
- Artifact: [Actions #662 ZIP](https://github.com/udjd2772/Gameand/actions/runs/49993814116/artifacts/17089305458), 71,580,980 bytes, SHA-256 `5615debeee5ec0a20511fe36eeea8a6c9fda4a5bca72546736f421c0e3609661`; release [candidate-build-662](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-662).
- Literature audit found a structural mismatch in the soundboard: current generic clamped-Ritz first six modes are 61.6369, 112.228, 119.313, 169.904, 188.477 and 206.240 Hz, versus Suzuki's measured 49.7, 76.5, 85.3 (rim-sensitive), 116.1, 135.6 and 161.1 Hz. The 85.3 Hz resonance depends on rim dynamics; high-frequency behavior above the rib-controlled transition is better represented by three adjacent inter-rib waveguides. A design report was added at `docs/SOUNDBOARD_REGIME_REDESIGN_2026-12-17.md`.
- No source-level physics change is claimed in this documentation/research step. Next implementation is the regime-aware soundboard basis and independent tests for rim sensitivity, low-mode shapes, bridge mobility, waveguide dispersion/crossover and radiation efficiency. Preserve FP64 and all 1,083 states; do not insert a free 85.3 Hz oscillator or hide errors with EQ/gain.


## 2026-12-17 — Corrected modal benchmark provenance and Windows #665

- Corrected the soundboard literature comparison after checking the full Corradi et al. (2017) experimental paper. Suzuki's 49.7–161.1 Hz low-mode list belongs to a Steinway Model L board with rim but without strings/cast-iron frame. Corradi's measurements belong to a separate Fazioli F278 and show substantial stage dependence: stage 2 first six modes 11.9, 19.0, 28.2, 32.9, 47.9, 50.5 Hz; stage 3 assembled-on-frame first six 43.1, 46.0, 60.8, 65.7, 75.7, 81.3 Hz. These datasets must not be merged into a direct one-to-one calibration vector.
- Updated the design report, research log and traceability record to classify the generic clamped-Ritz frequency differences as a structural-model warning only. A same-instrument geometry/modal-shape/complex bridge-mobility dataset is required for defensible fitting. No arbitrary global stiffness retuning or isolated 85.3 Hz oscillator is justified.
- Updated `tests/physics/ModalPianoTests.cpp` so the diagnostic prints Suzuki Model L, Corradi Fazioli F278 stage 3 and current generic model as three separate lists, explicitly labelling literature values as context rather than interchangeable fit targets. This is test instrumentation only; no production sound physics changed in this commit.
- Windows Actions #665 [run 49996187752](https://github.com/udjd2772/Gameand/actions/runs/49996187752) completed successfully on source head `794e0c6d028371952c0dd9572bb01fa815e0ec81`: Windows x64/MSVC Standalone/VST3 build and CTest **9/9** passed. Docs-policy run [49996187760](https://github.com/udjd2772/Gameand/actions/runs/49996187760) also passed.
- #665 actual JUCE processBlock diagnostics: one-note RTF 0.234183; six-note RTF 0.592744; twelve-note RTF 0.811064. A4 estimate 441.785 Hz, periodicity 0.998846; 12-note peak 0.389043, RMS 0.0634513. Hosted-runner timings are variable and are not acoustic acceptance.
- Separate 12-voice component profile: course 899.909 ms and board 582.145 ms over 48,000 samples; 8-zone projection median 9.7679 microseconds/output sample. These isolated measurements are not end-to-end processBlock time.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49996187752/artifacts/17090250539), 71,580,961 bytes, ZIP SHA-256 `25a642605971a0283058fa9784532f63e825da8bce6af03a9e9997bcf7adf785`; release [candidate-build-665](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-665).
- Classification: Windows CI PASS; CTest 9/9 PASS; 1,083-mode FP64 board retained. Production sample-held coupling, global energy conservation, measured soundboard calibration and listening approval remain open. #665 is a diagnostic candidate only.


## 2026-12-17 — Windows Actions #671 verifies benchmark-provenance correction

- Source commit `bc3389115369e39041e370d707639d580f255eb6` (PR #4, `physics/soundboard-modal-redesign`).
- Windows Actions [#671](https://github.com/udjd2772/Gameand/actions/runs/49998514468): Windows x64/MSVC Standalone/VST3 build succeeded; CTest **9/9** passed. Engineering-record policy [run 49998514416](https://github.com/udjd2772/Gameand/actions/runs/49998514416) passed.
- The updated modal diagnostic printed the Suzuki 1986 Model L and Corradi et al. 2017 Fazioli F278 stage-3 modal lists separately and explicitly labelled both as contextual literature data, not one-to-one fit targets. Current generic clamped-Ritz first six remain 61.6369, 112.228, 119.313, 169.904, 188.477, 206.240 Hz. No production sound physics changed in this test-only correction.
- CTest's full coupled-course diagnostic continues to show the unresolved production partitioned work residual: 1x 2.64140803e-05 J, 2x 2.64114386e-05 J, 4x 2.64107791e-05 J. The diagnostic decomposes this gap into the mismatch between held geometric board velocity and the board recurrence's force-conjugate discrete-gradient velocity; residual remainder is below 6e-17 J. This is explicitly **not** a conservation pass.
- The test-only synchronized 8-course/full-board reference retained all 1,083 board modes and measured maximum force residual 9.9919184e-11 N and maximum port-work residual 3.12555158e-19 J (7 iterations). This does not validate production integration or the complete interface-spring energy ledger.
- Actual JUCE processBlock diagnostics: one-note RTF 0.203252; six-note RTF 0.398335; twelve-note RTF 0.556590. A4 estimate 441.785 Hz, periodicity 0.998846. These are hosted-runner timings, not guaranteed user-machine performance or acoustic acceptance.
- Separate 12-voice component profile: course 646.466 ms and board 369.591 ms over 48,000 samples; 8-zone port projection median 308.618 ms / 6.42955 microseconds per output sample. These are isolated component profiles, not end-to-end processBlock timings.
- MIDI/soundboard diagnostic at 1.5 m: pressure peak 0.0322735 Pa, RMS 0.0025969 Pa, mean mobility 0.00103617 s/kg; explicitly provisional board geometry / Rayleigh front-face radiation, not measured piano SPL validation.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/49998514468/artifacts/17090975509), 71,581,006 bytes, SHA-256 `95b05644743a982ca81682b2e5f56e084d88e9216ee861d00e4f66ac3eb26a57`; release [candidate-build-671](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-671).
- Classification: Windows CI PASS; CTest 9/9 PASS; test-only provenance correction verified. Production sample-held course/board coupling, global energy conservation, measured soundboard calibration and listening approval remain open.


## 2026-12-17 — Windows #679: 4,096-sample eight-course solver-cost measurement

- Source commit: `794346fd10978a34b1963d610ad3ba528419b5f9`; PR #4 branch `physics/soundboard-modal-redesign`.
- Windows Actions [run 50000777492](https://github.com/udjd2772/Gameand/actions/runs/50000777492) completed successfully: Windows x64/MSVC Standalone/VST3 build succeeded and CTest **9/9 passed**.
- Extended the test-only eight-actual-course/full-1,083-mode-board synchronized fixed-point reference from 512 to 4,096 samples. The diagnostic records per-sample iteration histogram, mean/maximum iterations, elapsed solver time, maximum converged force residual and maximum course/board port-work residual. No production render or physical state path was changed.
- Measured over 4,096 samples: maximum force residual **9.99287736e-11 N**; maximum port-work residual **3.12555158e-19 J**; maximum iterations **7**; mean iterations **6.586914**; elapsed solver time **1,268.687 ms**. Iteration histogram (iterations:samples): `1:71 2:1 3:8 4:42 5:9 6:1085 7:2880`.
- The high iteration count (7 iterations for 2,880/4,096 samples) and measured solver cost make this replay/copy fixed-point reference unsuitable for direct insertion into the current real-time audio path without a substantially more efficient formulation. This is a test reference, not an optimized production benchmark; do not extrapolate its time directly to processBlock.
- Actual JUCE processBlock diagnostic: one-note render RTF **0.262021**; six-note render RTF **0.604272**. A4 estimate **441.785 Hz**, periodicity **0.998846**. Hosted Windows runner timings are diagnostic and variable. The test also reported float32 output-format diagnostics; these do not change the FP64 internal simulation requirement.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50000777492/artifacts/17091078330), **71,580,962 bytes**, ZIP SHA-256 `7f15137bae29924ee8d83d9fb5a555335d1e0e6aa2e26627a3ca821aa0907292`; expires 2026-12-31.
- Classification: Windows CI PASS; CTest 9/9 PASS; synchronized test-reference port residuals PASS at stated tolerances; real-time suitability of this iterative solver NOT ESTABLISHED and presently unfavorable; production partitioned coupling/global energy conservation, measured acoustic calibration and listening approval remain open. Build success is not acoustic acceptance.


## 2026-12-17 — Windows #682: remove redundant full-course-array copies from solver reference

- Source commit: `8a6d82f6123a440b25f0a660982dbb0aab9daff4`, branch `physics/soundboard-modal-redesign`.
- Windows Actions [run 50002813228](https://github.com/udjd2772/Gameand/actions/runs/50002813228): Windows x64/MSVC Standalone/VST3 build succeeded; CTest **9/9 passed**.
- Test-only optimization: the 4,096-sample eight-course/full-board synchronized fixed-point reference previously copied the complete eight-course state array on every iteration, although each row evaluation only replayed one course. The reference now copies only the current course per row. Production render code, FP64 arithmetic, modal count and physical equations were not changed.
- Measured solver time decreased from **1,268.687 ms** (#679) to **1,189.076 ms** (#682), a **6.27%** reduction on the hosted Windows runner. Iteration distribution did not change: max **7**, mean **6.586914**, histogram `1:71 2:1 3:8 4:42 5:9 6:1085 7:2880`. Treat this as a single-run test-reference timing, not proof of a repeatable production or processBlock speedup.
- Maximum force residual **9.99287736e-11 N** and maximum port-work residual **3.12555158e-19 J** were retained. The optimization reduces redundant state copying; it does not improve fixed-point convergence or close the production partitioned work gap.
- Actual JUCE processBlock diagnostics: one-note RTF **0.242567**, six-note RTF **0.618238**, twelve-note RTF **0.859055**; A4 estimate **441.785 Hz**, periodicity **0.998846**. These are hosted-runner diagnostics, variable across runs, and not acoustic acceptance.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50002813228/artifacts/17092054957), **71,580,993 bytes**, ZIP SHA-256 `893bc0ca365c79ba2fb9bd20950b82bb6472f33510c422b560ad4ed45d666baf`; expires 2026-12-31.
- Classification: Windows CI PASS; CTest 9/9 PASS; test-only reference copy cost reduced in this run; production global course/board energy conservation, measured acoustic calibration and listening approval remain open. Build success is not acoustic acceptance.
 

## 2026-12-17 — Windows #683: documentation-head rebuild and profile review

- Documentation commit under test: `8864a93ea639424b2c1afe65f3229af665f183bd`. Windows Actions [run 50007221911](https://github.com/udjd2772/Gameand/actions/runs/50007221911) completed successfully: Windows x64/MSVC Standalone/VST3 build PASS; CTest **9/9 PASS** (65.75 s).
- The 4,096-sample synchronized eight-course/full-board reference measured **1,152.937 ms** (max force residual `9.99287736e-11 N`, max port-work residual `3.12555158e-19 J`, max 7 / mean 6.586914 iterations; histogram unchanged from #679). This is a hosted-runner test-only reference measurement, not a production render-time claim.
- Production partitioned course/board work residual remains **2.64140803e-05 J** at 1x, **2.64114386e-05 J** at 2x and **2.64107791e-05 J** at 4x. The measured gap is explained to numerical remainder by the mismatch between projected geometric board-port velocity and the course discrete-gradient force-conjugate velocity. This remains explicitly NOT a conservation pass.
- Actual JUCE processBlock diagnostic: render-time **300.635 ms**, realtime factor **0.300635**, peak 0.280964, RMS 0.0296588, estimated A4 441.785 Hz, periodicity 0.998846. Six-note RTF **0.637182**; twelve-note RTF **0.939112**. Runner timings vary; twelve-note case is near the real-time limit and is a performance warning, not acoustic acceptance.
- 48k-sample component profile: at 12 voices course **963.851 ms**, board **517.489 ms** (board 10.781 us/output sample); isolated 8-zone projection median **514.455 ms / 10.7178 us/output sample**, 4-zone **446.415 ms / 9.30031 us/output sample**. This identifies full-modal bridge-port projection as a major measured board-side cost. Do not reduce mode count, FP64 precision, or connected physical ports to improve it.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50007221911/artifacts/17094636739), **71,581,027 bytes**, SHA-256 `215ee2eaef78feb2ddf1aa820c1ba0855659f80a17f98f8cf55f1dc0692dbfb0`; expires 2026-12-31.
- Classification: Windows CI PASS; CTest 9/9 PASS; diagnostic artifact only. Production course/board energy closure and acoustic/listening approval remain open.


## 2026-12-17 — Windows #683: documentation-head verification

- Documentation commit under test: `8864a93ea639424b2c1afe65f3229af665f183bd`.
- Windows Actions [run 50007221911](https://github.com/udjd2772/Gameand/actions/runs/50007221911): Windows x64/MSVC Standalone/VST3 build succeeded; CTest **9/9 passed**.
- The 4,096-sample, eight-course/full-1,083-mode synchronized test reference measured **1,152.937 ms**, versus 1,189.076 ms in #682 and 1,268.687 ms in #679. The #683 vs #682 difference is 3.04%; across #679 to #683 it is 9.12%. These are individual hosted-runner timings, not a controlled benchmark or a production audio speedup claim. Iteration max/mean/histogram remained 7 / 6.586914 / `1:71 2:1 3:8 4:42 5:9 6:1085 7:2880`.
- Synchronized reference residuals: max force **9.99287736e-11 N**, max port-work **3.12555158e-19 J**.
- Crucial production diagnostic remains unchanged: partitioned course/board work residual **2.64140803e-05 J** at 1x (2x **2.64114386e-05 J**, 4x **2.64107791e-05 J**); decomposition attributes the full gap to mismatch between projected instantaneous board velocity and the discrete-gradient force-conjugate velocity. This is explicitly **not** a production conservation pass.
- Processor render diagnostics on this runner: one-note RTF **0.300635**, six-note RTF **0.637182**, twelve-note RTF **0.939112**; A4 estimate **441.785 Hz**, periodicity **0.998846**. These values vary with runner load and do not establish acoustic acceptance or musical quality.
- Artifact [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50007221911/artifacts/17094636739), **71,581,027 bytes**, SHA-256 `215ee2eaef78feb2ddf1aa820c1ba0855659f80a17f98f8cf55f1dc0692dbfb0`; expires 2026-12-31.
- Classification: Windows CI PASS; CTest 9/9 PASS; production partitioned/global energy closure NOT ESTABLISHED; acoustic calibration/listening approval NOT APPROVED.


### Orthotropic plate cross-rigidity correction — 2026-12-17

Source commit: `6a14c4a3d328a74b38e0dce83b72e8da838322a0`.

The production soundboard frequency expression previously set the mixed bending term to `Dxy = sqrt(D11 * D22)`. That is the elliptic/isotropic closure (γ = 1), not a defensible generic orthotropic spruce constitutive relation. It materially over-couples the two principal bending directions.

Changed `source/physics/ModalPiano.cpp` to use the literature-derived Norway-spruce prior γ = Dxy/sqrt(D11 D22) = 0.5257913865833348. The value is calculated from Boutillon & Ege (2013), Table 1: EL=15.8 GPa, ER=0.85 GPa, GLR=0.84 GPa, νLR=0.3, using their Kirchhoff-plate constitutive relation. The existing D11/D22 and equivalent board mass remain provisional homogenized board values; applying the bare-panel γ to this ribbed-board approximation is a first-order material prior, not a calibrated piano board model. Grain rotation, ribs, bridge heterogeneity, rim/case dynamics and geometry remain absent.

For the current provisional geometry and board constants, the first Ritz frequency estimate moves from 61.6369 Hz to approximately 53.8719 Hz; the next mixed modes also shift. This is a model-form correction, not evidence of a match to Suzuki's Steinway or another piano. No frequency-only fit or listening claim is made. Windows Actions and the revised modal regression must be checked before retaining this change.


The same source change is now protected by a focused modal regression in `tests/physics/ModalPianoTests.cpp`: at 48 kHz the lowest generated Ritz frequency must be 53.87185 Hz within 0.01 Hz. This locks the constitutive calculation only; it is not a measured modal target or acoustic pass. Test-source commit: `f955840cb4e2a2749986fb7c049a6cad927d1734`.

### External physical-piano source audit — 2026-12-17

- Added [External physical-piano engine source audit](DONOR_ENGINE_AUDIT_2026-12-17.md) after the user directed reuse of an existing codebase instead of continued speculative reimplementation.
- Pianolib (Castera & Chabassier, 2024) is the strongest research-model candidate by provenance: C++ piano-simulation toolbox, GPLv3 according to the paper. The GitLab source could not be retrieved in this environment (Anubis access denial; direct host DNS unavailable), so its actual modules, FP64 coverage, dependencies, and build status remain unverified. No Pianolib code was copied.
- Unsampled Piano offers a geometry-dependent Reissner–Mindlin FEM soundboard with rib/bridge heterogeneity, but its mode-shape/reaction storage and real-time engine contain FP32 paths. Wholesale adoption would violate the FP64 invariant; only a modified offline FEM-data path is a candidate.
- Coopiano is MIT/C++17 and predominantly double-based, but its soundboard is a stochastic empirical modal IR, not a geometry-resolved physical plate. It is not accepted as a replacement for the physical soundboard.
- FigBug Piano's inspected DSP is float-based, and its README/GitHub license-version metadata conflict; it is not an approved donor.
- No source code was changed in this audit. No donor was integrated, no acoustic improvement is claimed, and no listening acceptance is implied. This is an architecture/licensing gate, not an implementation result.
- Windows Actions #693 (50013101205) for source head 1400c0a0e875f06f89e009a82a22ea8a4c1f1a08 had configured successfully but remained in Standalone/VST3 build at last poll; CTest had not started.
### Expanded research intake directive and additional engine survey — 2026-12-17

- User directed that relevant research and implementations must be surveyed regardless of commercial-use classification; updated donor audit with explicit research-intake policy. Commercial restriction is not used as a reason to ignore research, but it does not authorize copying code into the public repository.
- Added Dussek (AGPL-3.0-or-later) as a high-value real-time physical-piano reference: nonlinear felt contact, stiff strings, coupled unisons, bridge forces, eight-zone soundboard radiation, sympathetic resonance, extensive fitting logs and tests. Precision audit found f32 SIMD modal and sympathetic banks with periodic f64 resynchronization, so it cannot be adopted unchanged. Its soundboard is synthetic modal/fitted radiation, not geometry-resolved FEM.
- Added OpenPiano (AGPL-3.0) as a finite-difference hammer/string/bridge-boundary reference; physical parameters and string state are double in the inspected header, but piano/audio buffers are float. Alpha quality; no wholesale adoption.
- Audited bBpiano's actual LICENSE: proprietary CLI Use and Extension License 1.2, explicitly denies licensing source/implementation details and prohibits cloning the synthesis functionality. No source or implementation port is permitted by that license. Publicly cited papers in its README remain independent research leads.
- Added MIT learning/reference implementations and a recorded-IR model to the candidate map with scope limits.
- No donor code copied in this update. This is a research intake and source-rights audit; next technical work is a file-level Dussek equation/test audit and Pianolib source retrieval, then FP64-only port candidates.


## 2026-12-17 — Windows recovery and soundboard formulation correction

### Validated Windows candidate #698

- Source `383b13b74da7dc680cea80e6d4d7075bd350089f`; PR Actions [#698](https://github.com/udjd2772/Gameand/actions/runs/50016778537) completed Windows x64/MSVC Standalone/VST3 build and CTest **9/9**.
- The previous candidate failed because the diagonal modal candidate enumeration aborted as soon as more than 1,083 frequencies fell below the ceiling. The orthotropic parameter update increased the number of candidates; preparation failed rather than retaining the lowest configured count.
- Changed candidate generation to collect finite candidates, sort by frequency, then retain the lowest 1,083. Updated the MIDI soundboard regression to the new first diagonal product-mode frequency and upper-band selection semantics.
- Processor MIDI output is no longer silent: peak 0.391575, RMS 0.0630456; A4 estimate 442.659 Hz, periodicity 0.999165. These are CI diagnostics, not user listening acceptance.
- Hosted-runner processBlock factors: 1 note 0.29328, 6 notes 0.62561, 12 notes 0.918429. Twelve-note execution is close to the real-time budget on this runner; no universal hardware claim is made.
- Coupled-course diagnostic: partitioned work residual 1.91005185e-05 J at 1x, 1.91006989e-05 J at 2x, 1.91007449e-05 J at 4x. The measured gap is accounted for by the geometric-vs-discrete-gradient port-velocity mismatch. It is not a conservation pass.
- Synchronized eight-course/full-board test reference: 1,083 modes, max force residual 9.98585103e-11 N, max port-work residual 1.65594941e-19 J, max six iterations. This remains a test-only reference, not the production solver.
- Artifact: [Gameand-Windows-x64](https://github.com/udjd2772/Gameand/actions/runs/50016778537/artifacts/17099267970), 71,601,563 bytes, SHA-256 `0f0ec8de962cf278b1c66596a65e28e0611c5e3ca4ccc57a8edcdcfc04d36118`; candidate release [candidate-build-698](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-698). Explicitly not listening-approved.

### Soundboard modal-formulation audit

- Mathematical audit found the production bank is not a full 2-D orthotropic Ritz eigensolution. It uses separable clamped-beam product functions with scalar diagonal frequencies.
- The orthotropic plate bending bilinear form contains off-diagonal cross-bending integrals between distinct product functions. The current scalar frequency formula omits these couplings; changing rigidity constants cannot repair the missing eigenvectors or bridge residues.
- Corrected source comments and test diagnostic labels to call the model a **diagonal clamped-beam product approximation**, not a full Ritz model. These terminology-only commits are `4d132fd65c0d2c93030486d10021751b5d2d859b` and `4306671624f8b404dbcaec6d3e01651d6cce6c7f`; their Windows validation is pending.
- Added [SOUNDBOARD_MODAL_FORMULATION_AUDIT_2026-12-17.md](SOUNDBOARD_MODAL_FORMULATION_AUDIT_2026-12-17.md), with the generalized mass/stiffness formulation, omitted terms, model classification and redesign gates.
- No modal equations, coefficients, precision, active mode count or audio output were changed by the terminology correction.
- Required physical redesign: geometry/material-aware generalized mass and stiffness operators; retain off-diagonal terms; solve verified FP64 eigenpairs; derive modal mass normalization, bridge residues and radiation from the same eigenvectors; compare against instrument-specific measured mobility and mode-shape data.


### Unsampled Piano FEM follow-up

- Re-inspected the actual GPL-3.0-or-later source at `mgth/unsampled-piano`, especially `crates/piano-core/src/fem.rs`, `eigen.rs`, `board.rs` and `soundboard.rs`.
- Its strongest board contribution is a geometry-dependent Reissner–Mindlin FEM: nodal transverse displacement and two rotations; MITC4 rectangular elements; assumed shear; 4×4 element quadrature; spatial plate thickness, ribs, bridge, outline and rim boundary conditions; laminate-theory bending/shear/mass terms.
- It solves a generalized `Kx = λMx` problem using spectrum slicing, inertia counts of `K−λM`, shift-invert Lanczos and full reorthogonalisation. This is the right class of formulation to investigate for the missing off-diagonal plate coupling in Gameand.
- Precision boundary confirmed in source: modal frequencies and much of the offline assembly are f64, but exported shapes are i16 with f32 per-mode scales, support reactions are f32, and the real-time board kernel stores f32 complex poles/states/inputs/outputs. It is not compatible unchanged with Gameand's FP64 invariant.
- GPL-3.0-or-later applies. The source was studied only; no code was copied. An independent C++ FP64 implementation or compatible dependency is required, with all modal shapes, residues, radiation weights and runtime state retained as double.
- Expanded [DONOR_ENGINE_AUDIT_2026-12-17.md](DONOR_ENGINE_AUDIT_2026-12-17.md) with method, precision and licensing findings; added it to [INDEX.md](INDEX.md).
- Physical-model priority is now the geometry-dependent plate eigenproblem. The staggered port work gap remains a separate unresolved requirement; neither issue is declared solved.


- Follow-up read of the donor's `docs/real_board.md` identified traceable Steinway D reference geometry from Chabassier (2012) and RT-425: rib count/angle/spacing/thickness, plate thickness taper and bridge thickness profiles. Some values are digitized from figures and bridge width is explicitly uncertain; the thesis reports 17 ribs while the mesh places 16. Treat this as a documented prototype geometry with uncertainty, not exact manufacturer CAD or a universal grand-piano template.
- The donor reports 3.1% RMS frequency error over the first 20 modes against the thesis's 3-D elastodynamic comparison for one specified board construction. Recorded as the donor's reported result only; Gameand has not independently reproduced it.


### Diagnostic terminology cleanup

- Updated the ModalPiano source comment to describe the soundboard as a research-informed **diagonal product approximation**, explicitly not a geometry-resolved FEM or full coupled 2-D Ritz eigenproblem.
- Updated the regression assertion text to avoid calling the scalar product frequencies true plate eigenfrequencies. The assertions still enforce the same frequency ordering, 1,083-state count and 20 kHz ceiling; no physical equations or numerical tolerances changed.
- Source/test commits: `4306671624f8b404dbcaec6d3e01651d6cce6c7f`, `8bce3a5dc3161f039b316a45f8838384b7474171`, `ed06574609c35f1a3bdabde55e93237dc183b9d6`. PR Windows validation #712 is running; no validation claim until it completes.


## 2026-12-18 — Eight-zone affine-port regression correction

- Audited Windows PR run #731 (`50023018440`) at source `84af129c50dc412cdf8ce57b1268eac1512bf531`: Standalone/VST3 compilation succeeded, but CTest failed 2/9. The course test's eight-port synchronized reference applied forces at all eight zones without requesting those ports through `bridgeVelocityAt()`. `Soundboard::render()` refreshes `nextSampleDiscretePortVelocityOffset` only for requested zones, so the reference consumed zero/stale affine intercepts and reported a false port-work mismatch (`1.17687336494e-05 J`). The separate eight-course/full-board fixed-point force/work reference still reported force residual `9.98585659e-11 N` and port-work residual `1.66018458e-19 J`.
- Corrected the regression fixture to request all eight bridge zones before each board render. This changes test setup only; it does not change production physics or relax any tolerance. The next Windows run must prove the reference closes before this correction is accepted.
- The same failed run measured 12-note JUCE processBlock RTF `1.1146` (six-note `0.732361`), failing the existing real-time gate. The physics component profile measured 12-voice course `901.04 ms` and board `1109.76 ms` for 48,000 samples; eight-zone board projection was `21.1885 us/output sample`. This is a separate measured performance defect, not permission to reduce FP64, modal count, or integration accuracy. Profile and optimize the full production path after the regression rerun, preserving the `<1.0` twelve-note gate.
- Latest previously passing Windows candidate remains #698 / source `383b13b74da7dc680cea80e6d4d7075bd350089f`; it predates 24 commits and is not validation of the current source. No current-source build or acoustic/listening approval is claimed.


## 2026-12-18 — Make discrete affine port projections explicitly opt-in

- The affine next-sample velocity/midpoint maps were being calculated inside every requested production bridge-port projection, even though the shipping MIDI processor consumes only the geometric displacement/velocity port. The eight-zone component profile showed 21.1885 microseconds per output sample for board projection, so unused diagnostic/reference arithmetic was a measurable candidate cost.
- Added `Soundboard::requestDiscretePortAffineMapAtBridgeZone(zone)`. Normal `bridgeDisplacementAt` / `bridgeVelocityAt` requests continue to project every active mode in FP64 but no longer calculate the additional affine-map recurrences. The exact velocity and midpoint affine maps are computed only for explicitly requested zones. No modes, state precision, damping, or integration steps are removed.
- Updated the affine-map and eight-port energy-reference tests to explicitly request the maps before rendering. This also makes the request-mask contract observable rather than relying on incidental `bridgeVelocityAt()` calls.
- This is a production-path cost isolation change, not a claimed performance pass. The Windows Actions run for the preceding test-fixture correction is still pending; the new source requires its own Windows build, all physics/processor tests, and 12-note RTF measurement. Retain the `<1.0` twelve-note gate and compare against the measured `1.1146` baseline.


## 2026-12-18 — Add FP64 generalized symmetric eigen-solver foundation

- Added an offline dense solver for K*x=lambda*M*x: symmetry and finite-input checks, SPD mass Cholesky factorization, generalized whitening, symmetric Jacobi rotations, sorted eigenvalues, and mass-orthonormal back-transformed eigenvectors.
- Added regressions for a coupled 2-DOF non-diagonal mass problem, eigenpair residuals, M-orthogonality, an analytic diagonal problem, and rejection of indefinite/asymmetric/non-finite/empty inputs.
- This is a numerical foundation only. It is not a FEM, is not used in the real-time audio path, and does not alter current sound generation. Sparse assembly/eigensolving and verified Reissner-Mindlin/MITC4 elements remain required before a physical plate can replace the diagonal approximation.
- Current-source Windows build and test evidence remains pending; no solver test pass is claimed until Actions completes.


## 2026-12-18 — Request the single-port affine map in the regression fixture

- Windows Actions #740 compiled the current source and ran 9 tests: 8 passed, with only the single-course synchronized power-port fixture failing. Its fixed-point force residual was `7.12e-11 N`, but the port-work residual was `1.738e-06 J`; the 12-note processBlock RTF measured `0.812`, below the existing 1.0 limit.
- Source audit found that the single-port fixture read the next-sample affine offset but never called `requestDiscretePortAffineMapAtBridgeZone()`. Since the map is now intentionally opt-in, the board did not refresh the affine intercept after each render. The eight-port fixture already requests its maps correctly.
- Corrected only the single-port fixture: explicitly request its zone's affine map before submitting force and rendering the board. No production equations, physical parameters, precision, or tolerances were changed. The next Windows run must validate the correction and the newly added generalized eigen-solver tests.


## 2026-12-18 — Implement the explicitly requested discrete affine-port map

- Windows Actions #746 and PR #747 both compiled the Standalone and VST3 targets but failed while compiling `CoupledPianoCourseTests.cpp`: the regression called `requestDiscretePortAffineMapAtBridgeZone()`, which had been described in the prior engineering note but was absent from both the public `Soundboard` API and implementation. CTest and artifact upload were therefore skipped. This is a source/API integration defect, not a numerical test failure.
- Added the missing const request API and a separate affine-map request mask. The request also marks the corresponding geometric bridge projection as needed, and is consumed by the next `render()`. The normal production bridge projection continues to compute displacement/velocity over all active FP64 modes, but no longer performs the extra next-state/phase reductions for affine velocity and midpoint offsets unless explicitly requested.
- Updated the single-port, eight-course and eight-port reference fixtures to request their affine maps explicitly before the board render that refreshes them. No force equations, recurrence coefficients, mode count, precision, physical parameters, or acceptance tolerances were changed.
- The next Windows Actions run must compile all targets, execute all CTest suites, and report the existing twelve-note processBlock real-time factor. No pass or performance improvement is claimed until those results are available.


## 2026-12-18 — Complete affine-map opt-in migration in modal regression

- Windows runs #748 and #749 both compiled Standalone/VST3 successfully. Both then failed CTest in `gameand_modal_piano_tests`: the independent affine-map regression still read midpoint-displacement and discrete-gradient-velocity offsets without requesting those maps. The production API now intentionally computes these optional quantities only for requested zones, so the old fixture assumption was invalid.
- Added explicit requests for both the primary and cross-coupled bridge zones before the source board render. The driven-board comparison remains an independently advanced full recurrence; its measured output is not synthesized from the affine map. All existing FP64 comparison tolerances are unchanged.
- The same runs confirmed the coupled-course synchronized references: single-port maximum force residual 6.9976025e-11 N and work residual 1.54371755e-19 J; eight-port maximum force residual 9.98585659e-11 N and work residual 1.66018458e-19 J. The generalized eigen solver tests passed.
- Processor timing varied across the two Windows runs: twelve-note realtime factor 1.12047 on push #748 (failed the existing <1.0 gate) versus 0.867199 on PR #749 (passed). This is not accepted as a stable performance result; repeatable profiling remains necessary. No threshold was changed.


## 2026-12-18 — Derive the orthotropic plate constitutive coefficient from material inputs

- Windows Actions #750 built both Standalone and VST3, and 9/10 CTest suites passed. The sole failure was the unchanged twelve-note real-time gate: 1.07958 seconds to render 1 second of audio (RTF 1.07958). The physics component profile measured the board at 995.84 ms for 48,000 samples at 12 voices and the course bank at 1,249.51 ms. The performance gate was not weakened; no artifact was published because CTest failed.
- Added an SI-unit FP64 orthotropic Kirchhoff-plate material calculation. It enforces plane-stress Poisson reciprocity, computes separate D11, D22, D12 and D66 bending coefficients, checks positive-definite bending stiffness, and exposes the Kirchhoff mixed coefficient D12+2D66 and its dimensionless ratio.
- Replaced the soundboard's hard-coded 0.5257913865833348 coefficient with a calculation from the cited Norway-spruce inputs. The resulting ratio is exactly the same at the current double precision; the production modal frequencies and audio output are therefore intended to remain unchanged. The directional rigidities and areal mass remain provisional homogenized board values; this does not turn the diagonal product approximation into a coupled plate solution.
- Added independent regressions for reciprocity, the cited spruce ratio, thickness-cubed rigidity scaling, thickness-independent dimensionless coupling, the isotropic limit, and invalid material inputs. No FP64 path, modal count, physical parameter, integration step, or acceptance tolerance was reduced.
- Next validation: current-source Windows Standalone/VST3 build and all CTest suites, including the existing twelve-note RTF <1.0 gate. Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Correct regression-test output newline literals

- The first material-foundation commit's focused test used an over-escaped newline literal in its diagnostic output. Corrected the test source in the immediately following commit; no physical equations or assertions changed.
- Windows run #752 for the initial material-foundation commit was cancelled when the branch advanced. It did not reach configure/build/CTest and is not a validation result. A fresh run is required against the corrected branch head.


## 2026-12-18 — Add a C1 orthotropic Kirchhoff plate element foundation

- Added a four-node bicubic Hermite Kirchhoff plate element with 16 nodal degrees of freedom (transverse displacement, x/y slopes and mixed slope at each corner).
- Integrates the aligned-orthotropy bending energy with separate D11, D22, D12 and D66 coefficients using 4x4 Gauss-Legendre quadrature; forms a consistent mass matrix from an explicit areal-density input.
- Added regressions for matrix symmetry, three rigid transverse fields, exact constant-curvature patch energy including twisting curvature, areal-mass conservation and invalid inputs.
- Local element only: no mesh, rim/rib boundary conditions, bridge attachment, global sparse assembly, sparse eigensolver, damping or acoustic radiation is wired into production. Existing 1,083-mode audio approximation is unchanged.
- Material axes must align with element axes; rotated grain requires a transformed constitutive tensor and is not silently approximated.
- Prior Windows run #756 built Standalone/VST3 and passed 10/11 tests; the 12-note realtime factor was 1.12999 and failed the unchanged <1.0 gate. This new element requires a fresh Windows run. Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Assemble the C1 orthotropic plate mesh into sparse global matrices

- Added a uniform rectangular mesh assembler that maps the four local Hermite corner nodes into a shared global grid with four FP64 DOFs per node: transverse displacement, x/y slopes and mixed slope.
- Assembles element stiffness and consistent mass into full symmetric CSR matrices. Duplicate element contributions are sorted and coalesced; exact zero entries are omitted. The implementation is offline/allocation-using and is not connected to the real-time audio callback.
- Added an independent 2x1 mesh regression that compares every global CSR coefficient against separately accumulated dense element matrices, checks CSR matrix-vector products against dense references, and verifies total areal-mass conservation. It also rejects invalid mesh dimensions and density.
- The assembler is a numerical infrastructure step, not a completed piano soundboard: it does not impose physical rim/frame/rib constraints, attach the bridge, solve eigenmodes, add damping, or calculate acoustic radiation. No assembled mesh has been substituted into production audio.
- Corrected plate-element regression output newline literals in commit `a6752f4da024121eb40dc7a1395a6e300c935acf`; the correction changes no equations or assertions.
- Windows x64/MSVC Push #759 and PR #760 on that corrected source both completed successfully: Standalone/VST3 build, physics/processor tests, artifact collection and upload passed. PR diagnostic release publication also passed. These runs validate the prior local element/material sources, not the new global assembler in this entry.
- Next gate: Windows validation of the sparse assembler, then mesh-level constraints and a sparse generalized eigensolver with eigenpair residual, M-orthogonality and convergence checks. Existing dense solver remains limited to small dimensions; production audio remains unchanged.
- Acoustic/listening approval: NOT APPROVED.


## 2026-12-18 — Exact homogeneous constraint reduction for the sparse plate system

- Added a generic Dirichlet coordinate reducer for the generalized sparse pair (K, M). It removes constrained rows and columns from BOTH matrices and returns the ordered reduced-to-original DOF map.
- Duplicate fixed coordinates are canonicalized; out-of-range indices, mismatched dimensions, malformed CSR row structures, unsorted columns and non-finite coefficients are rejected. No penalty stiffness, artificial diagonal mass, finite penalty parameter or reduced precision is introduced.
- Added regressions for exact free-free principal submatrices, CSR matrix-vector products, duplicate handling, invalid coordinates and non-finite input. The assembled 2x1 mesh regression also exercises the reducer against the element assembly.
- This is only a mathematical constraint mechanism. It intentionally does not impose a clamped, simply-supported or elastic piano rim. Actual support behavior needs physical geometry and calibrated compliance; no real piano boundary condition is inferred here.
- Windows Push #761 and PR #762 validated the preceding structured CSR mesh assembler: both built Standalone/VST3, passed physics/processor CTest and uploaded Windows artifacts; PR diagnostic candidate release succeeded. The new constraint reducer is newer than those runs and remains unvalidated pending the next Windows Actions.
- Acoustic/listening approval: NOT APPROVED.


## 2026-12-18 — Diagnose the first global-mesh/constraint Windows regression

- Windows Actions run #767 (`50159515112`, source `4b1ca3a5f63e71f4454d70ee153ed42ef4bc12c4`) configured and built the Standalone/VST3 targets successfully, then ran all 14 CTest cases: 12 passed, 2 failed. The sparse constraint unit test itself passed.
- The mesh integration fixture supplied fixed DOFs `{0, 1, 2, 3, 0, dimension-1}`: five unique coordinates, because the duplicated zero is removed once and the final coordinate is distinct. Its assertion incorrectly expected only four removed coordinates. Corrected the expected reduced dimension and free-coordinate count to `dimension-5`; no reducer or physical equation changed.
- Corrected a second test-only diagnostic newline in the sparse constraint test so it emits an actual line break rather than the two visible characters `\\n`.
- The other failure is the unchanged JUCE 12-note realtime gate: 1.09449 seconds to render one second at 48 kHz (RTF 1.09449); six-note RTF was 0.739091. The run also reported top-register note peaks around 0.0039–0.0043 and a 12-voice component profile of 1,152.62 ms course plus 815.756 ms board in its isolated benchmark. These measurements are runner diagnostics, not acoustic acceptance or device guarantees.
- No performance threshold was relaxed, no tests were disabled, and no float32 path was introduced into the internal physics. The 12-note timing failure remains open and requires profiling of the actual JUCE processBlock path, not extrapolation from the isolated component benchmark.
- The sparse plate constraint test passed, but the combined mesh fixture was red because of its incorrect expected cardinality. The corrected test requires a fresh Windows run. The mesh/constraint implementation remains offline infrastructure and is not connected to production audio.
- Acoustic/listening approval: NOT APPROVED.


## 2026-12-18 — Distributed elastic edge-foundation operator (offline)

- Added a separate sparse FP64 boundary stiffness operator for a structured C1 Kirchhoff plate mesh. It integrates transverse displacement support and normal-slope rotational support along all four boundary edges using cubic-Hermite trace interpolation and four-point Gauss quadrature.
- Dimensional definitions: transverse line-foundation coefficient kw is N/m²; normal-slope rotational coefficient kr is N. The operator adds stiffness only: no artificial mass, damping, or penalty constraints.
- The operator is returned separately from plate bending stiffness. No piano rim, calibrated coefficients, or production audio changes are assumed.
- Tests check CSR symmetry, exact perimeter energy for uniform displacement, exact affine-tilt energy, zero-coefficient behavior and invalid inputs.
- Offline boundary contribution only; physical rim/frame/ribs, bridge attachment, sparse generalized eigensolver and measured modal calibration remain outstanding.
- Latest Windows run #769 (50165599777, source cf39a5e916491aaa2a5a1b958310209ea3464c8b) reported 14/14 CTest cases passed. Twelve-note processBlock RTF was 0.993032 (six-note 0.88968); margin remains fragile. This run predates the edge-foundation source.
- Acoustic/listening approval: NOT APPROVED.


## 2026-12-18 — Sparse stiffness composition for plate/support model

- Added validated CSR matrix addition for equal-dimension sparse plate operators. It performs a sorted row-wise merge, coalesces matching coordinates, omits exact cancellations, rejects malformed CSR, non-finite values and dimension mismatch, and clears output on failure.
- Extended edge-foundation regression to assemble a small orthotropic plate K/M pair, form K_total = K_plate + K_edge, and prove coefficient-wise equality against the two source matrices. The mass matrix is separately merged with a dimensioned zero operator and checked exactly unchanged.
- This is a tested algebraic composition step toward a generalized eigenproblem, not yet an eigenanalysis or calibrated piano support model. It does not impose boundary values, select rim coefficients, or modify production audio.
- The PR Windows run for source 00f01ca406cd9421a588027ef112d4893bb7b1b9 compiled Standalone/VST3 and passed 15/15 CTest cases, including the edge-foundation quadrature test. The paired push run compiled but failed the wall-clock 12-note processBlock threshold at RTF 1.10387; PR-run RTF was 0.903198. This variance is recorded without changing the threshold.
- New sparse-composition test has not yet been built on Windows. Acoustic/listening approval: NOT APPROVED.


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


## 2026-12-18 — Exclude twelve-voice component timing as well

- A repository audit after removal of the JUCE twelve-note RTF gate found a second timing diagnostic in `PhysicsComponentProfileTests.cpp`: a 12-voice course profile plus a bridge-port projection trial driven by 12 synthetic voices. Although it was not a pass/fail speed threshold, it still performed the excluded twelve-voice performance measurement.
- Removed the 12-voice course profile invocation and changed the projection benchmark drive count to six. One- and six-voice component profiles remain available for diagnosis; the six-note processor timing diagnostic remains unchanged.
- This change affects only the profiling test workload. Production source and all physical-model equations remain untouched. Functional 12-note rendering remains non-timing and retains its signal-integrity checks.
- Required next gate: Windows Standalone/VST3 build and full CTest against this source. Acoustic/listening approval remains NOT APPROVED.


### 생산 향판 모델 폐기 결정 및 FEM 전환 감사 — 2026-12-18

사용자가 기존 분리형 향판 모델을 즉시 교체하고 폐기하라고 명시했다. 이에 따라 다음을 확정한다.

- `Soundboard::prepare()`의 현재 product-mode 생성은 최종 생산 아키텍처에서 폐기 대상이다. X와 Y의 clamped-beam 형상을 곱해 모드형상을 구성하고, 모드 간 비대각 강성 결합을 무시하는 방식을 새 FEM의 폴백으로 유지하지 않는다.
- 소스 감사에서 기존 FEM 기반의 실체를 확인했다: `OrthotropicKirchhoffPlateElement`는 노드당 [w, wx, wy, wxy] 4자유도를 갖는 C1 cubic-Hermite 16-DOF 사각 요소이며, (D_{11},D_{12},D_{22},D_{66}) 항을 포함한 요소 강성 및 일관 질량 행렬을 적분한다. `StructuredOrthotropicPlateMesh`는 요소 행렬을 전역 sparse CSR K/M으로 조립한다. `OrthotropicPlateEdgeFoundation`와 `SparsePlateConstraintReduction`은 지지/구속 연산의 기초를 제공한다.
- 이 요소·조립기는 2-D 장의 서로 다른 자유도 사이 결합을 포함하는 FEM 기초다. 그러나 현재는 직사각형 균일 메쉬, 재료 주축 정렬, Kirchhoff 가정에 한정되며 실제 리브/브리지/림 형상과 이방성 축 회전, 측정된 물성은 생산 모델에 통합되지 않았다.
- `GeneralizedSymmetricEigen`은 dense solver이고 dimension 512 제한이 있다. 따라서 현재 1,083-mode production bank를 풀 수 있는 sparse generalized eigensolver가 아니다. 작은 메쉬에서 FEM K/M과 eigenpair residual·M-orthogonality를 교차검증하는 참조 solver로만 취급한다.
- 이 감사 시점에 기존 모델을 즉시 삭제하고 비어 있는 FEM 경로로 바꾸면 향판 응답이 무음이 된다. 이를 '교체'라고 속이지 않는다. 반대로 기존 모델을 정상 생산 경로처럼 계속 확장하지도 않는다. 다음 소스 단계에서 sparse generalized eigensolver 및 실제 FEM eigenvector 기반 modal bank를 구현·연결하고, 그 경로가 검증될 때 product-mode 구현을 제거한다. 검증 전에는 교체 완료로 표시하지 않는다.
- 1,083 모드 목표와 FP64 유지. 고유치 해석은 prepare/offline 단계에서만 수행하고 audio callback에는 allocation/eigensolve를 넣지 않는다. 12음 성능 계측은 사용자 지시에 따라 테스트/합격 게이트에서 완전히 제외한다.
- Windows Actions run `50213201317` (commit `93150cd838c215c1859052fc371362e203c1fe56`)의 모든 필수 단계는 runner 기준 success로 종료했다. 이는 현재 분리형 모델 코드의 빌드/테스트 상태일 뿐, 결합 FEM 생산 경로 또는 음질의 승인 근거가 아니다.



## 2026-12-18 — Restore sixteen-note real-time performance gate

- User instruction: restore a 16-note performance test. The excluded 12-note performance test remains excluded.
- Added a 16-note simultaneous MIDI workload to the real JUCE `AudioProcessor::processBlock` integration test, rendering the same slightly-over-one-second block sequence used by the six-note diagnostic.
- The test records wall-clock render duration, computes RTF against the exact rendered sample duration (`sampleCount / 48,000`), and requires RTF < 1.0. It also checks finite, non-clipping, non-silent output and MIDI event consumption.
- The 6-note performance gate remains unchanged. The 12-note section remains functional-only: no timer, elapsed-time report, RTF, or performance threshold.
- Updated the CMake test description and status record to distinguish the 6-/16-note performance gates from the 12-note functional check.
- This restores a test; it does not claim the engine currently passes the 16-note gate. Windows Actions must execute the updated source before reporting its measured result. Acoustic/listening approval remains NOT APPROVED.



## 2026-12-18 — Diagnose restored sixteen-note performance gate

- Windows PR Actions run #791 (50214648464, source 7208be25) compiled Standalone/VST3 successfully, then failed CTest 14/15. The only failed test was the restored 16-note JUCE processBlock real-time gate.
- Measured 16-note RTF was 1.23863 (1,241.93 ms to render the approximately one-second sequence); six-note RTF was 0.775591. The 12-note test remained functional-only and emitted no elapsed-time or RTF metric.
- Isolated soundboard profiling measured 305.002 ms/s with zero queried bridge ports, 358.896 ms/s with one, 518.383 ms/s with four, and 729.358 ms/s with eight, retaining all 1,083 modes. This shows spatial-projection cost but does not separate course and board costs in the actual 16-note processor path.
- Added a 16-voice course/board split profile to PhysicsComponentProfileTests.cpp. It is diagnostic only and adds no timing pass/fail gate. The next Windows run can distinguish per-voice course cost from shared-board cost at the 16-voice workload.
- No threshold was relaxed, no modes or FP64 calculations were removed, and no 12-note performance measurement was reintroduced. The 16-note RTF<1.0 gate remains. Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Profile sixteen-voice bottleneck and precompute free-mode acceleration coefficients

- Windows Push run `50216202083` checked out commit `a6a891f`, built Standalone/VST3 successfully, then failed CTest 14/15 solely on the restored 16-note RTF gate. Six-note RTF was 0.828874; 16-note RTF was 1.48044. The 12-note render remained functional-only.
- The new 16-voice component profile measured 1,250.01 ms course time and 881.355 ms shared-board time over 48,000 output samples. Course integration is the largest individual measured cost, with the shared board also material.
- In the sustained free-string branch (hammer contact absent and damper lifted), precompute `K/m` and `C/m` per mode during `prepare()`. Runtime acceleration is evaluated directly as `-(K/m)q-(C/m)v`; the bridge reaction uses the same modal coupling `-g*a`. This is an algebraic rearrangement of the existing FP64 equations, avoids repeated per-sample mass-inverse scaling, and does not change integration substeps, modal count, contact law, damping values, or the contact-aware branch.
- The contact/hammer/damper path is untouched. The optimization is a candidate only: full Windows physics regressions, energy/work residuals, and 16-note RTF must be checked before accepting it. No threshold is relaxed; no 12-note timing is restored; acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Specialize free-string modes during damper fall

- Windows push Actions run `50217699873` built the Windows Standalone and VST3 targets successfully. The complete CTest run reported 14/15; the sole failure was the restored 16-note JUCE processBlock performance gate: 1,251.18 ms / approximately 1 s, RTF 1.24785. Six-note RTF was 0.788382. The 12-note check emitted signal-integrity results only and did not time the render.
- The matching 16-voice component profile measured 1,243.71 ms course time and 989.019 ms board time over 48,000 samples. The prior precomputation of base stiffness/damping per modal mass was not sufficient to pass the real-time gate.
- Code inspection showed that the sustained-note optimization branch was only selected when both hammer contact and damper contact were absent. During a held note the hammer is clear but the damper is gradually falling, so the generic modal lambda still performed per-mode branching, modal force construction and inverse-mass conversion for most of the render.
- Added `damperDampingPerMass = damperDampingCoefficient / modalMass` at preparation. The no-hammer branch now evaluates acceleration directly as `-(K/m)q - ((C/m) + (C_d/m) d)v`, where `d` is the live damper-contact state, and obtains the reciprocal string-to-bridge reaction from the same acceleration. This preserves FP64 state, all 32-or-fewer retained string modes, all physical damping terms, bridge coupling, hammer-contact behavior, and the existing substep count. Only algebraic grouping and the selected implementation path changed.
- This is an unvalidated optimization candidate, not a performance success. Next required checks: Windows compile; full physics, energy/work and processor tests; compare 16-note RTF against <1.0; inspect any numerical residual drift from the changed operation order. No test threshold or physical parameter may be weakened. No 12-note timing may be added. Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Add material-axis rotation and full orthotropic bending coupling

- Development priority is now physical engine/model development rather than performance tuning. The 16-note real-time gate remains in the test suite, but it is not the active engineering objective for this phase. No modal truncation, precision reduction, physical-term removal, or relaxed acceptance threshold is authorized.
- The existing plate element assumed the spruce/material principal axes were aligned to global mesh x/y. This is too restrictive for a piano soundboard whose grain and orthotropic axes may vary relative to the geometric mesh.
- Extended the Kirchhoff bending constitutive tensor in the engineering-curvature basis `[kxx, kyy, 2*kxy]` to retain the full symmetric matrix, including rotated-axis `D16` and `D26` terms. Added a tensor rotation operation from the principal material axes into global element axes.
- Updated the 16-DOF C1 Hermite element stiffness integration to include both cross-coupling terms. Added full 3x3 constitutive positive-definiteness checks (leading principal minor and determinant), rather than checking only the unrotated 2x2 normal-bending block.
- Added regressions for zero-angle identity, 90-degree longitudinal/transverse exchange, nonzero oblique D16/D26, isotropic rotational invariance, and a constant-curvature element patch-energy check with D16/D26 included.
- This is a constitutive/element foundation step only. The mesh assembly API still needs an explicit material-angle field and per-element angle mapping; the production soundboard still does not consume coupled 2-D FEM eigenvectors. Do not describe the complete 2-D coupled model as integrated until sparse generalized eigenanalysis, physical boundary/support geometry, and production modal projection are implemented and validated. Windows Actions validation is pending. Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Carry grain orientation into structured plate assembly

- Extended `StructuredOrthotropicPlateMesh::assemble` with an optional element-major material-angle array. When supplied, each element rotates the full D11/D22/D12/D16/D26/D66 bending tensor before local stiffness integration; when omitted, the existing principal-axis behavior is preserved.
- The element count must exactly match the orientation array length. Non-finite or physically inadmissible orientations are rejected, and failed matrix assembly does not publish a partial CSR pair.
- Added a two-element mixed-grain regression. It independently assembles each rotated 16-DOF element into a dense reference and compares every global CSR stiffness and mass coefficient. The test also verifies that grain orientation changes stiffness but not the consistent translational mass matrix, and rejects wrong-length/NaN angle arrays.
- This advances the 2-D FEM foundation but does not yet supply actual soundboard grain-angle maps, real geometry/support boundaries, a sparse generalized eigensolver, or production modal integration. These remain required before retiring the old production product-mode model. Windows Actions validation pending; no acoustic approval claimed.


> **2026-12-18 — Windows compile failure correction (source `fb5e1f44` → `4a275381`):** The latest Windows run `50224812414` completed CMake configuration and compiled the Standalone/VST3 targets, but the aggregate build failed while compiling `tests/physics/OrthotropicPlateMeshTests.cpp`: `invalidK` and `invalidM` were referenced in the per-element orientation rejection checks before declaration (MSVC C2065 at line 121/124). Moved the local sparse-matrix declarations before their first use; no solver, material, element, production audio, precision, or test tolerance was changed. New Windows run `50235569190` is queued for commit `4a275381`; tests and artifacts have not yet run. The source failure is corrected, not yet build-verified. Acoustic approval remains **NOT APPROVED**.


## 2026-12-18 — Add sparse generalized Lanczos eigenanalysis

- Added `SparseGeneralizedSymmetricEigen`, an offline FP64 iterative solver for the generalized symmetric problem (Kx=\\lambda Mx), accepting the existing symmetric CSR stiffness and mass operators directly. It does not densify the full plate matrices.
- The operator application is matrix-free over CSR. Each Lanczos step solves (Mz=Kq) with diagonally preconditioned conjugate gradients, then uses full two-pass M-inner-product reorthogonalization. The reduced tridiagonal problem is diagonalized separately to extract the requested lowest eigenpairs.
- Results include eigenvalues, M-orthonormal eigenvectors, iteration count and a Lanczos terminal residual estimate. The solver rejects malformed CSR, non-finite values, failed/non-positive mass solves and non-positive Ritz values.
- Added a Windows CTest target with a deterministic diagonal generalized problem whose exact eigenvalues are 1, 4 and 9, plus an M-orthonormality check.
- The solver is not yet connected to mesh assembly, physical support constraints, ribs/bridge/rim, or production soundboard state. It has not yet passed Windows Actions; do not claim FEM integration or acoustic validity.
- Previous run 50235569190 passed Windows Standalone/VST3, CTest and artifact upload for source 4a275381. That result does not validate this new solver. The final source head 3bb72254 has Actions queued. Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Extend sparse eigen regression to coupled mass matrices

- Expanded the sparse generalized eigen test with a symmetric, non-diagonal positive-definite mass matrix and a coupled stiffness matrix.
- The sparse eigenvalues are compared against the existing small dense generalized solver as an independent numerical reference. Each returned sparse eigenvector is also checked directly against (Kx-\\lambda Mx=0).
- The diagonal three-mode case continues to verify exact eigenvalues and M-orthonormality. The non-diagonal case exercises the iterative mass-matrix solve rather than only the diagonal special case.
- Added the dense reference implementation to this test target only; the new sparse solver itself continues to operate on CSR matrices and does not densify the full FEM problem.
- Source commit: `c20a5bd4`. Windows Actions are pending; no successful build/test result is claimed for this commit. Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Implement Euler–Bernoulli rib section element

- The plate mesh currently has four C1 Hermite DOFs per node, but a soundboard's longitudinal ribs are not represented in its stiffness or mass operators. Added a dedicated FP64 two-node Euler–Bernoulli beam element as the first structural-rib building block.
- The element returns the standard symmetric bending stiffness matrix (EI/L³ scaling) and consistent mass matrix (ρAL/420 scaling). Its DOF order is [w1, θ1, w2, θ2]. The intended conforming mapping is [w, wx] for x-directed ribs and [w, wy] for y-directed ribs.
- Regression checks rigid translation and rigid rotation nullspaces, positive bending energy under relative displacement, matrix symmetry and exact mass conservation. Invalid/zero geometric and section inputs are rejected.
- Important boundary: the element is not yet coupled into the plate's global CSR K/M matrices. The next step is a sparse assembly API that inserts rib contributions into the shared plate-node DOFs, followed by orientation/placement and eigenfrequency-shift tests. Windows Actions validation pending; acoustic approval NOT APPROVED.


## 2026-12-18 — Assemble rib lines into the coupled plate CSR matrices

- Added OrthotropicPlateRibAssembly::addRibLine, merging Euler–Bernoulli stiffness and consistent mass contributions into the plate's sorted CSR K/M matrices without independent beam coordinates or penalty springs.
- X ribs map local beam DOFs to plate [w, wx]; Y ribs map to [w, wy]. Segments share displacement and directional slope at every mesh node.
- The API validates both CSR operators and dimensions, constructs replacement matrices off to the side, and publishes only after both K and M are complete. Invalid requests do not partially mutate the input operators.
- Added regression for both axis mappings, global symmetry, slope coupling and exact combined translational mass conservation.
- This is a real plate/rib generalized-eigenoperator assembly foundation, not yet a piano-specific soundboard: rib section maps, bridge structure/attachment, rim/frame boundary geometry, prestress and production coupling remain outstanding. Windows Actions validation pending; acoustic approval NOT APPROVED.


## 2026-12-18 — Diagnose Windows Actions failure for plate/rib assembly

- Run 50238128271: MSVC configuration and standalone/VST3 compilation succeeded; 16/18 CTest tests passed.
- The rib assembly test's first failure was an invalid expectation that the global CSR nonzero count must grow. Existing plate stiffness/mass sparsity may already contain all beam-coupled coordinates, so correct assembly can change values without adding structural nonzeros. Corrected the regression to compare assembled operators directly against the pre-rib plate operator and independently verify a nonzero mass contribution.
- The second failure is the retained 16-note processor performance gate: measured render time 1.21964 s for a 1 s interval (real-time factor 1.2164). This remains a real failure. It is recorded rather than hidden, waived, or "fixed" by reducing FP64 precision. Performance optimization is deferred until the physical engine model is complete, as requested; the 16-note gate remains active.


### 최신 Windows Actions 대응 — 2026-12-18 (commit b0bb65f)

- Run 50239459832 / Windows x64-MSVC: Configure 성공, Standalone/VST3 빌드 성공, CTest 17/18 통과. Artifact 단계는 CTest 실패로 skip.
- 이전 실패였던 `gameand_orthotropic_plate_rib_assembly_tests`는 새 회귀 조건(행렬 nonzero 개수 증가 요구 대신 실제 global stiffness 계수 차이 및 mass contribution 검사)으로 변경된 뒤 통과했다. 따라서 해당 테스트 실패는 수정되었다.
- 남은 유일한 실패는 실제 JUCE `processBlock` 16음성 RTF gate: 1067.84 ms / 1 s = 1.065. 6음성은 661.029 ms (RTF 0.661029), 12음성은 기능 진단만 수행. 별도 physics component profile은 서로 다른 격리 진단이므로 실제 processBlock 시간과 합산하거나 동일한 측정으로 해석하지 않는다.
- 조치 결정: 성능 gate를 삭제하거나 완화하지 않는다. FP64, 모델 차수, 물리 적분 정확도를 낮추지 않는다. 사용자의 지시에 따라 엔진 물리 모델을 먼저 완성하고 성능 최적화는 후속 단계로 미룬다. 현재 Actions 실패는 숨기지 않고 기록하며, 다음 작업은 결합 2-D 향판의 실제 구조 모델(브리지/리브/림 지지 포함) 완성에 집중한다.
- Documentation policy run 50239459847 성공. 청음 승인 및 악기 완성 판정은 여전히 NOT APPROVED.


## 2026-12-18 — Asymmetric piano-rim boundary foundation

- Replaced the single uniform edge-foundation parameterization with four independently configurable boundaries (left/right/bottom/top), each carrying separate transverse and rotational support stiffness in FP64.
- Kept the homogeneous overload as a compatibility wrapper; the new physical model can represent asymmetric rim/frame attachment without imposing equal support on all four sides.
- Added regressions for a single compliant edge, a rotation-only edge that leaves rigid translation unpenalized, and rejection of invalid per-edge coefficients. Existing uniform-boundary energy and affine-tilt tests remain.
- This is a boundary-condition building block, not a calibrated rim model: actual edge maps and frequency-dependent frame/rim impedance still require instrument geometry and measurements. Windows x64/MSVC validation pending; no acoustic approval claimed.


## 2026-12-18 — FP64 orthotropic plate geometric stiffness from membrane prestress

- Added a four-node C1 Hermite element operator for the initial-stress contribution \(K_G=\int(N_{xx}w_{,x}v_{,x}+N_{yy}w_{,y}v_{,y}+N_{xy}(w_{,x}v_{,y}+w_{,y}v_{,x}))dA\). The three in-plane membrane resultants are supplied independently in SI units and may vary by element in the later global assembly.
- The operator is separate from bending rigidity and mass; it preserves FP64 and does not invent a crown or infer downbearing forces. Tensile and compressive signs are retained, allowing tangent-stiffness and buckling studies.
- Regressions check symmetry, exact constant-slope energy in both axes, the in-plane shear cross term, exact zero-stress behavior and rejection of non-finite stress. This element operator is not yet assembled into global K or derived from a solved piano equilibrium; those remain subsequent milestones. Windows validation pending; no acoustic approval claimed.

## 2026-12-18 — Assemble element membrane prestress into the global 2-D plate operator

- Extended `StructuredOrthotropicPlateMesh::assemble` with an optional element-major field of in-plane membrane resultants `[Nxx, Nyy, Nxy]` in N/m. Each element now adds its C1 Hermite geometric-stiffness matrix to the bending tangent stiffness before global CSR assembly.
- The existing call signature remains source-compatible through default arguments. The prestress field must be empty or contain exactly one finite triplet per element; tensile and compressive signs are preserved by the element operator. Invalid or overflowed local tangent coefficients abort assembly without publishing a partial matrix pair.
- Added a two-element mixed-sign regression that independently forms each local bending-plus-geometric matrix and compares every global CSR coefficient against a dense reference. It also checks global symmetry, verifies that prestress changes stiffness but not consistent mass, and rejects wrong-sized/non-finite stress fields.
- This connects the geometric-stiffness operator to the global 2-D FEM tangent matrix, but it does **not** calculate membrane stress from piano construction equilibrium, crown, rib/bridge downbearing, or a nonlinear in-plane displacement solve. The supplied stress field is an explicit structural input, not a calibrated piano stress map. The resulting operator is not yet connected to the sparse generalized eigensolver or production soundboard.
- FP64 is retained. No 1,083-mode legacy product model was used as a reference or fallback in this implementation. Windows x64/MSVC Actions validation is pending; no acoustic/listening approval is claimed.



## 2026-12-18 — Production multi-course / shared-board discrete power-port solve

- Source base: 78c6ff2e933d9c405c45a1a670d8cd1ff7014a70 (Stage 12 replacement). This is a distinct follow-on engineering stage; the user explicitly relaxed the former 12-stage/12-commit cap.
- Replaced the active processor's staggered sample-held geometric board port with one simultaneous eight-zone fixed-point solve. For each candidate zone-force vector F, every active CoupledPianoCourse trial is replayed from its identical pre-sample state using the board's affine next-sample midpoint displacement and force-conjugate discrete velocity. The resulting course reaction forces are distributed back to the same eight zone coordinates. After convergence or the bounded iteration limit, the final replayed states are committed once and the force vector advances the plate once.
- Added shared Soundboard force-distribution and affine prediction methods so interpolation and force distribution use one coordinate convention. Coefficients and modal state remain FP64; all 48 current coupled plate modes remain enabled; the full 2-D orthotropic eigenmodel remains the production board basis.
- Added a fixed-size course replay workspace to the processor; no heap allocation, lock, or variable-size container was introduced in the audio callback. The solve is bounded to 32 iterations. Processor diagnostics expose the last sample's iteration count, residual in newtons, and convergence flag. A single-note and the existing 16-note JUCE processBlock test now assert convergence and bounded residual; the 16-note real-time gate remains unchanged.
- Equations and units: board port maps are x_mid = x0 + Cx F (m) and v_d = v0 + Cv F (m/s), where F is the 8-zone force vector (N), Cx is m/N and Cv is (m/s)/N. Each course's time-averaged interface reaction (N) is distributed using the same linear bridge-zone interpolation weights as the board force map. Fixed-point residual is the infinity norm of measured minus guessed forces (N); relative stopping threshold is 1e-10 times max(1 N, maximum measured zone force).
- Boundary/initial conditions: each iteration starts from the same physical course state at the beginning of the output sample; the soundboard affine maps are evaluated from its current pre-sample state. No subsystem advances during the iterations. The final replayed course states are committed once, then the board advances once with the measured zone loads.
- Calibration status: existing board geometry/material, bridge contact stiffness/damping, modal residues and radiation parameters remain provisional and are not fitted to a named piano. This numerical coupling change does not calibrate those parameters.
- Numerical/physical status: synchronized force and port velocity use the discrete affine recurrence rather than instantaneous geometric velocity. This removes the specifically measured velocity mismatch from the production coupling input. Full global energy closure remains unproven because the interface spring potential and internal substep work still require an end-to-end ledger; a bounded fixed-point residual is not a conservation proof. No damping, gain, precision, modal count, or acceptance tolerance was relaxed.
- Audio-thread behavior: fixed-size storage only, no allocation/lock; each iteration replays every active course. Worst-case CPU cost can increase substantially with active polyphony and must be measured by the retained 16-note real-time gate. Optimization is deferred until the coupled model passes physical correctness gates.
- Validation: Windows x64/MSVC Actions for the previous source head is run 50302684212 and was still compiling at the time of this entry; it does not validate this new source. New commit Actions and exact CTest metrics/artifacts are pending. Acoustic/listening approval remains NOT APPROVED.


## 2026-12-18 — Stage 14: production port-work residual and source-side pitch diagnostics

- Base source: Stage 13 commit 9e006f73dab7f11670181e107f480a3b2e1ba44b. Windows push run 50303738039 and PR run 50303747733 both completed Standalone/VST3 compilation, then failed CTest 18/20. The failing targets were the provisional mean-mobility interval in MidiSoundboardIntegrationTests (calculated 0.00136209 s/kg versus an unsupported 0.00075–0.00120 interval) and pressure-output autocorrelation A4 estimate (447.042 Hz). The 16-note gate did not execute because the processor test exited on the earlier pitch assertion.
- Removed only the undocumented aggregate conductance interval. Each 100–1000 Hz sample must still be finite and passive (conductance >= -1e-12); the aggregate calculated mean must remain finite and positive. Output is now labelled calculated/provisional, not measured. No plate material, damping, modal or gain values changed.
- Added opt-in fixed-capacity capture of the actual A4 course bridge velocity from the committed production CoupledPianoCourse state. Capture is configured before prepareToPlay, writes into a preallocated 65,536-sample FP64 array, and performs no allocation or locking in processBlock. Processor render test uses this source-side mechanical signal for the strict 440 Hz ±1% source-pitch criterion; radiated pressure autocorrelation remains a separate dominant-periodicity diagnostic.
- Added block-level production coupling diagnostics: sample solves not converged, maximum fixed-point iterations, maximum absolute port-work residual (J), and maximum relative port-work residual. Per output sample, course-side board work is summed from CoupledPianoCourse::bridgeContactBoardPortWorkJoules. Board-side work is computed from the same force-conjugate discrete-gradient velocity map as sum_z(F_z * v_d,z / sampleRate). This compares work consumed by each course replay with discrete work associated with the measured board force vector, exposing residuals from nonconvergence rather than hiding them behind a last-sample-only flag.
- Units/equations: course-side work W_c (J) is the sum of time-integrated +F_contact*v_board over active course internal substeps. Board-side work W_b (J) is sum over eight zones of F_z [N] * v_d,z [m/s] * dt [s]. Block maximum absolute residual is max_samples(abs(W_c-W_b)) [J]; relative residual is max_samples(abs(W_c-W_b)/max(abs(W_c),abs(W_b),1e-18 J)).
- A4 capture uses the live course bridge generalized velocity (m/s), not soundboard output pressure (Pa). Pressure output still reports dominant periodicity. This separates mechanical source pitch from frequency shaping by the board transfer; it is not acoustic calibration.
- No FP32 conversion, mode-count reduction, damping/gain tuning, integration change, tolerance loosening, or change to the active full 2-D orthotropic soundboard basis. The 16-note real-time RTF <1.0 gate remains active and can now execute after the source-side A4 test.
- Validation: Stage 13 Windows runs 50303738039 (push) and 50303747733 (PR) both built Standalone/VST3 but failed 2/20 CTest for the two issues above; no artifacts uploaded. Stage 14 source has not yet been built or tested. Documentation policy runs 50303738086 and 50303747162 passed on Stage 13 source; new source requires fresh policy and Windows runs. Listening approval remains NOT APPROVED.


## 2026-12-18 — Stage 15: sample-rate-specific plate basis and port-work failure diagnostics

- Source base: Stage 14 commit 6b7f4048c7f8b9872ee070f4e15acb8affb75cf9. Windows Push run 50305879809 and PR run 50305889404 both compiled Standalone/VST3 and then failed 2 of 20 CTest targets. The low-rate integration test found that the soundboard retained all 48 requested modes at 22.05 kHz, including modes above 0.45 times the output sample rate. The production processor test failed the strict relative course/board discrete port-work residual gate (< 1e-8).
- Implemented in `source/physics/CoupledOrthotropicPlateSoundboard.h`: the offline eigensolve still requests the configured mode budget, then the time-domain basis retains only eigenfrequencies strictly below (0.45 f_s). The full-mesh eigenvector matrix is row-major by DOF and mode; active columns are compacted row by row, and the eigenvalue/frequency/residual arrays are truncated consistently. `p.plate.eigen.modeCount` is updated to the active basis size before spatial shape evaluation and recurrence construction. The modal eigenvectors remain the generalized solver's mass-normalized vectors; no scalar precision conversion or mode-shape approximation was introduced.
- Implemented in `source/physics/ModalPiano.cpp`: the Soundboard wrapper no longer rejects a valid sample-rate-dependent active count merely because it is below the configured maximum of 48. It requires a nonzero count, no count above the mode budget, and a highest active frequency strictly below (0.45 f_s). At 48 kHz the 48-mode budget is retained; at 22.05 kHz the cutoff is 9,922.5 Hz and higher modes are excluded.
- Regression coverage: the existing 22.05 kHz integration test still checks that active count is nonzero and below 48 and that the last active frequency is below 9,922.5 Hz; the 48 kHz production test continues to require all 48 modes. No acceptance limit was relaxed.
- Production port-work follow-up: the single-note and 16-note JUCE render tests now print both the maximum absolute work residual (J) and maximum relative residual before enforcing the unchanged (10^{-8}) relative threshold. This is measurement instrumentation only; it does not repair or conceal the outstanding work mismatch. The source-side work identity still needs to be demonstrated by the actual Windows test results, and any further correction must preserve force/velocity power conjugacy.
- Commit sequence on `physics/soundboard-modal-redesign`: `55d22009d62696db3ff8177e4b2bd2453973cef5` (active eigenmode compaction), `0cebd9eafda2ecb47475a2e391c60607a3771fc7` (Soundboard wrapper cutoff check), `e0dfcd555c3dc151e32c554565e91519bfd44f77` (absolute/relative diagnostics), and `af54dc9ea15fbc1abdd4ce6e5fd3a02983a904ce` (correct C++ newline escapes in those diagnostics).
- Mandatory CI history: intermediate Windows candidate runs #929 (50312232648), #930 (50312238216), #931 (50312247182), #932 (50312258316), #933 (50312273616), and #934 (50312282022) were superseded/cancelled as the branch advanced; no build/test/artifact result is inferred from those cancelled jobs. Final-source Windows Push candidate #935 (50312400721) and PR candidate #936 (50312412199) were queued/in progress at the time of this entry. Documentation-policy runs are tracked separately from binary validation.
- No piano material constants, bridge stiffness/damping, felt model, force gain, polyphony policy, 2-D orthotropic plate formulation, FP64 state, or integration accuracy was reduced. No acoustic parameter has been calibrated by this change. The existing 16-note real-time performance gate remains active.
- Outcome: Stage 15 is an engineering candidate pending final-source Windows build and CTest. Even if CI passes, that will not establish realistic piano timbre or substitute for listening and physical calibration. Listening approval remains **NOT APPROVED**.


### Stage 15 CI status correction — 2026-12-18

- After the Stage 15 entry was written, PR Windows candidate #936 (run ID 50312412199) completed as **cancelled** when the PR branch advanced with documentation-only commits. It did not reach a valid build/test conclusion and is not evidence for or against the source.
- The source commit under test remains `af54dc9ea15fbc1abdd4ce6e5fd3a02983a904ce`. Its Push Windows candidate #935 (run ID 50312400721) remains **in progress** at the latest check: Configure passed; Standalone/VST3 build is running; CTest and artifact collection have not started.
- Documentation-policy runs #884 (50312400680) and #885 (50312412180) passed. These do not validate the C++ source.
- No Windows CTest outcome, downloadable artifact, or acoustic acceptance is claimed until the push run reports its completed result.


## 2026-12-18 — Stage 16: remove port-work cancellation and test real modal cutoff

- Base source: Stage 15 commit `cf924add0268616fa8620216db4a37ccf8fe99e7` (after the Stage 15 code/test fix series). Prior Windows Push candidate #935, run ID 50312400721, compiled Standalone/VST3 successfully but failed 2/20 CTest.
- Failure evidence from #935: `gameand_midi_soundboard_integration_tests` rejected the low-rate production board because active modes equalled 48; `gameand_processor_render_tests` rejected the single-note production work residual. The single-note diagnostic printed maximum absolute residual (1.23373\times10^{-22}) J and maximum relative residual (2.49772\times10^{-7}). A4 source-side estimate was 444.075 Hz, within the existing 440 Hz ±1% gate; single-note RTF was 0.663806.
- Low-rate spectral test correction: the production board asks for 48 lowest modes, and its measured/solved first 48 are all below the 22.05 kHz safety cutoff (0.45f_s=9,922.5) Hz. An active count of 48 is therefore physically valid; a test requirement that it must be less than 48 was a false assumption, not evidence of aliasing. The production assertion continues to require a non-empty active basis, no more than the configured 48-mode budget, and highest active frequency strictly below the cutoff. No production mode count or frequency was forced downward.
- Added a genuine pruning regression in `tests/physics/CoupledOrthotropicPlateSoundboardTests.cpp`: a short-geometry 2-D orthotropic plate requests six modes whose spectrum straddles the 22.05 kHz cutoff. It requires a non-empty reduced basis and verifies the highest retained mode is below (0.45f_s). The existing standard-geometry fixture continues to verify the full six requested modes are retained at 48 kHz. This directly exercises the generic frequency filter and row-major DOF eigenvector-column compaction.
- Port-work root cause: the substep ledger reconstructed board velocity as `bridgeVelocity - contactRelativeVelocity`, while the same relative velocity was itself computed as `bridgeVelocity - externalBoardVelocity`. When the board velocity was much smaller than the moving course bridge velocity, subtracting the two nearly equal bridge-scale values discarded significant digits in the board velocity. The absolute residual was extremely small, but the net-work-normalized ratio was magnified by this cancellation.
- Production correction in `source/physics/CoupledPianoCourse.cpp`: compute the board port velocity from the exact state consumed by `evaluate()`: for the external production port, use the stored `externalBoardVelocity` directly; for an internal modal board, sum `boardShape[i] * boardVelocity[i]` in the same order as `evaluate()`. Capture the beginning-of-substep value before the first half-step and the endpoint value before the second half-step. Course bridge and relative-velocity work ledgers remain unchanged; no force law, integration interval, damping, precision or tolerance is altered.
- Added `tests/physics/CoupledPianoCourseTests.cpp` regression with an imposed board velocity of (10^{-8}) m/s alongside the much larger moving-course bridge. It compares the exported board-port work against sample-average force × exact imposed velocity × sample period at a strict relative bound. This specifically falsifies the prior subtractive-cancellation behavior.
- Corrected `tests/physics/MidiSoundboardIntegrationTests.cpp` so the 22.05 kHz production basis is accepted when all 48 requested lowest eigenmodes are already below the cutoff; it prints active count, highest active frequency and the numerical cutoff for the runner record. It does not weaken the frequency ceiling.
- Commit sequence: `04cad490daa8b1bdcf0120cfbc138eee34236f5d` (direct port velocity); `3fe7f5f7cfd1ba4e4b2cea9f28d1f643e88573d3` (small-velocity regression); `1f29201bb7bbd883e18f5e16b98ce5c01373e8d9` (correct low-rate mode-count assertion); `cf924add0268616fa8620216db4a37ccf8fe99e7` (true spectral pruning regression).
- Validation: final Stage 16 source is under Windows Push candidate #951, run ID 50315637012. At log time it is in Configure; Standalone/VST3 compilation and CTest have not started. Documentation-policy Push #908 and PR #909 passed. The PR Windows candidate #952 was queued at the source head; documentation-only follow-up commits may supersede that run, so it is not assumed to be validation evidence.
- No FP64 state, coupled 2-D orthotropic plate formulation, material properties, damping, bridge stiffness, integration accuracy, polyphony setting, or test tolerance was reduced. The existing 16-note real-time gate remains enabled. Physical calibration, global energy closure and listening approval remain open.
- Outcome: Stage 16 source is pending Windows build and CTest. Acceptance remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## 2026-12-19 — Stage 17: accelerate the eight-port fixed-point coupling without relaxing work closure

- Starting source: `95e2e5c0d497d98502ea6a1e566cf351f82239f0`. Windows Push #960 (run `50325993452`) and PR #961 (run `50326005623`) both completed Standalone/VST3 compilation successfully, then failed CTest **19/20** in `gameand_processor_render_tests`. Documentation-policy runs #922 (`50325993449`) and #923 (`50326005601`) passed.
- The prior Stage 16 hypothesis that the production work mismatch was primarily a board-velocity subtraction issue was not sufficient. The direct board-velocity read and separate small-velocity regression passed, but the production JUCE render still failed before the Stage 16 follow-up. In #960/#961 the tighter coupled solve reduced the single-note maximum relative discrete port-work residual to **6.07265e-11** (absolute **1.44002e-25 J**), satisfying the unchanged (10^{-8}) work gate.
- The new failure was measured in the six-note real JUCE processBlock path: **2.07302 RTF** on #960 and **2.12505 RTF** on #961. The six-note test failed before the 16-note timing gate was reached; no 16-note RTF result exists for these runs. The 16-note performance and work-closure gates remain enabled and unchanged. Both jobs had 19/20 CTest cases pass; no binary artifact was uploaded.
- Root cause of the performance cost: each output sample replays every active `CoupledPianoCourse::renderOneSample()` from its pre-sample state for every fixed-point iteration. Tightening the residual target from (10^{-10}) to (10^{-13}) preserves work closure but increases repeated full course integration.
- Stage 17 applies a depth-one Anderson secant extrapolation to the eight-dimensional bridge-zone force fixed point. It leaves the target equation and (10^{-13}) convergence tolerance unchanged. The extrapolated update is accepted only when the secant scalar is finite and bounded and the correction remains inside a two-residual local trust region; otherwise the iteration falls back to the existing Picard update. Course state is still committed once, and force/work checks are not relaxed.
- The six-note processor test now also reports the maximum iteration count and maximum relative port-work residual, and explicitly enforces six-note convergence/work closure before the real-time test. This makes the next result distinguish solver nonconvergence, power-port mismatch and CPU cost. The existing 16-note performance gate remains unchanged; 12-note timing remains disabled.
- Superseded Windows candidates #958/#959 (runs `50325833514`/`50325842779`) were cancelled and are not validation evidence. Stage 17 Windows validation is pending for the new source commit. FP64, all requested plate modes, string modes, substep accuracy and physical parameters are unchanged. This engineering candidate remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## 2026-12-19 — Stage 18: restore only dynamic course state during port-solver replays

- Stage 17 Windows Push #962 (run `50328838669`) and PR #963 (run `50328849385`) both compiled Standalone/VST3 successfully but failed CTest 19/20 in the six-note processor timing gate. Six-note RTF was **2.73719** / **2.80936**; maximum fixed-point iterations **5**; maximum relative work residual **8.13467e-14**. Single-note work residual reached **1.48246e-15**. Both artifact upload steps were skipped.
- The synchronized processor-path cost is considerably higher than the isolated one-course plus soundboard profile. The trial loop repeatedly copied an entire `CoupledPianoCourse` object, including all immutable modal coefficient arrays, before each algebraic replay, and copied the complete object back on commit. Those coefficients are identical for the lifetime of a voice.
- Stage 18 adds `CoupledPianoCourse::copyDynamicStateFrom()`. Each voice's trial workspace receives a full prepared course copy once at note-on; subsequent fixed-point replays restore only the time-varying string/hammer/bridge/damper/port state. The final course commit is also state-only. Static modal masses, stiffness/damping coefficients, frequency tables, coupling coefficients, parameters and integration constants are not touched. A full-object fallback remains for an uninitialized or incompatible workspace.
- Added a direct continuation regression: two independently prepared matching courses start from the same restored dynamic state and must produce matching next-sample output, energy and contact-force state. This tests that the state-only copy preserves the actual physical trajectory.
- Added session-wide counters that accumulate port-solve iteration mean/maximum, failed solve samples and maximum work residual from `prepareToPlay` through all host `processBlock` calls. The six-note processor regression now measures the full render interval rather than only the final host block, and the single-/six-note work gates use cumulative maximum residuals. Existing CTest and 16-note timing limits remain unchanged; 12-note timing remains disabled.
- The secant fixed-point equation, (10^{-13}) force residual target, (10^{-8}) work-closure limit, FP64 arithmetic, all 48 soundboard eigenmodes, string mode counts and internal substep selection are unchanged. No 16-note result exists yet for Stage 17 because the six-note gate failed. Stage 18 awaits Windows x64/MSVC validation. Listening approval remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## 2026-12-19 — Stage 18 CI failure audit and Stage 19 compile correction

- Inspected completed Windows x64/MSVC Push #964 (run `50331768413`) and PR #965 (run `50331781550`). Both configured successfully, then failed in the Standalone/VST3 build step before CTest.
- The primary compiler error was MSVC C2365 in `source/PluginProcessor.h`: the private data member `bridgePortSolveFailureSamplesSincePrepare` reused the exact name of the public getter. The getter body then resolved its return expression to a member-function pointer rather than a `uint64_t` value, which caused downstream C3867/C2440 and assignment/increment errors in `PluginProcessor.cpp`.
- This is a source naming collision in the Stage 18 cumulative diagnostic addition, not a physics or numerical failure. No coupled-course test, processor render test, 6-note RTF, 16-note result or artifact was produced by these runs.
- Stage 19 renames the backing store to `bridgePortSolveFailureSampleCountSincePrepare` while retaining the public `bridgePortSolveFailureSamplesSincePrepare()` getter. The reset and increment sites use the renamed storage. No runtime algorithm, force tolerance, work tolerance, precision, modal budget, string mode count, substep count, or acceptance gate is altered.
- The next Windows run must first prove Standalone/VST3 compilation, then the full CTest suite including dynamic-state continuation, full-render work closure and six-note real-time timing. The 16-note gate remains enabled and must be reached only after earlier gates pass. No listening approval is implied.


## 2026-12-19 — Stage 20: shared affine port-map batching

- Stage 19 Push #966 / PR #967 compiled successfully and passed 19/20 CTest. Both failed only the 16-note real-time gate. Push RTFs: six-note **2.03904**, 16-note **4.09483**. PR RTFs: six-note **1.69835**, 16-note **3.43438**.
- Dynamic-state continuation passed; six-note solve max iterations **5**, failed samples **0**, max relative work residual **1.00041e-10**. Twelve-note functional output passed; no timing gate applies to it. No artifact was produced.
- Source audit found redundant per-course calculations of the same two 8-term soundboard affine rows. Stage 20 evaluates all eight port displacement/velocity outputs once per force guess and interpolates adjacent values for each note. The original scalar API remains as an independent reference.
- Added equivalence coverage for seven mixed-sign force vectors and thirteen positions, including endpoints and between-zone points. No physical equation, FP64 operation, coefficient, mode count, substep, solver tolerance, work limit or real-time gate was reduced. Windows x64/MSVC validation is pending.


## 2026-12-19 — Stage 21: six-/sixteen-note timing acceptance removed

- User explicitly directed that six-note and sixteen-note performance checks be ignored. This supersedes earlier log entries that described those timing gates as mandatory; those earlier statements remain historical records, not current policy.
- Stage 20 Windows Push #968 (run 50335743961) and PR #969 (run 50335754347) both compiled Standalone/VST3 but CTest passed 19/20 because the 16-note RTF assertion failed. Push: six-note RTF 2.0177 and sixteen-note RTF 4.04277. PR: six-note RTF 1.27368 and sixteen-note RTF 2.6018. These timing values are recorded as historical diagnostics only and are no longer acceptance criteria. Both artifact-collection steps were skipped; no Windows ZIP or GitHub Release artifact was produced.
- Stage 21 changes only test policy: remove six-/sixteen-note wall-clock timing and RTF calculations/assertions from tests/processor/ProcessorRenderTests.cpp; retain actual six-/sixteen-note JUCE rendering, finite/non-clipping/non-silent output assertions, production bridge-port convergence/failure checks and the existing relative work-residual limit. The 12-note functional-only check remains unchanged.
- The separate gameand_physics_component_profile_tests executable remains buildable for explicit manual diagnostics, but its CTest registration is removed so it no longer runs as an automated six-/sixteen-voice timing profile.
- No production physics, solver, coefficient, FP64 precision, plate/string mode count, integration substep, or physical/work tolerance changed. Windows x64/MSVC validation of this revised test policy is pending. Listening approval remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


- Stage 21 Windows Actions were triggered for source commit [49bf5bb81f2526b8f21f59f916d1f31481d9c00b](https://github.com/udjd2772/Gameand/commit/49bf5bb81f2526b8f21f59f916d1f31481d9c00b): Push candidate #970 / run 50339160435 and PR candidate #971 / run 50339171082. Documentation policy Push #932 / run 50339160473 and PR #933 / run 50339171118 passed. Windows compilation and CTest are pending; do not infer a binary artifact or test result.

## 2026-12-19 — Stage 21 Windows verification and cancelled duplicate PR run

- Push candidate #970 / run [50339160435](https://github.com/udjd2772/Gameand/actions/runs/50339160435), source commit `49bf5bb81f2526b8f21f59f916d1f31481d9c00b`: Windows x64/MSVC Configure and Standalone/VST3 build passed. CTest passed **19/19**. Artifact `Gameand-Windows-x64` (ID `17245763997`, 72,499,254 bytes) uploaded; ZIP SHA-256 `7ed3c44ebd720b8295d255219d9c80e06c4fcd25955ec1912a8f66354470a1a0`.
- PR candidate #971 / run [50339171082](https://github.com/udjd2772/Gameand/actions/runs/50339171082) was cancelled during Configure when a documentation-only follow-up advanced the PR head. It did not compile, did not run CTest and produced no artifact. This is recorded as a cancelled duplicate attempt, not as a source/build failure.
- Fresh PR candidate #972 / run [50339515611](https://github.com/udjd2772/Gameand/actions/runs/50339515611) validated final PR head `93707f0163d0a2f1d830398869162de6a3652f1e`. Windows x64/MSVC Configure, Standalone/VST3 build, CTest **19/19**, packaging, artifact upload and versioned diagnostic Release publication passed. Actions artifact ID `17247460167` (72,499,274 bytes), ZIP SHA-256 `b4c25f1867aa2570541594cc4612ad36662bb4bf18684d9cf3ef569b8a545aa9`.
- Versioned [candidate-build-972 Release](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-972) publishes `Gameand-972-Windows-x64.zip`; release-asset SHA-256 `ce9d843cc23c7a094bba21a8a89f3de4d66c0de68ac52ccac56bd231359ea805`.
- Both completed CTest runs passed six-note, twelve-note and sixteen-note actual JUCE functional renders. Six-note solver mean/max iterations were `4.95213/5`, failed samples `0`, max relative port-work residual `1.00041e-10`. Sixteen-note max absolute/relative port-work residual were `1.98523e-23 J` / `2.55834e-14`. No six-/sixteen-note timing or RTF criteria were used.
- Documentation policy Push #932 / PR #933 and follow-up Push #934 / PR #935 all passed. No production physics equations, FP64 precision, modes, substeps or physical/work tolerances changed.
- Outcome: Stage 21 Windows engineering build and functional regression candidate passed. Whole-system energy closure, measured acoustic/modal calibration, and listening acceptance remain open; this is not an approved finished piano instrument.

## 2026-12-19 — Stage 22: add course-subsystem dissipative-work accounting

- Source changes: source/physics/CoupledPianoCourse.h/.cpp and tests/physics/CoupledPianoCourseTests.cpp.
- Add optional per-output-sample FP64 dissipation snapshots for string modal/distributed damper viscous loss, bridge viscous loss, private board modal viscous loss, bridge-contact dashpot loss and hereditary felt-memory relaxation.
- Damping powers are integrated at the existing velocity-Verlet substep endpoints with trapezoidal quadrature. The felt-memory power follows the derivative of the current stored hereditary felt-energy expression and the existing relaxation ODE. This adds observability only: no force, state update, integration order, coefficient or production enable flag changes; the diagnostic is off by default.
- The regression checks exact zero output for a lossless case, finite/nonnegative and individually positive accumulated channels for a damped case, and reports initial/final course energy, accumulated losses and residual for 1x/2x/4x integration refinement. It does not impose an unmeasured global energy-closure tolerance.
- The workspace dynamic-state copy preserves the last diagnostic snapshot.
- The course ledger is not an exact discrete energy identity. The board exact-recurrence ledger remains separate; no combined global course/board closure is claimed. Current production coupling uses the sample-level eight-zone fixed-point port solve, not a common internal-substep-grid monolithic solve.
- Windows x64/MSVC build and CTest are pending. All acoustic/physical acceptance remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


- Stage 22 source commit [8bea9e9f64ecccb0db367e009d5b39a97758f4f9](https://github.com/udjd2772/Gameand/commit/8bea9e9f64ecccb0db367e009d5b39a97758f4f9) started Windows Push #974 / run `50343431642` and PR #975 / run `50343442232`. Documentation policy Push #938 / run `50343431632` and PR #939 / run `50343442335` were queued. All compile/CTest/package outcomes remain pending until completed job logs are inspected.

## 2026-12-19 — Stage 22 Windows validation and balance-residual investigation

- Push #974 / run `50343431642` and final PR-head #976 / run `50343691232` both passed Windows 2022/MSVC Standalone/VST3 build and CTest **19/19**. Push artifact ID `17248332295` SHA-256 `47821940922e426ea8b6943d093150b9de2c883b743fa91804b986aa01f6dbba`; PR artifact ID `17246499944` SHA-256 `7658438728ab17c4e4fb12d14aaf2e865ad3a3923bfce7dc630672f896439e31`.
- PR #975 / run `50343442232` was cancelled during Configure following documentation sync; no compile/test/artifact. PR #976 is the replacement and tested latest head `9317bf3121325b5e54de8f9353fb5f931c2c5bce`. Diagnostic Release `candidate-build-976` published; release-asset SHA-256 `2d2d0514aba85da9572251a86601a605b867ac4c6a8097659b487cd07ffa75a2`.
- Test measured five positive finite modeled loss channels for a damped course. Values at 1x/2x/4x are logged in docs/STATUS.md. The free course lossless regression reports exactly zero.
- Crucial finding: the residual `E_final - E_initial + D` remains approximately `1.83e-4 J` and slightly increases from 1x to 4x. The test did not assert it passes; do not call it conserved. This suggests either a missing/non-conjugate work term or that the current trapezoidal endpoint-power estimates do not match the velocity-Verlet discrete energy transfer. Next work should isolate damping-kick work and hammer/string contact mapping before changing any production equations.
- No force laws, physical coefficients, FP64 state, modal budgets, substep policy or solver/work thresholds changed in Stage 22. Listening/physical acceptance remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.
## 2026-12-19 — Stage 23: split energy residual into impact and free-flight intervals

- Stage 22 Windows builds passed CTest 19/19, but the 1x/2x/4x course-energy residual remained approximately `1.83e-4 J` and increased slightly under refinement. It must not be labelled conserved.
- Added a test-only phase split: integrate the existing five-channel loss snapshots while the hammer contact is active, stop at the first no-force separation sample, record separation energy and geometric half-width, then run 12,000 further samples and accumulate free-flight losses separately.
- Report impact residual and post-separation residual individually at each integration oversampling. No unmeasured acceptance threshold is added; the existing positive/finite loss-channel checks remain unchanged.
- Purpose: determine whether the residual is primarily associated with the hammer/string contact interval (potentially a mismatch between centre-point compression and finite-patch modal force shape, or a separation-state energy drop) or with damping-work quadrature during free decay.
- This commit changes only the regression test and engineering records. No production mechanics, force map, energy function, FP64 precision, coefficients, mode counts, substeps or solver thresholds changed. Windows validation pending.
## 2026-12-19 — Stage 23 Windows result: residual localized to hammer contact

- Windows Push #978 / run `50347535731` and PR #979 / run `50347547473` both built Standalone/VST3 and passed CTest **19/19**. Push artifact `17248954154`, SHA-256 `e3d104e9cb1639dc11c4d98e594e85b9b3600d73043e49bce90bc91caa470415`; PR artifact `17249592837`, SHA-256 `7cc617ccedac5ab30611c8d792bb9411f43d6fd3aaf1644f361018774cade53d`.
- Candidate Release [candidate-build-979](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-979), release asset SHA-256 `6d54c2b3b880f76fb63565fa60cb2ac6a3a46934c9badbe30a5eeadac460e048`. Docs policy #944/#945 passed.
- Split results 1x/2x/4x: impact residual `1.83372346e-4 / 1.83365278e-4 / 1.83356135e-4 J`; free-flight residual `-2.42715051e-7 / -8.51713003e-8 / -3.35389991e-8 J`. Hammer no-force contact transition occurred after 172 output samples; geometric half-width at separation `2.44477404 / 2.44482440 / 2.44483928 mm`.
- This indicates the remaining residual is concentrated in hammer contact. It does not establish whether the cause is finite-patch modal mapping, unilateral force clamping, stored felt potential branch removal, or another contact term.

## 2026-12-19 — Stage 24: signed hammer-contact energy mismatch audit (Windows validation pending)

- Added opt-in, allocation-free per-output-sample audit fields for finite-patch modal-force projection mismatch, unilateral/clamped contact-force mismatch and felt compression potential removed at the first no-force contact separation transition.
- The finite-patch term compares the applied modal force shape `phi*sinc(k*a)` against the centre-point shape used by the existing felt potential. The unilateral term compares raw felt potential-gradient force with the existing clamp. The separation term records the signed branch-change in the existing stored-energy expression when active compression is cleared.
- These quantities are signed energy-balance mismatch terms, not physical dissipation. The diagnostic expectation is `impact residual ≈ patch mismatch work + unilateral force mismatch work - felt potential removed`, leaving the measured numerical residual explicit.
- Added dynamic-state restore coverage for the new per-sample contact audit snapshot; existing 1x/2x/4x impact/free-flight output is retained. No unmeasured conservation tolerance is added.
- No production force law, state transition, stored-energy equation, FP64 precision, modal budget, substep policy, solver threshold or polyphony timing policy changed. Windows x64/MSVC build/CTest pending.
## 2026-12-19 — Stage 24 initial MSVC compile failure and correction

- Windows Push #980 / run `50350760600` and PR #981 / run `50350771327` configured successfully but both failed in Standalone/VST3 compilation before CTest.
- The primary error was C2365: the public `lastSampleHammerContactEnergyAudit()` getter and private backing member had the same name. Rename only the private storage to `lastSampleHammerContactEnergyAuditSnapshot`; keep the getter as the public accessor.
- The diagnostic integration lambda referenced member `stepSeconds` while having an empty capture list, producing MSVC C3493/C2327/C2065. Restore explicit `[this]` capture.
- No CTest run or artifacts exist for #980/#981. Docs policy #946/#947 passed. These runs are source compile failures, not physics test results.
- The follow-up commit applies only these two compiler fixes; Stage 24 diagnostic equations, production physics, FP64 arithmetic, coefficients, modal/substep budget and tolerances remain unchanged.
## 2026-12-19 — Stage 24 second Windows failure: signed potential term was incorrectly constrained

- After the identifier and lambda-capture correction, Windows Push #982 / run `50351649522` and PR #983 / run `50351663500` both compiled Standalone/VST3 successfully.
- CTest passed **18/19** in both runs; `gameand_coupled_piano_course_tests` failed the Stage 24 ledger-validity branch. The only new sign-specific requirement was `feltPotentialRemovedAtForceSeparationJoules > 0.0`.
- That requirement was wrong. The value is a signed state-energy branch change `U_before - U_after`; it may be negative and is not a dissipated-work channel. The audit's `explainedImpactResidual` keeps the signed subtraction `patch work + clamp mismatch work - potential removed`.
- Correct the regression to require finiteness, not positivity, and print all signed contact audit terms when any ledger validity condition fails. This change affects tests only; no production source, model equation, state transition, FP64 operation or tolerance changed.
- Both CTest failures skipped artifact collection; no artifacts were produced. A fresh Windows run is required to validate the corrected diagnostic.
## 2026-12-19 — Stage 24 contact-energy audit Windows validation passed

- Final source/test record commit `a9e42f54ff0943c2c4671e6a924494ca5e64d5d8` preserves the signed `U_before - U_after` felt-potential jump; the test no longer requires it to be positive.
- Push #984 / run `50353305936`: Windows x64/MSVC Standalone/VST3, CTest **19/19**, ZIP uploaded (artifact `17253350031`, 72,514,665 bytes, SHA-256 `2200eea4cbcf1a28dc40d59d911b2ed1a1364e90e521fcec9d13acd3e07ab02b`).
- PR #985 / run `50353314985`: Windows x64/MSVC Standalone/VST3, CTest **19/19**, ZIP uploaded (artifact `17251848381`, 72,514,712 bytes, SHA-256 `e6190ef000dc046822efc3b6135e8053617342712132e4fc6eddf47e666bd455`) and [candidate-build-985](https://github.com/udjd2772/Gameand/releases/tag/candidate-build-985) published. Release asset SHA-256 `57d260a1ab03e21d08dd358c91574fe6ec131777793c15defa5227e61226d04a`.
- Both validation runs reproduced the exact same Stage 24 audit values: impact residual `1.83372346e-4 / 1.83365278e-4 / 1.83356135e-4 J`; finite-patch mismatch work `9.96082741e-7 / 9.96195422e-7 / 9.96223630e-7 J`; unilateral clamp mismatch work `3.63927055e-8 / 1.80177297e-8 / 8.98518482e-9 J`; felt-potential branch change `-1.82376233e-4 / -1.82355605e-4 / -1.82349787e-4 J`.
- Derived explained-impact residual `1.83408709e-4 / 1.83369818e-4 / 1.83354996e-4 J`; unexplained impact remainder `-3.63630553e-8 / -4.54023073e-9 / 1.13884658e-9 J`. The remainders move toward zero as the integration is refined. Free-flight residual independently decreases from `-2.42715051e-7` to `-3.35389991e-8 J` across 1x to 4x.
- This verifies the signed contact audit for the tested course fixture and explains nearly all of the earlier contact-interval mismatch. It does not establish a global energy theorem for the production shared-board system or calibrated acoustic realism.

## 2026-12-19 — Stage 25: verify the production 48-mode orthotropic plate eigenbasis (Windows validation pending)

- **Gap found:** the existing coupled-plate eigenmode regression solved a 4x4 mesh with 36 free DOFs and six requested modes. The production board config is an 8x6 element mesh with 140 free DOFs and 48 modes. The production soundboard integration checked preparation, active-mode count and frequency ordering, but did not independently evaluate all 48 returned production eigenpairs against the assembled production K/M operators or check their mutual mass orthogonality.
- **Change:** extend `tests/physics/CoupledOrthotropicPlateEigenmodesTests.cpp` with the exact production mesh dimensions, plate dimensions, areal density, spruce bending tensor, 0.23-radian element material orientation, clamped perimeter, 48-mode budget and Lanczos/CG settings. Reassemble the same sparse stiffness and consistent-mass matrices, then calculate the true generalized residual `K phi - lambda M phi`, each modal mass norm, and all pairwise M-inner products for the complete 48-mode basis.
- **Acceptance in this regression:** preserve the production 252 full / 140 free DOF layout; require all 48 positive, sorted eigenfrequencies; maximum modal mass-norm error and off-diagonal mass inner product below `2e-7`; maximum relative generalized-eigenpair residual below `2e-6`. The relative-residual denominator is `max(1, sqrt(||K phi||^2 + ||lambda M phi||^2))`, matching the existing small-mesh test's normalization.
- **Scope:** regression coverage only. No plate material, boundary condition, modal count, eigensolver tolerance, FP64 calculation, audio signal, coupling equation, render-time path or six-/sixteen-note timing measurement changes. This does not fit the generic board to a named instrument and is not acoustic acceptance.
- **Windows validation:** Push candidate #987 / run `50497020115` and PR candidate #988 / run `50497023220` were triggered for source SHA `61e45665413f1b03510a4163e12342a6c3069487`. At this record's timestamp both Configure steps were in progress; Standalone/VST3 build, CTest and artifact/Release steps were still pending. Documentation policy Push #954 and PR #955 both passed. Results will be appended only after the runner reports final outcomes. Do not call this stage validated until the 48-mode production residual/orthogonality output is inspected. Listening status remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


### Stage 25 source-review correction — diagnostic line terminator

The newly added production-basis summary initially used an over-escaped character literal for its trailing newline. Before accepting the candidate build, replace that output terminator with `std::endl`. This affects diagnostic formatting only; all physical equations, numerical thresholds, FP64 calculations and test fixtures remain unchanged. The corrected source revision requires fresh Windows validation. The superseded candidate runs are retained in the CI record.


## 2026-12-19 — Stage 25 final Windows result: production eigenpair residual gate failed

- Corrected source SHA: df0fb85fd76a4f5cd6f3ed12b119578c297e865c.
- Windows Push #990 / run [50497281710](https://github.com/udjd2772/Gameand/actions/runs/50497281710): Configure and Standalone/VST3 passed; CTest **18/19**. Sole failure: production 48-mode generalized-eigenpair residual threshold < 2e-6.
- Windows PR #991 / run [50497287008](https://github.com/udjd2772/Gameand/actions/runs/50497287008): same Configure/build result and same CTest **18/19** failure.
- Mass normalization and pairwise mass orthogonality passed before the final residual assertion. The maximum residual was not printed. Do not loosen the limit; next measure direct per-mode residuals and inspect sparse Lanczos convergence and clustered-mode reorthogonalization.
- Artifact collection and Release publication were skipped; no ZIP or Release exists for #990/#991. #987/#988 were cancelled during supersession; #989 was cancelled during Configure. Documentation policy #958/#959 passed. No listening approval.

## 2026-12-19 — Stage 26: document complete stiff-string PDE and inharmonic eigenfrequencies

- Added docs/STRING_PDE_AND_INHARMONIC_EIGENFREQUENCIES.md with full damped Euler-Bernoulli stiff-string PDE, units, pinned/clamped conditions, moving-bridge modal representation, exact pinned spectrum in flexible-reference and actual-fundamental forms, B, cents inharmonicity, tension inversion, optional geometric stretching, modal damping and code correspondence.
- References: Gràcia & Sanz-Perela (Reports@SCM 3(1), 2017), Kemp (SN Applied Sciences 2:636, 2020, DOI 10.1007/s42452-020-2391-2), Euphonics §5.4.3, and Karp (Acustica 60, 1986). Pinned analytic results are not mislabeled as clamped or full coupled-system eigenfrequencies.
- Updated INDEX, ARCHITECTURE, RESEARCH, RESEARCH_TRACEABILITY, STATUS, README and RELEASES.
- Documentation only. No C++ source, tests, physical equations, coefficients, solver tolerances, precision, or audio-thread code changed. Active CoupledPianoCourse is distinguished from ModalString, which has geometric stretching but is not the processor's active course rendering path.
- Stage 25 still has one unquantified production eigenpair residual failure. Listening remains **NOT APPROVED FOR LISTENING OR MUSICAL USE**.


## 2026-12-19 — Stage 27: add Engelbrecht–Mägi–Stulov scaling research and Anthony Willey 88-key B data

- Added docs/PIANO_SCALING_AND_WILLEY_INHARMONICITY_DATA.md and docs/data/anthony_willey_88_B_A0_C8.csv. The dataset preserves all 88 published thread values in A0-to-C8 order and adds MIDI 21–108 plus pitch labels.
- Source 1: J. Engelbrecht, A. Mägi and A. Stulov, “Grand Piano Manufacturing in Estonia: The Problem of Piano Scaling,” Proc. Estonian Acad. Sci. Eng. 5(2), 155–167 (1999), DOI 10.3176/eng.1999.2.06. The body’s detailed Table 1 is explicitly the medium-sized Parlour scale. Eqs. (1)–(15), Table 1, string-count transitions, core diameters and winding-mass equations are documented.
- Source 2: Anthony Willey, RPT, PTG Pianotech Best Answer, 2020-07-06 13:06, original thread https://my.ptg.org/communities/community-home/digestviewer/viewthread?GroupId=43&MessageKey=8a9b4611-cf64-41ce-9334-5426aa073960&CommunityKey=6265a40b-9fd2-4152-a628-bd7c7d770cbf&tab=digestviewer. The original description says the series is an idealized smooth set based on average parameters from several pianos, not representative of a particular piano.
- Preserved distinction: Engelbrecht et al. Table 1 sigma is relative string-stress ratio, not inharmonicity B. The Parlour scale is not the separate Estonia-Minion table already used by Gameand. Willey values remain generic reference priors and were not applied to production PianoScale or processor parameters.
- Updated INDEX, RESEARCH, RESEARCH_TRACEABILITY, STATUS, DEVELOPMENT_LOG and the stiff-string PDE reference document. Documentation/data only; no C++ source, physics values, tests, solver, FP64 precision or audio path changed. Listening status remains NOT APPROVED.


## 2026-12-20 — Stage 28: instrument the failing production 48-mode eigenpair residual gate

- Windows x64/MSVC run [#998 / 50500825465](https://github.com/udjd2772/Gameand/actions/runs/50500825465), source `5c9d5d722299db68ac17d0b6b0aa2abf7c3954a2`: Configure and Standalone/VST3 build passed; CTest **18/19**. Only `gameand_coupled_orthotropic_plate_eigenmodes_tests` failed, at the maximum direct relative residual requirement (<2.0\times10^{-6}) for the 48-mode production basis.
- All 48 eigenfrequency ordering/finite checks, the maximum generalized-mass normalization limit, and pairwise mass-orthogonality limit were reached and passed before that final assertion. The actual per-mode residuals were not captured in run #998.
- Test-only change: preserve per-mode direct absolute residual, \\(||K\\phi-\\lambda M\\phi\\u007c\\u007c_2\\), stiffness-term norm, mass-term norm, and normalized residual; on failure, emit all 48 rows plus each solver-reported Lanczos residual estimate and the two mass-basis maxima. Output uses scientific precision for distinguishing small residuals.
- No acceptance threshold, residual normalization, mesh/DOF configuration, 48-mode count, FP64 operation, CG/Lanczos setting, solver implementation, production parameter, audio path or timing test changed. This commit is diagnostic instrumentation, not a numerical fix.
- The processor-render test passed. Six-/twelve-/sixteen-note checks were functional-only in this run, not timing claims. CTest failure skipped packaging/artifact upload and no artifact or Release was produced.
- Documentation policy Push #972 / run `50500819316` and PR #973 / run `50500825437` passed for the previous documentation revision; those runs do not validate this source/test change. Re-run Windows Actions after this commit. Acoustic/listening approval remains **NOT APPROVED**.
