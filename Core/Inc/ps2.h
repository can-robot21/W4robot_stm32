#ifndef __PS2_H
#define __PS2_H

#include "stm32f1xx_hal.h"

// PS2 컨트롤러 버튼 정의
#define PS2_SELECT      0x0001
#define PS2_START       0x0008
#define PS2_UP          0x0010
#define PS2_RIGHT       0x0020
#define PS2_DOWN        0x0040
#define PS2_LEFT        0x0080
#define PS2_L2          0x0100
#define PS2_R2          0x0200
#define PS2_L1          0x0400
#define PS2_R1          0x0800
#define PS2_TRIANGLE    0x1000
#define PS2_CIRCLE      0x2000
#define PS2_CROSS       0x4000
#define PS2_SQUARE      0x8000

// PS2 아날로그 스틱 범위
#define PS2_ANALOG_MIN  0
#define PS2_ANALOG_MAX  255
#define PS2_ANALOG_CENTER 128
#define PS2_ANALOG_DEADZONE 20

// PS2 명령 정의
#define PS2_CMD_INIT    0x01
#define PS2_CMD_READ    0x42
#define PS2_CMD_ENTER   0x43
#define PS2_CMD_EXIT    0x44
#define PS2_CMD_ANALOG  0x4F

// PS2 데이터 구조체
typedef struct {
    uint16_t buttons;      // 버튼 상태
    int8_t lx, ly;         // 왼쪽 스틱 X, Y
    int8_t rx, ry;         // 오른쪽 스틱 X, Y
    uint8_t l2, r2;        // L2, R2 트리거
    uint8_t connected;     // 연결 상태
} PS2_Data_t;

// 함수 선언
void PS2_Init(void);
void PS2_Read_Data(void);
uint8_t PS2_Is_Connected(void);
void PS2_Process_Commands(void);
void PS2_Motor_Control(void);

// 외부 변수 선언
extern PS2_Data_t ps2_data;

#endif
