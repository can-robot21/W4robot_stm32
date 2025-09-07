#ifndef __BLUETOOTH_H
#define __BLUETOOTH_H

#include "stm32f1xx_hal.h"

// 함수 선언
void Bluetooth_Init(void);
void Bluetooth_Send_Data(uint8_t data);
void Bluetooth_Send_String(const char* str);
uint8_t Bluetooth_Receive_Data(void);
uint8_t Bluetooth_Data_Available(void);
void Bluetooth_Process_Command(uint8_t command);
void Bluetooth_UART_Callback(void);

#endif
