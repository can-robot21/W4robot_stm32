#ifndef __PS2_HAL_H
#define __PS2_HAL_H

#include "main.h"

// Basic type definitions (defined in main.c)
// typedef unsigned char u8;
// typedef unsigned short u16;

/**************************************************************************
PS2 Controller HAL Driver for STM32CubeIDE
Based on original pstwo.h - converted to HAL library
**************************************************************************/

// PS2 SPI pins (software SPI implementation) - 충돌 해결된 새로운 매핑
#define PS2_DI_Port   GPIOC      // PS2 Data Input (컨트롤러 -> MCU)
#define PS2_DI_Pin    GPIO_PIN_1
#define PS2_DO_Port   GPIOA      // PS2 Data Output (MCU -> 컨트롤러, 기존 SPI1_SCK 대체)
#define PS2_DO_Pin    GPIO_PIN_5
#define PS2_CS_Port   GPIOC      // PS2 Chip Select
#define PS2_CS_Pin    GPIO_PIN_2
#define PS2_CLK_Port  GPIOA      // PS2 Clock (SPI1과 충돌 해결)
#define PS2_CLK_Pin   GPIO_PIN_4

// HAL GPIO macros for PS2 control
#define DI_READ()     HAL_GPIO_ReadPin(PS2_DI_Port, PS2_DI_Pin)
#define DO_HIGH()     HAL_GPIO_WritePin(PS2_DO_Port, PS2_DO_Pin, GPIO_PIN_SET)
#define DO_LOW()      HAL_GPIO_WritePin(PS2_DO_Port, PS2_DO_Pin, GPIO_PIN_RESET)
#define CS_HIGH()     HAL_GPIO_WritePin(PS2_CS_Port, PS2_CS_Pin, GPIO_PIN_SET)
#define CS_LOW()      HAL_GPIO_WritePin(PS2_CS_Port, PS2_CS_Pin, GPIO_PIN_RESET)
#define CLK_HIGH()    HAL_GPIO_WritePin(PS2_CLK_Port, PS2_CLK_Pin, GPIO_PIN_SET)
#define CLK_LOW()     HAL_GPIO_WritePin(PS2_CLK_Port, PS2_CLK_Pin, GPIO_PIN_RESET)

// PS2 button constants
#define PSB_SELECT      1
#define PSB_L3          2
#define PSB_R3          3
#define PSB_START       4
#define PSB_PAD_UP      5
#define PSB_PAD_RIGHT   6
#define PSB_PAD_DOWN    7
#define PSB_PAD_LEFT    8
#define PSB_L2          9
#define PSB_R2          10
#define PSB_L1          11
#define PSB_R1          12
#define PSB_GREEN       13
#define PSB_RED         14
#define PSB_BLUE        15
#define PSB_PINK        16

// Alternative button names
#define PSB_TRIANGLE    13
#define PSB_CIRCLE      14  
#define PSB_CROSS       15
#define PSB_SQUARE      16

// PS2 data structure  
typedef struct {
    uint8_t connected;
    uint8_t data[9];
    uint8_t buttons;
    uint8_t analog_lx;
    uint8_t analog_ly;
    uint8_t analog_rx;
    uint8_t analog_ry;
} PS2_Data_t;

// Global PS2 variables (main ones defined in main.c)
extern PS2_Data_t PS2_Data;

// Function prototypes
void PS2_HAL_Init(void);
uint8_t PS2_ReadData(void);
void PS2_SendCommand(uint8_t CMD);
uint8_t PS2_RedLight(void);
void PS2_TurnOnAnalogMode(void);
void PS2_VibrationMode(void);
uint8_t PS2_ButtonPressed(uint8_t button);
void PS2_Process_Data(void);

// Delay functions (using HAL)
void PS2_Delay_us(uint16_t us);

#endif /* __PS2_HAL_H */