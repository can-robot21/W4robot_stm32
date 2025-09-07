#include "motor.h"
#include "tim.h"
#include "gpio.h"

// 모터 제어를 위한 전역 변수
static TIM_HandleTypeDef *htim_motor = NULL;
static uint16_t motor_speeds[4] = {0, 0, 0, 0};
static uint8_t motor_directions[4] = {MOTOR_STOP, MOTOR_STOP, MOTOR_STOP, MOTOR_STOP};

// 모터 핀 정의 (TIM3 CH1-4 사용, 4개 모터 독립 제어)
#define MOTOR_FL_IN1_Pin  GPIO_PIN_6  // PA6 - TIM3_CH1 (전륜 왼쪽)
#define MOTOR_FL_IN2_Pin  GPIO_PIN_7  // PA7 - TIM3_CH2 (전륜 왼쪽)
#define MOTOR_FR_IN1_Pin  GPIO_PIN_0  // PB0 - TIM3_CH3 (전륜 오른쪽)
#define MOTOR_FR_IN2_Pin  GPIO_PIN_1  // PB1 - TIM3_CH4 (전륜 오른쪽)

// 모터 방향 제어 핀 정의 (4개 모터 독립)
#define MOTOR_FL_IN1_Port GPIOA
#define MOTOR_FL_IN2_Port GPIOA
#define MOTOR_FR_IN1_Port GPIOB
#define MOTOR_FR_IN2_Port GPIOB

// 후륜 모터는 별도 GPIO 핀 사용 (PA4, PA5, PB2, PB3)
#define MOTOR_RL_IN1_Pin  GPIO_PIN_4  // PA4 - 후륜 왼쪽 IN1
#define MOTOR_RL_IN2_Pin  GPIO_PIN_5  // PA5 - 후륜 왼쪽 IN2
#define MOTOR_RR_IN1_Pin  GPIO_PIN_2  // PB2 - 후륜 오른쪽 IN1
#define MOTOR_RR_IN2_Pin  GPIO_PIN_3  // PB3 - 후륜 오른쪽 IN2

#define MOTOR_RL_IN1_Port GPIOA
#define MOTOR_RL_IN2_Port GPIOA
#define MOTOR_RR_IN1_Port GPIOB
#define MOTOR_RR_IN2_Port GPIOB

// 모터 초기화
void Motor_Init(void) {
    // TIM3을 모터 제어용으로 사용
    htim_motor = &htim3;
    
    // GPIO 초기화는 이미 main.c에서 수행됨
    
    // TIM3 PWM 시작 (모든 채널)
    HAL_TIM_PWM_Start(htim_motor, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(htim_motor, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(htim_motor, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(htim_motor, TIM_CHANNEL_4);
    
    // 모든 모터 정지
    Motor_Stop_All();
}

// 특정 모터의 속도 설정
void Motor_Set_Speed(uint8_t motor_id, uint16_t speed) {
    if (motor_id >= 4 || speed > MOTOR_MAX_SPEED) {
        return;
    }
    
    motor_speeds[motor_id] = speed;
    
    // PWM 값 설정
    switch (motor_id) {
        case MOTOR_FRONT_LEFT:
            __HAL_TIM_SET_COMPARE(htim_motor, TIM_CHANNEL_1, speed);
            break;
        case MOTOR_FRONT_RIGHT:
            __HAL_TIM_SET_COMPARE(htim_motor, TIM_CHANNEL_2, speed);
            break;
        case MOTOR_REAR_LEFT:
            __HAL_TIM_SET_COMPARE(htim_motor, TIM_CHANNEL_3, speed);
            break;
        case MOTOR_REAR_RIGHT:
            __HAL_TIM_SET_COMPARE(htim_motor, TIM_CHANNEL_4, speed);
            break;
    }
}

// 특정 모터의 방향 설정
void Motor_Set_Direction(uint8_t motor_id, uint8_t direction) {
    if (motor_id >= 4) {
        return;
    }
    
    motor_directions[motor_id] = direction;
    
    // 방향 제어 핀 설정 (TB6612 드라이버, 4개 모터 독립)
    switch (motor_id) {
        case MOTOR_FRONT_LEFT:  // 0
            if (direction == MOTOR_FORWARD) {
                HAL_GPIO_WritePin(MOTOR_FL_IN1_Port, MOTOR_FL_IN1_Pin, GPIO_PIN_SET);
                HAL_GPIO_WritePin(MOTOR_FL_IN2_Port, MOTOR_FL_IN2_Pin, GPIO_PIN_RESET);
            } else if (direction == MOTOR_BACKWARD) {
                HAL_GPIO_WritePin(MOTOR_FL_IN1_Port, MOTOR_FL_IN1_Pin, GPIO_PIN_RESET);
                HAL_GPIO_WritePin(MOTOR_FL_IN2_Port, MOTOR_FL_IN2_Pin, GPIO_PIN_SET);
            } else { // MOTOR_STOP
                HAL_GPIO_WritePin(MOTOR_FL_IN1_Port, MOTOR_FL_IN1_Pin, GPIO_PIN_RESET);
                HAL_GPIO_WritePin(MOTOR_FL_IN2_Port, MOTOR_FL_IN2_Pin, GPIO_PIN_RESET);
            }
            break;
        case MOTOR_FRONT_RIGHT: // 1
            if (direction == MOTOR_FORWARD) {
                HAL_GPIO_WritePin(MOTOR_FR_IN1_Port, MOTOR_FR_IN1_Pin, GPIO_PIN_SET);
                HAL_GPIO_WritePin(MOTOR_FR_IN2_Port, MOTOR_FR_IN2_Pin, GPIO_PIN_RESET);
            } else if (direction == MOTOR_BACKWARD) {
                HAL_GPIO_WritePin(MOTOR_FR_IN1_Port, MOTOR_FR_IN1_Pin, GPIO_PIN_RESET);
                HAL_GPIO_WritePin(MOTOR_FR_IN2_Port, MOTOR_FR_IN2_Pin, GPIO_PIN_SET);
            } else { // MOTOR_STOP
                HAL_GPIO_WritePin(MOTOR_FR_IN1_Port, MOTOR_FR_IN1_Pin, GPIO_PIN_RESET);
                HAL_GPIO_WritePin(MOTOR_FR_IN2_Port, MOTOR_FR_IN2_Pin, GPIO_PIN_RESET);
            }
            break;
        case MOTOR_REAR_LEFT:   // 2
            if (direction == MOTOR_FORWARD) {
                HAL_GPIO_WritePin(MOTOR_RL_IN1_Port, MOTOR_RL_IN1_Pin, GPIO_PIN_SET);
                HAL_GPIO_WritePin(MOTOR_RL_IN2_Port, MOTOR_RL_IN2_Pin, GPIO_PIN_RESET);
            } else if (direction == MOTOR_BACKWARD) {
                HAL_GPIO_WritePin(MOTOR_RL_IN1_Port, MOTOR_RL_IN1_Pin, GPIO_PIN_RESET);
                HAL_GPIO_WritePin(MOTOR_RL_IN2_Port, MOTOR_RL_IN2_Pin, GPIO_PIN_SET);
            } else { // MOTOR_STOP
                HAL_GPIO_WritePin(MOTOR_RL_IN1_Port, MOTOR_RL_IN1_Pin, GPIO_PIN_RESET);
                HAL_GPIO_WritePin(MOTOR_RL_IN2_Port, MOTOR_RL_IN2_Pin, GPIO_PIN_RESET);
            }
            break;
        case MOTOR_REAR_RIGHT:  // 3
            if (direction == MOTOR_FORWARD) {
                HAL_GPIO_WritePin(MOTOR_RR_IN1_Port, MOTOR_RR_IN1_Pin, GPIO_PIN_SET);
                HAL_GPIO_WritePin(MOTOR_RR_IN2_Port, MOTOR_RR_IN2_Pin, GPIO_PIN_RESET);
            } else if (direction == MOTOR_BACKWARD) {
                HAL_GPIO_WritePin(MOTOR_RR_IN1_Port, MOTOR_RR_IN1_Pin, GPIO_PIN_RESET);
                HAL_GPIO_WritePin(MOTOR_RR_IN2_Port, MOTOR_RR_IN2_Pin, GPIO_PIN_SET);
            } else { // MOTOR_STOP
                HAL_GPIO_WritePin(MOTOR_RR_IN1_Port, MOTOR_RR_IN1_Pin, GPIO_PIN_RESET);
                HAL_GPIO_WritePin(MOTOR_RR_IN2_Port, MOTOR_RR_IN2_Pin, GPIO_PIN_RESET);
            }
            break;
    }
}

// 모든 모터 정지
void Motor_Stop_All(void) {
    for (int i = 0; i < 4; i++) {
        motor_speeds[i] = 0;
        motor_directions[i] = MOTOR_STOP;
    }
    
    // 모든 PWM 출력을 0으로 설정
    __HAL_TIM_SET_COMPARE(htim_motor, TIM_CHANNEL_1, 0);
    __HAL_TIM_SET_COMPARE(htim_motor, TIM_CHANNEL_2, 0);
    __HAL_TIM_SET_COMPARE(htim_motor, TIM_CHANNEL_3, 0);
    __HAL_TIM_SET_COMPARE(htim_motor, TIM_CHANNEL_4, 0);
    
    // 모든 모터의 방향 제어 핀을 LOW로 설정 (정지)
    // 전륜 모터
    HAL_GPIO_WritePin(MOTOR_FL_IN1_Port, MOTOR_FL_IN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_FL_IN2_Port, MOTOR_FL_IN2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_FR_IN1_Port, MOTOR_FR_IN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_FR_IN2_Port, MOTOR_FR_IN2_Pin, GPIO_PIN_RESET);
    
    // 후륜 모터
    HAL_GPIO_WritePin(MOTOR_RL_IN1_Port, MOTOR_RL_IN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_RL_IN2_Port, MOTOR_RL_IN2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_RR_IN1_Port, MOTOR_RR_IN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_RR_IN2_Port, MOTOR_RR_IN2_Pin, GPIO_PIN_RESET);
}

// 전진
void Motor_Forward(uint16_t speed) {
    for (int i = 0; i < 4; i++) {
        motor_directions[i] = MOTOR_FORWARD;
        Motor_Set_Direction(i, MOTOR_FORWARD);  // 방향 설정
        Motor_Set_Speed(i, speed);
    }
}

// 후진
void Motor_Backward(uint16_t speed) {
    for (int i = 0; i < 4; i++) {
        motor_directions[i] = MOTOR_BACKWARD;
        Motor_Set_Direction(i, MOTOR_BACKWARD);  // 방향 설정
        Motor_Set_Speed(i, speed);
    }
}

// 좌회전
void Motor_Turn_Left(uint16_t speed) {
    // 왼쪽 모터 정지, 오른쪽 모터 전진
    Motor_Set_Speed(MOTOR_FRONT_LEFT, 0);
    Motor_Set_Speed(MOTOR_REAR_LEFT, 0);
    Motor_Set_Speed(MOTOR_FRONT_RIGHT, speed);
    Motor_Set_Speed(MOTOR_REAR_RIGHT, speed);
    
    motor_directions[MOTOR_FRONT_LEFT] = MOTOR_STOP;
    motor_directions[MOTOR_REAR_LEFT] = MOTOR_STOP;
    motor_directions[MOTOR_FRONT_RIGHT] = MOTOR_FORWARD;
    motor_directions[MOTOR_REAR_RIGHT] = MOTOR_FORWARD;
}

// 우회전
void Motor_Turn_Right(uint16_t speed) {
    // 오른쪽 모터 정지, 왼쪽 모터 전진
    Motor_Set_Speed(MOTOR_FRONT_RIGHT, 0);
    Motor_Set_Speed(MOTOR_REAR_RIGHT, 0);
    Motor_Set_Speed(MOTOR_FRONT_LEFT, speed);
    Motor_Set_Speed(MOTOR_REAR_LEFT, speed);
    
    motor_directions[MOTOR_FRONT_RIGHT] = MOTOR_STOP;
    motor_directions[MOTOR_REAR_RIGHT] = MOTOR_STOP;
    motor_directions[MOTOR_FRONT_LEFT] = MOTOR_FORWARD;
    motor_directions[MOTOR_REAR_LEFT] = MOTOR_FORWARD;
}

// 특정 모터의 현재 속도 가져오기
uint16_t Motor_Get_Speed(uint8_t motor_id) {
    if (motor_id >= 4) {
        return 0;
    }
    return motor_speeds[motor_id];
}

// 특정 모터의 현재 방향 가져오기
uint8_t Motor_Get_Direction(uint8_t motor_id) {
    if (motor_id >= 4) {
        return MOTOR_STOP;
    }
    return motor_directions[motor_id];
} 

