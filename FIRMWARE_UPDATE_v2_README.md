# 🚀 W4Robot STM32 펌웨어 업데이트 v2.0 가이드

## 📊 업데이트 v2.0 개요

이 업데이트는 통신 속도를 115200 baud로 변경하고 STM32 회로의 리부트 기능을 추가한 버전입니다.

### 🎯 주요 개선사항 v2.0

1. **UART 통신 속도 변경** - UART1을 115200 baud로 변경 (고속 통신)
2. **리부트 기능 추가** - `REBOOT` 명령으로 안전한 시스템 재시작
3. **시스템 명령 확장** - 새로운 시스템 제어 명령 추가
4. **향상된 테스트 도구** - 리부트 기능 포함한 포괄적 테스트

## 🔧 업데이트된 기능 v2.0

### 기본 명령어 (단일 문자)
- `P` - PING (연결 테스트)
- `S` - STATUS (시스템 상태)
- `H` - HELP (도움말)
- `F` - Forward (전진)
- `B` - Backward (후진)
- `L` - Left (좌회전)
- `R` - Right (우회전)
- `X` - Stop (정지)
- `M` - Motor Test (모터 테스트)

### 시스템 명령어 (새로 추가)
- `REBOOT` - 시스템 안전 재시작 (3초 카운트다운)

### 확장 명령어 (전체 단어)
- `PING` - 연결 테스트
- `STATUS` - 상세 시스템 상태
- `HELP` - 도움말
- `FORWARD` - 전진
- `BACKWARD` - 후진
- `LEFT` - 좌회전
- `RIGHT` - 우회전
- `STOP` - 정지
- `MOTOR_TEST` - 모터 테스트
- `REBOOT` - 시스템 재시작

## 📋 설치 및 사용법 v2.0

### 1. 펌웨어 빌드
```bash
# STM32CubeIDE에서 프로젝트 열기
# Clean Project 실행
# Build Project 실행
```

### 2. 펌웨어 플래시
```bash
# ST-Link를 사용하여 펌웨어 플래시
# 또는 STM32CubeIDE에서 직접 플래시
```

### 3. 통신 테스트 (115200 baud)
```bash
# Python 테스트 스크립트 실행
python test_firmware_update.py COM7

# 또는 수동 테스트
# 시리얼 터미널 설정: 115200 baud, 8N1
# 명령 입력: P, S, H, F, B, L, R, X, M, REBOOT
```

## 🔍 리부트 기능 상세

### REBOOT 명령 동작
1. **안전 정지**: 모든 모터 정지 및 PWM 출력 중단
2. **핀 안전화**: 모터 방향 핀을 안전 상태로 설정
3. **통신 정리**: UART 통신 정리 및 버퍼 클리어
4. **카운트다운**: 3초 카운트다운 메시지 출력
5. **시스템 리셋**: `NVIC_SystemReset()` 실행

### 리부트 명령 예시
```
REBOOT
REBOOT: System restarting in 3 seconds...
REBOOT: System restarting in 2 seconds...
REBOOT: System restarting in 1 second...
REBOOT: Restarting NOW!
SYSTEM REBOOT: All systems shutdown safely
```

## 📊 테스트 결과 예상 v2.0

### 성공적인 업데이트 후
```
✅ 연결 성공: COM7 @ 115200 baud
✅ PONG 응답 수신
✅ STATUS=OK 응답 수신
✅ 모터 제어 명령 정상 작동
✅ REBOOT 명령 정상 작동
✅ 연결 안정성: 95%+
✅ 평균 응답 시간: <50ms (고속 통신)
```

### 실패 시 확인사항
1. **보드레이트 확인**: 115200 baud로 설정
2. **포트 확인**: 올바른 COM 포트 선택
3. **전원 확인**: STM32 전원 공급 상태
4. **연결 확인**: USB 케이블 및 핀 연결

## 📊 모니터링 기능 v2.0

### 실시간 상태 모니터링
- **시스템 가동 시간**: Uptime 표시
- **명령 처리 카운트**: Command_Count 표시
- **PS2 연결 상태**: CONNECTED/DISCONNECTED
- **블루투스 상태**: CONNECTED/DISCONNECTED
- **전원 상태**: 배터리 전압 및 저전압 경고
- **리부트 기능**: Available via 'REBOOT' command

### 상태 리포트 예시
```
STATUS=OK
Uptime: 120 sec
Commands: 45
Power: 7.4V
Motors: A=0,B=0,C=0,D=0
PS2: CONNECTED
BT: CONNECTED
UART1: OK, UART2: OK
```

## 🛠️ 문제 해결 v2.0

### 통신 문제
1. **응답 없음**: 보드레이트를 115200으로 변경
2. **간헐적 연결**: USB 케이블 교체
3. **명령 무시**: 명령어 형식 확인 (대소문자 구분)

### 리부트 문제
1. **리부트 안됨**: `NVIC_SystemReset()` 함수 확인
2. **리부트 후 연결 안됨**: 시리얼 포트 재연결
3. **리부트 중 멈춤**: 전원 공급 상태 확인

### 모터 문제
1. **모터 작동 안함**: 전원 공급 확인
2. **방향 반대**: 모터 핀 연결 확인
3. **PWM 오류**: 타이머 설정 확인

## 📈 성능 개선 v2.0

### 업데이트 전 (v1.0)
- 통신 속도: 9600 baud
- 리부트 기능: 없음
- 응답 시간: <100ms

### 업데이트 후 (v2.0)
- 통신 속도: 115200 baud (12배 향상)
- 리부트 기능: 안전한 시스템 재시작
- 응답 시간: <50ms (2배 향상)

## 🔄 롤백 방법

문제 발생 시 이전 펌웨어로 롤백:
1. 이전 펌웨어 파일 준비
2. STM32CubeIDE에서 이전 프로젝트 열기
3. Clean & Build 실행
4. 펌웨어 플래시

## 📞 지원 및 문의

### 개발팀 연락처
- **이메일**: support@w4robot.com
- **GitHub**: https://github.com/can-robot21/W4robot_stm32
- **문서**: 이 업데이트 가이드 v2.0

### 버그 리포트
버그 발견 시 다음 정보를 포함하여 문의하세요:
1. 펌웨어 버전 (v2.0)
2. 하드웨어 버전
3. 테스트 결과 로그
4. 재현 단계
5. 오류 메시지

## 📝 변경 이력

| 버전 | 날짜 | 변경 내용 |
|------|------|-----------|
| v1.0 | 2025-01-27 | 초기 펌웨어 업데이트 |
| v2.0 | 2025-01-27 | 통신 속도 115200 baud, 리부트 기능 추가 |

---

**© 2025 W4Robot Development Team. All rights reserved.**
