#ifndef __MOTOR_HAL_H
#define __MOTOR_HAL_H

#include "../../User/sys_hal.h"

/**************************************************************************
作者：莫比乌斯科技
我的淘宝小店：https://moebius.taobao.com/
Converted to HAL Library for STM32CubeIDE compatibility
**************************************************************************/

// Motor direction pins (HAL compatible)
#define INA1_Port GPIOA
#define INA1_Pin  GPIO_PIN_0
#define INA2_Port GPIOA  
#define INA2_Pin  GPIO_PIN_1

#define INB1_Port GPIOB
#define INB1_Pin  GPIO_PIN_4
#define INB2_Port GPIOB
#define INB2_Pin  GPIO_PIN_5

#define INC1_Port GPIOB
#define INC1_Pin  GPIO_PIN_0
#define INC2_Port GPIOB
#define INC2_Pin  GPIO_PIN_1

#define IND1_Port GPIOC
#define IND1_Pin  GPIO_PIN_4
#define IND2_Port GPIOC
#define IND2_Pin  GPIO_PIN_5

#define EN_Port   GPIOA
#define EN_Pin    GPIO_PIN_12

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

#define EN_READ()    HAL_GPIO_ReadPin(EN_Port, EN_Pin)

// HAL PWM macros (using TIM8)
#define Set_MotorPWMA(x) __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_1, (x))
#define Set_MotorPWMB(x) __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_2, (x))
#define Set_MotorPWMC(x) __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_3, (x))
#define Set_MotorPWMD(x) __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_4, (x))

// Motor control functions
void MiniBalance_Motor_HAL_Init(void);
void Motor_Set_Direction_A(u8 direction);
void Motor_Set_Direction_B(u8 direction);
void Motor_Set_Direction_C(u8 direction);
void Motor_Set_Direction_D(u8 direction);

// Motor direction definitions
#define MOTOR_FORWARD  1
#define MOTOR_BACKWARD 0

#endif /* __MOTOR_HAL_H */