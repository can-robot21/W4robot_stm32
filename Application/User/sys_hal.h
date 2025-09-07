#ifndef _SYS_HAL_H
#define _SYS_HAL_H

//========================================================================
// HAL Library Headers for Moebius Robot

#include "stm32f1xx_hal.h"
#include "main.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

// Basic type definitions for compatibility
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;

// Configuration defines
#define MPU6xxx_ENABLE 1
#define OLED_DISPLAY_ENABLE 1
#define ENCODER_ENABLE 1

// System configuration
extern u8 Flag_Left, Flag_Right, Flag_Direction;
extern u8 Flag_Stop, Flag_Show;
extern int Encoder_A, Encoder_B, Encoder_C, Encoder_D;
extern long int Position_A, Position_B, Position_C, Position_D, Rate_A, Rate_B, Rate_C, Rate_D;
extern int Encoder_A_EXTI;
extern long int Motor_A, Motor_B, Motor_C, Motor_D;
extern long int Target_A, Target_B, Target_C, Target_D;
extern int Voltage;
extern float Show_Data_Mb;
extern u8 delay_50, delay_flag;
extern u8 Run_Flag;
extern u8 rxbuf[8], Urxbuf[8], CAN_ON_Flag, Usart_ON_Flag, PS2_ON_Flag, Usart_Flag, PID_Send, Flash_Send;
extern u8 txbuf[8], txbuf2[8], Turn_Flag;
extern float Pitch, Roll, Yaw, Move_X, Move_Y, Move_Z;
extern u16 PID_Parameter[10], Flash_Parameter[10];
extern float Position_KP, Position_KI, Position_KD;
extern float Velocity_KP, Velocity_KI;
extern int RC_Velocity, RC_Position;
extern int PS2_LX, PS2_LY, PS2_RX, PS2_RY, PS2_KEY;
extern int Gryo_Z;

// HAL Timer handles (declared in main.c)
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3; 
extern TIM_HandleTypeDef htim4;
extern TIM_HandleTypeDef htim5;
extern TIM_HandleTypeDef htim8;

// HAL Communication handles
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart3;
extern I2C_HandleTypeDef hi2c1;
extern ADC_HandleTypeDef hadc1;

// Include HAL-compatible hardware drivers
#include "../HardWare/MOTOR/motor_hal.h"
#include "../HardWare/PS2/ps2_hal.h"

#endif /* _SYS_HAL_H */