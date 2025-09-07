#ifndef __MOTOR_H
#define __MOTOR_H

#include "stm32f1xx_hal.h"

// 모터 제어를 위한 정의
#define MOTOR_FRONT_LEFT  0
#define MOTOR_FRONT_RIGHT 1
#define MOTOR_REAR_LEFT   2
#define MOTOR_REAR_RIGHT  3

// 모터 방향 제어
#define MOTOR_FORWARD     1
#define MOTOR_BACKWARD    2
#define MOTOR_STOP        0

// 모터 속도 범위 (0-1000)
#define MOTOR_MAX_SPEED   1000
#define MOTOR_MIN_SPEED   0

// 모터 핀 정의 (외부에서 접근 가능)
#define MOTOR_FL_IN1_Pin  GPIO_PIN_6   // PA6 - TIM3_CH1 (전륜 왼쪽)
#define MOTOR_FL_IN2_Pin  GPIO_PIN_7   // PA7 - TIM3_CH2 (전륜 왼쪽)
#define MOTOR_FR_IN1_Pin  GPIO_PIN_0   // PB0 - TIM3_CH3 (전륜 오른쪽)
#define MOTOR_FR_IN2_Pin  GPIO_PIN_1   // PB1 - TIM3_CH4 (전륜 오른쪽)
#define MOTOR_RL_IN1_Pin  GPIO_PIN_4   // PA4 - 후륜 왼쪽 IN1
#define MOTOR_RL_IN2_Pin  GPIO_PIN_5   // PA5 - 후륜 왼쪽 IN2
#define MOTOR_RR_IN1_Pin  GPIO_PIN_2   // PB2 - 후륜 오른쪽 IN1
#define MOTOR_RR_IN2_Pin  GPIO_PIN_3   // PB3 - 후륜 오른쪽 IN2

// 함수 선언
void Motor_Init(void);
void Motor_Set_Speed(uint8_t motor_id, uint16_t speed);
void Motor_Set_Direction(uint8_t motor_id, uint8_t direction);
void Motor_Stop_All(void);
void Motor_Forward(uint16_t speed);
void Motor_Backward(uint16_t speed);
void Motor_Turn_Left(uint16_t speed);
void Motor_Turn_Right(uint16_t speed);
uint16_t Motor_Get_Speed(uint8_t motor_id);
uint8_t Motor_Get_Direction(uint8_t motor_id);

#endif
