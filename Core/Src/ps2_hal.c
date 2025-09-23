#include "ps2_hal.h"
#include <string.h>
#include <stdio.h>

// Type definitions for this file
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

/**************************************************************************
PS2 Controller HAL Driver for STM32CubeIDE
Based on original pstwo.c - converted to HAL library  
**************************************************************************/

// Global PS2 variables (defined in main.c to avoid conflicts)
/* PS2_Data는 main.c에서 정의됨 - 중복 정의 제거 */
extern int PS2_KEY;
extern int PS2_LX, PS2_LY, PS2_RX, PS2_RY;

// PS2 command codes
const uint8_t Comd[2] = {0x01, 0x42};
const uint8_t Mode[2] = {0x01, 0x43};

void PS2_HAL_Init(void)
{
    // PS2 GPIO pins are already initialized in MX_GPIO_Init()
    // Set initial states
    CS_HIGH();
    CLK_HIGH();
    DO_HIGH();
    
    // Clear PS2 data structure
    memset(&PS2_Data, 0, sizeof(PS2_Data));
    PS2_KEY = 0;
    PS2_LX = PS2_LY = PS2_RX = PS2_RY = 0;
    
    // Wait for controller stabilization
    HAL_Delay(100);
    
    printf("PS2 Controller HAL Initializing...\r\n");
    
    // Try initial handshake
    u8 retry = 0;
    while(retry < 5) {
        CS_LOW();
        PS2_SendCommand(0x01);
        u8 response = PS2_ReadData();
        CS_HIGH();
        
        if(response == 0x41 || response == 0xFF) {
            printf("PS2 Controller detected (response: 0x%02X)\r\n", response);
            break;
        }
        retry++;
        HAL_Delay(50);
    }
    
    if(retry >= 5) {
        printf("PS2 Controller not detected - continuing anyway\r\n");
    }
    
    // Initialize analog mode
    PS2_TurnOnAnalogMode();
    HAL_Delay(100);
    
    printf("PS2 Controller HAL Ready\r\n");
}

void PS2_Delay_us(u16 us)
{
    // Optimized delay using __NOP() for better precision
    volatile u32 count = us * 18; // 72MHz / 4 = 18 cycles per microsecond
    while(count--) {
        __NOP();
    }
}

u8 PS2_ReadData(void)
{
    u8 byte = 0;
    u8 i;
    
    for(i = 0; i < 8; i++) {
        if(DI_READ()) {
            byte = byte | (0x80 >> i);
        }
        CLK_HIGH();
        PS2_Delay_us(5);
        CLK_LOW();
        PS2_Delay_us(5);
    }
    return byte;
}

void PS2_SendCommand(u8 CMD)
{
    u8 i;
    
    for(i = 0; i < 8; i++) {
        if(CMD & (0x01 << i)) {
            DO_HIGH();
        } else {
            DO_LOW();
        }
        CLK_HIGH();
        PS2_Delay_us(5);
        CLK_LOW();
        PS2_Delay_us(5);
    }
}

u8 PS2_RedLight(void)
{
    CS_LOW();
    PS2_SendCommand(Comd[0]); // 0x01
    PS2_Data.data[0] = PS2_ReadData(); 
    PS2_SendCommand(Comd[1]); // 0x42
    PS2_Data.data[1] = PS2_ReadData();
    
    CS_HIGH();
    
    if(PS2_Data.data[1] == 0x73) {
        return 0; // Red light mode
    } else {
        return 1; // Green light mode
    }
}

void PS2_TurnOnAnalogMode(void)
{
    CS_LOW();
    PS2_SendCommand(0x01);  
    PS2_ReadData(); 
    PS2_SendCommand(0x43);  
    PS2_ReadData();
    PS2_SendCommand(0x00);
    PS2_ReadData();
    PS2_SendCommand(0x01);
    PS2_ReadData();
    PS2_SendCommand(0x00);
    PS2_ReadData();
    CS_HIGH();
    
    PS2_Delay_us(500);
}

void PS2_VibrationMode(void)
{
    CS_LOW();
    PS2_SendCommand(0x01);
    PS2_ReadData();
    PS2_SendCommand(0x43);
    PS2_ReadData();
    PS2_SendCommand(0x00);
    PS2_ReadData();
    PS2_SendCommand(0x01);
    PS2_ReadData();
    PS2_SendCommand(0x03);
    PS2_ReadData();
    CS_HIGH();
    
    PS2_Delay_us(500);
}

u8 PS2_ButtonPressed(u8 button)
{
    if(PS2_Data.connected == 0) return 0;
    
    switch(button) {
        case PSB_SELECT:    return (PS2_Data.data[3] & 0x01) ? 0 : 1;
        case PSB_L3:        return (PS2_Data.data[3] & 0x02) ? 0 : 1;
        case PSB_R3:        return (PS2_Data.data[3] & 0x04) ? 0 : 1;
        case PSB_START:     return (PS2_Data.data[3] & 0x08) ? 0 : 1;
        case PSB_PAD_UP:    return (PS2_Data.data[3] & 0x10) ? 0 : 1;
        case PSB_PAD_RIGHT: return (PS2_Data.data[3] & 0x20) ? 0 : 1;
        case PSB_PAD_DOWN:  return (PS2_Data.data[3] & 0x40) ? 0 : 1;
        case PSB_PAD_LEFT:  return (PS2_Data.data[3] & 0x80) ? 0 : 1;
        
        case PSB_L2:        return (PS2_Data.data[4] & 0x01) ? 0 : 1;
        case PSB_R2:        return (PS2_Data.data[4] & 0x02) ? 0 : 1;
        case PSB_L1:        return (PS2_Data.data[4] & 0x04) ? 0 : 1;
        case PSB_R1:        return (PS2_Data.data[4] & 0x08) ? 0 : 1;
        case PSB_TRIANGLE:  return (PS2_Data.data[4] & 0x10) ? 0 : 1;
        case PSB_CIRCLE:    return (PS2_Data.data[4] & 0x20) ? 0 : 1;
        case PSB_CROSS:     return (PS2_Data.data[4] & 0x40) ? 0 : 1;
        case PSB_SQUARE:    return (PS2_Data.data[4] & 0x80) ? 0 : 1;
        
        default: return 0;
    }
}

void PS2_Process_Data(void)
{
    u8 i;
    static u8 connection_retry = 0;
    static u8 last_connection_state = 0;
    
    // Try to read PS2 controller with improved error handling
    CS_LOW();
    PS2_Delay_us(5);
    
    PS2_SendCommand(Comd[0]); // 0x01
    PS2_Data.data[0] = PS2_ReadData(); 
    PS2_SendCommand(Comd[1]); // 0x42
    PS2_Data.data[1] = PS2_ReadData();
    
    // Read remaining data bytes
    for(i = 2; i < 9; i++) {
        PS2_Data.data[i] = PS2_ReadData();
        PS2_Delay_us(3);
    }
    
    CS_HIGH();
    PS2_Delay_us(10);
    
    // Enhanced connection detection - 더 관대한 응답값 검증
    if(PS2_Data.data[1] == 0x73 || PS2_Data.data[1] == 0x41 || 
       PS2_Data.data[1] == 0x79 || PS2_Data.data[1] == 0x12 ||
       (PS2_Data.data[1] >= 0x40 && PS2_Data.data[1] <= 0x7F)) {
        PS2_Data.connected = 1;
        connection_retry = 0;
        
        // Connection state change detection
        if(!last_connection_state) {
            printf("PS2 Controller connected (ID: 0x%02X)\r\n", PS2_Data.data[1]);
        }
        last_connection_state = 1;
        
        // Read analog stick values with proper scaling
        PS2_LX = (int)PS2_Data.data[7] - 128; // Convert to -128 to +127
        PS2_LY = (int)PS2_Data.data[8] - 128;
        PS2_RX = (int)PS2_Data.data[5] - 128;
        PS2_RY = (int)PS2_Data.data[6] - 128;
        
        // Apply simple filtering to reduce noise
        static int prev_lx = 0, prev_ly = 0, prev_rx = 0, prev_ry = 0;
        PS2_LX = (PS2_LX + prev_lx) / 2;
        PS2_LY = (PS2_LY + prev_ly) / 2;
        PS2_RX = (PS2_RX + prev_rx) / 2;
        PS2_RY = (PS2_RY + prev_ry) / 2;
        prev_lx = PS2_LX; prev_ly = PS2_LY;
        prev_rx = PS2_RX; prev_ry = PS2_RY;
        
        // Detect button presses with priority
        PS2_KEY = 0;
        for(i = 1; i <= 16; i++) {
            if(PS2_ButtonPressed(i)) {
                PS2_KEY = i;
                break;
            }
        }
        
    } else {
        // Connection lost or not established
        connection_retry++;
        
        if(connection_retry > 3) {
            if(last_connection_state) {
                printf("PS2 Controller disconnected\r\n");
            }
            PS2_Data.connected = 0;
            last_connection_state = 0;
            PS2_KEY = 0;
            PS2_LX = PS2_LY = PS2_RX = PS2_RY = 0;
        }
        
        // Try to reconnect every few attempts
        if(connection_retry >= 10) {
            connection_retry = 0;
            PS2_TurnOnAnalogMode(); // Try to reinitialize analog mode
        }
    }
}