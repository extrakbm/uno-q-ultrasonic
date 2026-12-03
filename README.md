# Arduino UNO Q 초음파 거리 측정과 Bridge 전송

좌석 인식 프로젝트에서 입구 접근을 감지하기 위해 구현한 UNO Q 코드의 발췌본입니다. 전체 앱에서 초음파 측정과 Bridge 수신 부분을 검토할 수 있도록 분리했습니다.

| 파일 | 구현 근거 |
| --- | --- |
| [ultrasonic-sketch-excerpt.cpp](ultrasonic-sketch-excerpt.cpp) | MCU에서 TRIG D2와 ECHO D3로 펄스를 측정하고, 측정값과 접근 상태를 Bridge에서 조회할 수 있게 등록합니다. |
| [ultrasonic-bridge-excerpt.py](ultrasonic-bridge-excerpt.py) | UNO Q의 Linux 쪽에서 Bridge로 접근 상태와 거리 측정값을 읽고, 입구 접근으로 복귀할 때 OpenMV에 TCP로 WAKE를 전송합니다. |

## ECHO 문제와 수정

1. 초기 테스트에서 `pulseIn()` 대기가 예상보다 길어져 거리 출력이 늦었습니다. 기존 ECHO가 HIGH인지 트리거 전에 검사하고, `micros()`로 ECHO 상승과 하강 각각에 30ms 제한을 두었습니다.
2. 정상 펄스가 들어오면 왕복 시간(μs)에 음속 근사값 0.0343cm/μs를 곱하고 2로 나눴습니다. 테스트 콘솔의 929μs → 15.9cm, 1209μs → 20.7cm는 이 계산과 일치했습니다. 이 값은 펄스와 표시 거리의 일치 확인입니다.
3. 이후 먼 거리 측정 사이에 `NO ECHO`가 반복되면 절전 대기가 초기화되는 문제를 확인했습니다. 상승 펄스가 없으면 범위 밖으로 처리하고, 처음부터 ECHO가 HIGH이거나 상승한 뒤 내려오지 않으면 `ECHO STUCK HIGH`로 구분했습니다. 범위 밖 응답과 170cm 이상 측정은 통로 해제 횟수에 함께 포함됩니다.
4. 측정은 MCU에서 계속 실행하고, 거리 출력은 Linux의 Python 콘솔로 옮겼습니다. 기존 앱에서 Linux는 Bridge로 접근 상태를 가져와 입구 접근 시 기존 Wi-Fi TCP 연결로 OpenMV에 WAKE를 보냅니다.

## 현재 기준

- 200ms마다 거리 측정
- 150cm 미만 2회 연속으로 접근 확인
- 170cm 이상 또는 `NO ECHO`를 합쳐 3회 연속이면 통로 해제
- `ECHO STUCK HIGH`는 미확정으로 처리
