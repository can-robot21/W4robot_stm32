#include "motor_hal.h"

// Type definitions for this file
typedef unsigned char u8;

/**************************************************************************
作者：莫比乌斯科技
我的淘宝小店：https://moebius.taobao.com/
HAL Library version for STM32CubeIDE
**************************************************************************/

void MiniBalance_Motor_HAL_Init(void)
{
    // Motor GPIO pins are already initialized in MX_GPIO_Init()
    // PWM is initialized in MX_TIM8_Init()
    
    // Set all motor direction pins to safe state (stopped)
    INA1_RESET(); INA2_RESET();
    INB1_RESET(); INB2_RESET();
    INC1_RESET(); INC2_RESET();
    IND1_RESET(); IND2_RESET();
    
    // Set all PWM to 0 (motors stopped)
    Set_MotorPWMA(0);
    Set_MotorPWMB(0);
    Set_MotorPWMC(0);
    Set_MotorPWMD(0);
}

void Motor_Set_Direction_A(u8 direction)
{
    if (direction == MOTOR_FORWARD) {
        INA1_SET();
        INA2_RESET();
    } else {
        INA1_RESET();
        INA2_SET();
    }
}

void Motor_Set_Direction_B(u8 direction)
{
    if (direction == MOTOR_FORWARD) {
        INB1_SET();
        INB2_RESET();
    } else {
        INB1_RESET();
        INB2_SET();
    }
}

void Motor_Set_Direction_C(u8 direction)
{
    if (direction == MOTOR_FORWARD) {
        INC1_SET();
        INC2_RESET();
    } else {
        INC1_RESET();
        INC2_SET();
    }
}

void Motor_Set_Direction_D(u8 direction)
{
    if (direction == MOTOR_FORWARD) {
        IND1_SET();
        IND2_RESET();
    } else {
        IND1_RESET();
        IND2_SET();
    }
}