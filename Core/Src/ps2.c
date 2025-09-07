// PS2 기능 - 소프트웨어 SPI1 사용
#include "ps2.h"
#include "motor.h"
#include "main.h"
#include "soft_spi.h"

// PS2 데이터 구조체 정의
PS2_Data_t ps2_data = {0};

// PS2 명령 전송 함수
static uint8_t PS2_Send_Command(uint8_t command) {
    uint8_t response = 0;
    
    // CS 핀을 Low로 설정 (PS2 선택)
    Soft_SPI_CS_Low();
    HAL_Delay(1);
    
    // 명령 전송 및 응답 수신
    response = Soft_SPI_Transmit_Receive(command);
    
    // CS 핀을 High로 설정
    Soft_SPI_CS_High();
    
    return response;
}

// PS2 초기화
void PS2_Init(void) {
    // 소프트웨어 SPI 초기화
    Soft_SPI_Init();
    
    // CS 핀을 High로 설정 (PS2 비선택)
    Soft_SPI_CS_High();
    
    // 초기화 대기
    HAL_Delay(100);
    
    // PS2 컨트롤러 초기화
    uint8_t response = PS2_Send_Command(PS2_CMD_INIT);
    if (response == 0x41) {
        ps2_data.connected = 1;
    } else {
        ps2_data.connected = 0;
    }
    
    HAL_Delay(50);
}

// PS2 데이터 읽기
void PS2_Read_Data(void) {
    if (!ps2_data.connected) {
        return;
    }
    
    uint8_t data[9];
    
    // CS 핀을 Low로 설정
    Soft_SPI_CS_Low();
    HAL_Delay(1);
    
    // 데이터 읽기 명령 전송
    uint8_t cmd = PS2_CMD_READ;
    Soft_SPI_Transmit(cmd);
    
    // 9바이트 데이터 수신
    for (int i = 0; i < 9; i++) {
        data[i] = Soft_SPI_Receive();
    }
    
    // CS 핀을 High로 설정
    Soft_SPI_CS_High();
    
    // 데이터 파싱
    ps2_data.buttons = (data[3] << 8) | data[4];
    ps2_data.lx = data[5];
    ps2_data.ly = data[6];
    ps2_data.rx = data[7];
    ps2_data.ry = data[8];
    ps2_data.l2 = data[1];
    ps2_data.r2 = data[2];
}

// PS2 연결 상태 확인
uint8_t PS2_Is_Connected(void) {
    return ps2_data.connected;
}

// PS2 명령 처리
void PS2_Process_Commands(void) {
    if (!ps2_data.connected) {
        return;
    }
    
    // 모터 제어
    PS2_Motor_Control();
}

// PS2 모터 제어
void PS2_Motor_Control(void) {
    // 아날로그 스틱 데드존 처리
    int16_t lx = ps2_data.lx - PS2_ANALOG_CENTER;
    int16_t ly = ps2_data.ly - PS2_ANALOG_CENTER;
    
    if (lx < 0) lx = -lx;  // 절댓값 계산
    if (ly < 0) ly = -ly;  // 절댓값 계산
    
    if (lx < PS2_ANALOG_DEADZONE) lx = 0;
    if (ly < PS2_ANALOG_DEADZONE) ly = 0;
    
    // 속도 계산 (0-1000 범위)
    uint16_t speed = 0;
    if (ly > 0) {
        speed = (ly * 1000) / PS2_ANALOG_CENTER;
        if (speed > 1000) speed = 1000;
    }
    
    // 방향 및 속도 설정
    if (ly < 0) {
        // 전진
        Motor_Set_Direction(MOTOR_FRONT_LEFT, MOTOR_FORWARD);
        Motor_Set_Direction(MOTOR_FRONT_RIGHT, MOTOR_FORWARD);
        Motor_Set_Direction(MOTOR_REAR_LEFT, MOTOR_FORWARD);
        Motor_Set_Direction(MOTOR_REAR_RIGHT, MOTOR_FORWARD);
    } else if (ly > 0) {
        // 후진
        Motor_Set_Direction(MOTOR_FRONT_LEFT, MOTOR_BACKWARD);
        Motor_Set_Direction(MOTOR_FRONT_RIGHT, MOTOR_BACKWARD);
        Motor_Set_Direction(MOTOR_REAR_LEFT, MOTOR_BACKWARD);
        Motor_Set_Direction(MOTOR_REAR_RIGHT, MOTOR_BACKWARD);
    }
    
    // 회전 처리
    if (lx < 0) {
        // 좌회전
        if (ly < 0) {
            // 전진하면서 좌회전
            Motor_Set_Speed(MOTOR_FRONT_LEFT, speed * 0.7);
            Motor_Set_Speed(MOTOR_FRONT_RIGHT, speed);
            Motor_Set_Speed(MOTOR_REAR_LEFT, speed * 0.7);
            Motor_Set_Speed(MOTOR_REAR_RIGHT, speed);
        } else if (ly > 0) {
            // 후진하면서 좌회전
            Motor_Set_Speed(MOTOR_FRONT_LEFT, speed * 0.7);
            Motor_Set_Speed(MOTOR_FRONT_RIGHT, speed);
            Motor_Set_Speed(MOTOR_REAR_LEFT, speed * 0.7);
            Motor_Set_Speed(MOTOR_REAR_RIGHT, speed);
        } else {
            // 제자리 좌회전
            Motor_Set_Direction(MOTOR_FRONT_LEFT, MOTOR_BACKWARD);
            Motor_Set_Direction(MOTOR_FRONT_RIGHT, MOTOR_FORWARD);
            Motor_Set_Direction(MOTOR_REAR_LEFT, MOTOR_BACKWARD);
            Motor_Set_Direction(MOTOR_REAR_RIGHT, MOTOR_FORWARD);
            Motor_Set_Speed(MOTOR_FRONT_LEFT, speed);
            Motor_Set_Speed(MOTOR_FRONT_RIGHT, speed);
            Motor_Set_Speed(MOTOR_REAR_LEFT, speed);
            Motor_Set_Speed(MOTOR_REAR_RIGHT, speed);
        }
    } else if (lx > 0) {
        // 우회전
        if (ly < 0) {
            // 전진하면서 우회전
            Motor_Set_Speed(MOTOR_FRONT_LEFT, speed);
            Motor_Set_Speed(MOTOR_FRONT_RIGHT, speed * 0.7);
            Motor_Set_Speed(MOTOR_REAR_LEFT, speed);
            Motor_Set_Speed(MOTOR_REAR_RIGHT, speed * 0.7);
        } else if (ly > 0) {
            // 후진하면서 우회전
            Motor_Set_Speed(MOTOR_FRONT_LEFT, speed);
            Motor_Set_Speed(MOTOR_FRONT_RIGHT, speed * 0.7);
            Motor_Set_Speed(MOTOR_REAR_LEFT, speed);
            Motor_Set_Speed(MOTOR_REAR_RIGHT, speed * 0.7);
        } else {
            // 제자리 우회전
            Motor_Set_Direction(MOTOR_FRONT_LEFT, MOTOR_FORWARD);
            Motor_Set_Direction(MOTOR_FRONT_RIGHT, MOTOR_BACKWARD);
            Motor_Set_Direction(MOTOR_REAR_LEFT, MOTOR_FORWARD);
            Motor_Set_Direction(MOTOR_REAR_RIGHT, MOTOR_BACKWARD);
            Motor_Set_Speed(MOTOR_FRONT_LEFT, speed);
            Motor_Set_Speed(MOTOR_FRONT_RIGHT, speed);
            Motor_Set_Speed(MOTOR_REAR_LEFT, speed);
            Motor_Set_Speed(MOTOR_REAR_RIGHT, speed);
        }
    } else {
        // 직진/직후진
        Motor_Set_Speed(MOTOR_FRONT_LEFT, speed);
        Motor_Set_Speed(MOTOR_FRONT_RIGHT, speed);
        Motor_Set_Speed(MOTOR_REAR_LEFT, speed);
        Motor_Set_Speed(MOTOR_REAR_RIGHT, speed);
    }
    
    // 정지 처리
    if (speed == 0) {
        Motor_Stop_All();
    }
    
    // 특수 버튼 처리
    if (ps2_data.buttons & PS2_CROSS) {
        // X 버튼: 긴급 정지
        Motor_Stop_All();
    }
    
    if (ps2_data.buttons & PS2_CIRCLE) {
        // O 버튼: 모터 테스트
        // 간단한 모터 테스트 실행
        Motor_Set_Direction(MOTOR_FRONT_LEFT, MOTOR_FORWARD);
        Motor_Set_Speed(MOTOR_FRONT_LEFT, 300);
        HAL_Delay(200);
        Motor_Set_Speed(MOTOR_FRONT_LEFT, 0);
    }
}
