#ifndef __MOTOR_HAL_H
#define __MOTOR_HAL_H

#include "main.h"

/**************************************************************************
作者：莫比乌斯科技
我的淘宝小店：https://moebius.taobao.com/
Converted to HAL Library for STM32CubeIDE compatibility
**************************************************************************/

// Basic type definitions for compatibility (defined in main.c)
// typedef unsigned char u8;

// Motor direction pins (HAL compatible) - 실제 하드웨어에 맞게 수정
// Motor A: PA0, PA1
#define INA1_Port GPIOA
#define INA1_Pin  GPIO_PIN_0
#define INA2_Port GPIOA  
#define INA2_Pin  GPIO_PIN_1

// Motor B: PB4, PB5
#define INB1_Port GPIOB
#define INB1_Pin  GPIO_PIN_4
#define INB2_Port GPIOB
#define INB2_Pin  GPIO_PIN_5

// Motor C: PA5 (PA4는 PS2_CLK로 사용)
#define INC1_Port GPIOA
#define INC1_Pin  GPIO_PIN_5
#define INC2_Port GPIOA
#define INC2_Pin  GPIO_PIN_5  // 단일 핀 사용

// Motor D: PB2, PB3
#define IND1_Port GPIOB
#define IND1_Pin  GPIO_PIN_2
#define IND2_Port GPIOB
#define IND2_Pin  GPIO_PIN_3

// STBY 핀: PA8
#define STBY_Port GPIOA
#define STBY_Pin  GPIO_PIN_8

// HAL GPIO macros for motor direction control
#define INA1_SET()   HAL_GPIO_WritePin(INA1_Port, INA1_Pin, GPIO_PIN_SET)
#define INA1_RESET() HAL_GPIO_WritePin(INA1_Port, INA1_Pin, GPIO_PIN_RESET)
#define INA2_SET()   HAL_GPIO_WritePin(INA2_Port, INA2_Pin, GPIO_PIN_SET)
#define INA2_RESET() HAL_GPIO_WritePin(INA2_Port, INA2_Pin, GPIO_PIN_RESET)

#define INB1_SET()   HAL_GPIO_WritePin(INB1_Port, INB1_Pin, GPIO_PIN_SET)
#define INB1_RESET() HAL_GPIO_WritePin(INB1_Port, INB1_Pin, GPIO_PIN_RESET)
#define INB2_SET()   HAL_GPIO_WritePin(INB2_Port, INB2_Pin, GPIO_PIN_SET)
#define INB2_RESET() HAL_GPIO_WritePin(INB2_Port, INB2_Pin, GPIO_PIN_RESET)

#define INC1_SET()   HAL_GPIO_WritePin(INC1_Port, INC1_Pin, GPIO_PIN_SET)
#define INC1_RESET() HAL_GPIO_WritePin(INC1_Port, INC1_Pin, GPIO_PIN_RESET)
#define INC2_SET()   HAL_GPIO_WritePin(INC2_Port, INC2_Pin, GPIO_PIN_SET)
#define INC2_RESET() HAL_GPIO_WritePin(INC2_Port, INC2_Pin, GPIO_PIN_RESET)

#define IND1_SET()   HAL_GPIO_WritePin(IND1_Port, IND1_Pin, GPIO_PIN_SET)
#define IND1_RESET() HAL_GPIO_WritePin(IND1_Port, IND1_Pin, GPIO_PIN_RESET)
#define IND2_SET()   HAL_GPIO_WritePin(IND2_Port, IND2_Pin, GPIO_PIN_SET)
#define IND2_RESET() HAL_GPIO_WritePin(IND2_Port, IND2_Pin, GPIO_PIN_RESET)

#define STBY_SET()   HAL_GPIO_WritePin(STBY_Port, STBY_Pin, GPIO_PIN_SET)
#define STBY_RESET() HAL_GPIO_WritePin(STBY_Port, STBY_Pin, GPIO_PIN_RESET)

// HAL PWM macros (using TIM3) - Direct register access for performance
#define Set_MotorPWMA(x) (TIM3->CCR1 = (x))
#define Set_MotorPWMB(x) (TIM3->CCR2 = (x))
#define Set_MotorPWMC(x) (TIM3->CCR3 = (x))
#define Set_MotorPWMD(x) (TIM3->CCR4 = (x))

// Motor control functions
void MiniBalance_Motor_HAL_Init(void);
void Motor_Set_Direction_A(uint8_t direction);
void Motor_Set_Direction_B(uint8_t direction);
void Motor_Set_Direction_C(uint8_t direction);
void Motor_Set_Direction_D(uint8_t direction);

// Motor direction definitions
#define MOTOR_FORWARD  1
#define MOTOR_BACKWARD 0

#endif /* __MOTOR_HAL_H */