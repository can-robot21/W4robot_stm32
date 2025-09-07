# W4Robot STM32F103 통신 개선 프로젝트

## 🔧 주요 개선사항

### 1. 통신 분리 및 최적화
- **USART1 (CH340)**: PC와의 직접 통신용 (115200 bps)
- **USART2 (블루투스)**: 블루투스 모듈 통신용 (9600 bps)
- 하드웨어 플로우 컨트롤 비활성화로 안정성 향상

### 2. 클럭 설정 개선
- HSE 8MHz 외부 크리스탈 사용
- SYSCLK 72MHz, APB2 72MHz 설정
- 정확한 보레이트 생성으로 통신 안정성 향상

### 3. 통신 프로토콜 구현
- PC 명령: PING, STATUS, MOTOR_TEST, HELP
- 블루투스 명령: F(Forward), B(Back), L(Left), R(Right), S(Stop), T(Test), H(Help)
- 자동 상태 메시지 전송 (1초 주기)

## 📋 하드웨어 연결

### 핀 매핑
```
CH340 (USART1):
- PA9  -> USART1_TX
- PA10 -> USART1_RX

블루투스 (USART2):
- PA2  -> USART2_TX  
- PA3  -> USART2_RX

모터 드라이버:
- PC6, PC7, PC8, PC9 -> PWM/제어선
```

### 전원 연결
- **VM**: 6-12V (모터 전원)
- **VCC**: 3.3V (MCU 전원)
- **GND**: 공통 접지

## 🚀 사용법

### 1. 펌웨어 업로드
```bash
# ST-LINK로 펌웨어 업로드
# 또는 STM32CubeProgrammer 사용
```

### 2. PC 통신 테스트
1. `test_communication.html` 파일을 브라우저에서 열기
2. 시리얼 포트 연결 (115200 bps)
3. 기본 명령 테스트:
   - **P**: PING/PONG 응답
   - **S**: 시스템 상태 확인
   - **M**: 모터 테스트 실행
   - **H**: 도움말 표시

### 3. 블루투스 통신 테스트
- 블루투스 모듈을 J8 헤더에 연결
- 모듈과 페어링
- 시리얼 터미널로 9600 bps 연결
- 모터 제어 명령 전송

## 🔍 문제 해결

### "연결됨인데 응답 없음" 문제
1. **펌웨어 확인**: USART1이 CH340와 통신하는지 확인
2. **보레이트**: 115200 bps 정확히 설정
3. **전원**: 3.3V 레일 안정성 확인
4. **리셋**: 하드웨어 리셋 후 재시도

### ST-LINK 연결 문제
1. **SWD 속도**: 1MHz 이하로 낮춤
2. **Connect under reset**: NRST 라인 정상 여부 확인
3. **케이블**: SWDIO, SWCLK, GND 연결 상태 점검

## 📁 파일 구조
```
W4Robot_F103/
├── Core/
│   ├── Inc/           # 헤더 파일
│   └── Src/           # 소스 파일
├── test_communication.html  # PC 통신 테스트 도구
├── README.md          # 이 파일
└── 4Wrobot.cfg       # OpenOCD 설정
```

## ⚠️ 주의사항
- 모터 테스트 시 VM 전원(6-12V) 필수
- 블루투스 모듈은 별도 전원 공급 필요
- 디버깅 시 인터럽트 우선순위 주의
- 통신 속도는 하드웨어 사양에 맞게 조정

## 🔄 업데이트 내역
- **v1.0**: 기본 통신 분리 및 프로토콜 구현
- **v1.1**: 클럭 설정 최적화 및 안정성 향상
- **v1.2**: PC 통신 테스트 도구 추가

## 📞 지원
문제가 발생하면 다음을 확인하세요:
1. 하드웨어 연결 상태
2. 전원 공급 상태
3. 펌웨어 버전
4. 통신 설정 (보레이트, 핀 매핑)


## 0830 16:53 에 chatGPT 작성 문서

보드(STM32F103RCT6 + CH340 + TB6612 ×2 + MPU6050) 기준으로 PC·블루투스 연결에서 피드백이 오지 않는 원인을 정리하고, 정상 제어/점검이 되도록 단계별 TODO와 필요 펌웨어/PC측 코드를 드릴게요.

0) 보드 핵심 배선(문제 원인 파악용 한눈 요약)

CH340 USB↔UART가 MCU의 **USART1( PA9/PA10 )**로 물려 있음 → PC와의 기본 시리얼 포트는 USART1로 써야 합니다. 또한 DTR/RTS가 트랜지스터로 NRST/BOOT0에 연결되어 자동 리셋/부트로더 진입 신호로 쓰일 수 있습니다.

모터 드라이버(TB6612FNG×2): PWM/방향 핀은 TIM3 풀리맵(PC6~PC9) + 일부 GPIO로 배선(보드는 TIM3를 Port C로 쓰는 레이아웃).

IMU( MPU6050 ): I²C로 연결(WHO_AM_I 레지스터 0x75 읽어 장치 확인).

AF 리맵/USART/타이머 리맵 등은 F1 레퍼런스 매뉴얼(AFIO_MAPR, TIM3 리맵/USART 리맵) 절차를 따라야 합니다.

1) “피드백이 안 온다”의 대표 원인(우선순위 Top 8)

펌웨어 UART 포트 불일치

CH340은 **USART1(PA9/PA10)**인데, 코드가 USART2/USART3를 사용 중. → PC에선 송신만 되고 MCU가 못 받음.

보레이트/라인엔딩 불일치

115200/8N1/No flow 권장. 명령 끝에 \r\n 또는 \n 필요한데 PC툴 기본이 다를 수 있음.

DTR/RTS 토글로 인한 자동 리셋/부트

일부 터미널/라이브러리가 포트 오픈 시 DTR/RTS를 토글 → MCU가 리셋/부트로더로 가며 응답이 없음. → PC측에서 DTR/RTS OFF로.

전원 구분 미흡

USB 5V는 로직만, 모터는 6~12 V 단자 + 스위치 ON 필요. GND 공통. 모터전원 미인가 시 구동·피드백 혼동.

센서/I²C 핀과 UART 충돌

MPU6050이 I²C 버스를 사용. 펌웨어에서 같은 핀을 UART로 재맵하면 충돌.

AF 리맵 미설정

TIM3를 PC6~PC9로 쓰려면 FULL REMAP 필요. 누락 시 PWM 안 나감.

라인 레벨/전압(블루투스)

HC-05 보드 전원 5 V OK지만 UART 로직은 3.3 V. 보드의 “UARTBT” 헤더가 5 V 로직이면 직결 주의(수신측 분압/레벨시프터 확인).

BOOT0 상태

BOOT0=0이어야 플래시 부팅. 잘못 토글되면 부트로더 진입 → 사용자 코드 미실행.

2) 10분 진단 체크리스트(현재 상태 점검)

윈도우 장치관리자: “USB-SERIAL CH340” 포트 번호 확인. 드라이버 설치(대부분 자동).

전원: 6–12 V 그린 단자 연결 + 스위치 ON, USB 5V만으로는 모터 미동작. GND 공통.

터미널 설정: 115200, 8N1, No flow, DTR/RTS 비활성.

루프백 테스트(선택): CH340 TXD↔RXD 짧게 쇼트 → PC에서 보낸 글자가 그대로 돌아오면 PC↔CH340 OK.

MCU 응답: 전원 후 ? 또는 STATUS 전송 → 응답 없으면 6번.

USART 포트 변경 펌웨어: USART1( PA9/PA10 )로 빌드/플래시. 그래도 무응답이면 7번.

DTR/RTS 영향 확인: 포트 오픈 시 콘솔이 리셋시키는지 확인(오픈 직후 끊김/묵묵부답이면 의심).

BOOT0/NRST: BOOT0=LOW, NRST 라인 안정.

IMU 점검: WHO_AM_I(0x75) 읽어 0x68/0x69 확인.

PWM 토글: TIM3 full-remap 후 PC6~PC9에서 PWM 관측(오실로스코프/LED).

3) 펌웨어 수정 TODO (HAL 기준)
3-1. 클럭 & 리맵

SYSCLK 72 MHz, APB1=36 MHz, APB2=72 MHz.

AFIO_MAPR

TIM3 Full Remap=PC6/PC7/PC8/PC9 → CH1~4(PWM).

USART1은 기본 핀(PA9/PA10) 사용. (필요 시 USART3/부분/전체 리맵 가능) 

// RCC & AFIO (개요)
__HAL_RCC_AFIO_CLK_ENABLE();
__HAL_AFIO_REMAP_TIM3_ENABLE(); // PC6~PC9로 리맵

3-2. UART 포트 확정

PC(USB-CH340) ↔ USART1(PA9/PA10) 115200/8N1/No flow

UART_HandleTypeDef huart1;
static void MX_USART1_UART_Init(void){
  __HAL_RCC_USART1_CLK_ENABLE();
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  HAL_UART_Init(&huart1);
}


블루투스용 보조 UART(예: USART2: PA2/PA3, 9600 기본)

UART_HandleTypeDef huart2;
static void MX_USART2_UART_Init(void){
  __HAL_RCC_USART2_CLK_ENABLE();
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 9600;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  HAL_UART_Init(&huart2);
}


주의: 센서 I²C와 핀 충돌을 피하려고 **USART3(PB10/PB11)**는 가급적 사용하지 않음(I²C2와 겹치는 보드 구성이 흔함).

3-3. PWM(모터)

TIM3 Full Remap(PC6PC9=CH1CH4), TB6612 A/B 채널에 매핑.

방향핀(AIN1/2, BIN1/2)은 보드 실크/회로 기준 GPIO로 정의. (보드가 TIM3을 Port C로 쓰도록 설계)

TIM_HandleTypeDef htim3;
static void MX_TIM3_Init(void){
  __HAL_RCC_TIM3_CLK_ENABLE();
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 72-1; // 1MHz
  htim3.Init.Period    = 1000-1; // 1 kHz PWM
  HAL_TIM_PWM_Init(&htim3);
  // CH1..CH4 PWM config 반복 (PC6~PC9)
}

3-4. IMU(WHO_AM_I)로 I²C 점검
I2C_HandleTypeDef hi2c2; // 예: I2C2 사용
uint8_t who=0; HAL_I2C_Mem_Read(&hi2c2, 0x68<<1, 0x75, 1, &who, 1, 100);
// 0x68 또는 0x69 이면 OK. (WHO_AM_I)  :contentReference[oaicite:18]{index=18}

3-5. 간단 명령 파서(공통 시리얼)

명령: F/B/L/R/S, SL(soft-left), SR(soft-right), STATUS, ?

수신은 IRQ 또는 DMA 링버퍼 권장(지터 최소화).

void on_cmd(const char *s){
  if(!strcmp(s,"STATUS")) printf("OK,12V:%d,IMU:0x%02X\r\n", read_12v(), who);
  else if(!strcmp(s,"F")) drive( +spd,+spd,+spd,+spd );
  else if(!strcmp(s,"B")) drive( -spd,-spd,-spd,-spd );
  else if(!strcmp(s,"L")) drive( -spd,+spd,-spd,+spd );
  else if(!strcmp(s,"R")) drive( +spd,-spd,+spd,-spd );
  else if(!strcmp(s,"S")) drive(0,0,0,0);
  else printf("ERR:CMD\r\n");
}

4) PC 측(드라이버 & 실행 스크립트) TODO
4-1. 드라이버 & 포트

CH340 드라이버 설치(Win10+ 대부분 자동). 장치관리자에서 COMx 확인.

4-2. 터미널/툴 설정

115200 / 8-N-1 / No flow, DTR/RTS=OFF, 엔딩 = LF 또는 CRLF.

DTR/RTS를 켜면 보드 설계상 NRST/BOOT0가 토글되어 부팅 루틴으로 빠질 수 있음.

4-3. 간단 Python 콘솔(로그/보수적 설정)
import serial, time
ser = serial.Serial('COM7', 115200, timeout=0.2, rtscts=False, dsrdtr=False)
ser.setDTR(False); ser.setRTS(False)   # 리셋 방지(중요)
time.sleep(0.1)
for cmd in [b'?\n', b'STATUS\n', b'F\n', b'S\n']:
    ser.write(cmd); print(cmd, ser.read_until(b'\n').decode(errors='ignore'))


이 스크립트로 STATUS 응답이 나오면 PC↔MCU OK.

필요하면 PyInstaller로 단일 실행파일 생성(pyinstaller -F console.py).

5) 블루투스(HC-05/06) 점검 TODO

전원: 5 V 단자(보드 “UARTBT” 전원 확인) + GND 공통.

로직 레벨: HC-05 RX는 3.3 V. 보드 TX가 5 V면 저항분압(예: 1k/2k) 또는 레벨시프터 권장.

UART: 펌웨어에서 USART2(9600) 로 개방, 콘솔과 동일 명령세트.

페어링: PIN 1234/0000 → 가상 COM 포트에서 9600/8N1/No flow, 엔딩 LF/CRLF.

6) 최종 점검 시나리오

PC-USB로 STATUS → OK,12V:1,IMU:0x68 등의 응답 확인.

F/B/L/R/S 명령에 모터 반응(12 V 전원 필수).

IMU WHO_AM_I 로깅 정상.

블루투스 연결로 동일 테스트.

재부팅/재연결 시에도 DTR/RTS OFF 유지로 안정성 확인.

필요하면 위 초기화/파서 부분을 현재 프로젝트 구조(HAL/CubeMX) 에 바로 끼워넣을 수 있게 더 풀 버전으로 정리해 드릴게요. 회로의 CH340→USART1( PA9/PA10 ), TIM3 풀리맵(P C6~PC9), I²C-IMU(WHO_AM_I) 는 보드/데이터시트 상 연결과 일치하니(위 인용 참고) 그 전제대로 진행하면 피드백 문제는 해결됩니다.

출처
나의 말:
현재 코드에서 PS2 를 통한 제어를 위해 필요한 추가 조치는? 위의 실행 코드를 정리하면 특별한 문제없이 PS2 제어가 가능하게 될지?
ChatGPT의 말:
20s 동안 생각함

좋은 질문이에요! 결론부터 말하면, 지금까지 정리한 “USB/BT 시리얼 + PWM + IMU” 코드만으로는 PS2(플스 패드) 제어는 자동으로 되지 않습니다.
PS2는 CLK/ATT(CS)/CMD/MOSI/DAT/MISO 신호를 쓰는 SPI-유사 프로토콜(Mode3, LSB-first) 이라서, 핀 매핑 + SPI(or 소프트SPI) + 패킷 파서가 추가되어야 해요. 아래 순서대로 하면 안정적으로 됩니다.

1) 보드의 PS2 헤더 핀 확인(하드웨어)

보드에는 PS2 헤더가 따로 있고 clk / cs / dat / cmd 레이블이 실크/회로에 명시되어 있어요. 즉 PS2 전용 라인이 뽑혀 있습니다.

회로도에서 J6(6핀) 헤더 ‘PS2’ 로 표기되어 있고, 주변에 clk, cs, dat, cmd 라벨이 보입니다. J6에는 MCU 핀군 PD1/PD2/PD0/PA8/PA11/PB10/PB11 도 함께 나오므로, 실제 보드 리비전별로 이 중 일부가 PS2 라인에 매칭됩니다(연속성 테스트로 매칭 확인 권장).

요약: 패드 리시버는 보드의 “PS2” 헤더에 꽂고, 전원은 3.3 V 권장(일부 5 V 동작 가능하나 로직은 3.3 V). GND 공통.

2) 펌웨어 추가 TODO (PS2 전용)
A. 핀/전기적 조건

전원: PS2 수신기에 3.3 V(또는 제품 스펙에 맞는 5 V) 공급, GND 공통.

풀업: DAT 라인에 내부 Pull-up 사용(필요 시 외부 4.7–10 kΩ).

충돌 방지: PS2로 쓰는 핀들이 JTAG/SWD, I²C, USART 와 겹치지 않도록 확인. (겹치면 AFIO_MAPR의 SWJ_CFG 등으로 디버그 핀 해제 필요) 

B. SPI 방식 선택

옵션 1) HW-SPI: SPI1/2 중 가용한 곳을 선택, Mode=3(CPOL=1, CPHA=1), LSBFirst 설정. ATT(CS)는 GPIO로 소프트 제어.

옵션 2) 소프트SPI(비트뱅): 보드가 PS2를 전용 임의 핀에 뽑아둔 형태라 HW-SPI 핀과 안 맞을 수 있음 → 이 경우 소프트SPI가 가장 빠릅니다.

회로도에 clk/cs/dat/cmd 라벨로 PS2 헤더가 별도 배선되어 있으므로(전용 핀), 소프트SPI를 쓰면 핀 제약 없이 구현 가능합니다. 

C. 통신 파라미터

클럭: ~100–500 kHz(보수적으로 200–250 kHz 권장).

프레임: LSB-first, Mode3.

시퀀스: ATT(LOW) → 명령 바이트 전송(예: 0x01, 0x42 등) → 응답 바이트 수집 → ATT(HI).

D. 드라이버(예시 흐름)
// 가상 인터페이스
typedef struct {
  GPIO_TypeDef* CLK_Port; uint16_t CLK_Pin;
  GPIO_TypeDef* CMD_Port; uint16_t CMD_Pin;  // MCU -> PS2
  GPIO_TypeDef* DAT_Port; uint16_t DAT_Pin;  // PS2 -> MCU
  GPIO_TypeDef* ATT_Port; uint16_t ATT_Pin;  // CS
} PS2Bus;

uint8_t ps2_xfer_byte_soft(PS2Bus* b, uint8_t tx); // LSB-first, Mode3에 맞춰 토글
void    ps2_cmd(PS2Bus* b, uint8_t* tx, uint8_t* rx, int nbytes);
bool    ps2_read_state(PS2Bus* b, PS2State* out);  // 버튼/스틱 값 채우기


버튼/스틱 파서: 0x42(폴링) 응답에서 2~8바이트를 읽어 버튼 비트, LX/LY, RX/RY 추출.

E. 모션 매핑

데드존: ±10~15

속도 매핑: LX → 좌우, LY → 전후; R2/L2 등 버튼으로 속도 단계(+/-).

기존 drive(fl, fr, bl, br)에 맵핑:

int v = map_ly(…);  // -1000~+1000
int h = map_lx(…);  // -1000~+1000
drive(v-h, v+h, v-h, v+h); // 메커넘/탱크 조합은 기구에 맞춰 수정

F. 통합/에러 처리

워치독: 100 ms 이상 입력 없음 → S(정지)

핫플러그: PS2 응답 실패 시 재초기화(ATT 토글 후 0x01, 0x43 시퀀스 재시도)

시리얼 병행: PS2 우선, 시리얼 명령(F/B/L/R/S/STATUS)은 백도어로 유지

3) PC/BT 쪽 변경은 필요?

필수는 아님. PS2는 MCU 안에서 바로 모터로 매핑되므로 PC/BT 코드는 유지해도 됩니다.

다만, 디버그/튜닝용으로 PS2 상태를 시리얼로 주기 전송(예: PS2: buttons=0xXXXX LX=YY LY=ZZ …)해 주면 진단이 쉬워져요. (DTR/RTS OFF, 115200/8N1 설정 주의) 

4) 이 보드에서 꼭 체크할 점(요약)

PS2 전용 헤더 사용: 보드에 clk/cs/dat/cmd 라벨이 있는 전용 포트가 있습니다. 거기에 꽂으세요.

해당 라인의 MCU 핀 충돌 여부: J6에 함께 나온 MCU 핀군(PD/PA/PB)이 다른 주변장치와 겹치지 않는지 확인. 필요 시 SWJ/JTAG 핀 해제로 IO 확보.

소프트SPI 추천: 보드 고정배선에 맞추기 쉽고, 타이밍 제어·LSB-first 처리도 간단.

전원/레벨: 3.3 V 권장, 라인 풀업·노이즈 필터링(짧은 배선, GND 공통).

최종 답

“위의 실행 코드(시리얼+모터+IMU)”만으로 PS2가 곧바로 동작하지는 않습니다.

여기에 PS2 통신층(SPI/소프트SPI), 초기화/폴링 시퀀스, 입력 파서, 모터 매핑, 워치독을 추가하면 특별한 문제 없이 안정적으로 제어할 수 있습니다.

보드가 PS2 전용 헤더(clk/cs/dat/cmd)를 제공하므로 하드웨어 난이도는 낮고, 핀 충돌만 주의하면 됩니다.

원하시면, 현재 사용 중인 핀명에 맞춘 소프트SPI 기반의 ps2.c/.h 최소 동작 코드와 CubeMX 핀 설정표까지 바로 만들어 드릴게요.