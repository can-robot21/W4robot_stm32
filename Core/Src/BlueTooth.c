#include "BlueTooth.h"
#include "usart.h"
#include "motor.h"
#include <string.h>
#include <stdio.h>

// 블루투스 통신을 위한 전역 변수 (USART2 사용)
static UART_HandleTypeDef *huart_bluetooth = NULL;
static uint8_t rx_buffer[256];
static uint16_t rx_index = 0;

// 큐 관련 변수
#define MAX_QUEUE_SIZE 20
static uint8_t command_queue[MAX_QUEUE_SIZE];
static uint8_t queue_head = 0;
static uint8_t queue_tail = 0;
static uint8_t queue_count = 0;

// 큐 함수들
static void enqueue_command(uint8_t command) {
    if (queue_count < MAX_QUEUE_SIZE) {
        command_queue[queue_tail] = command;
        queue_tail = (queue_tail + 1) % MAX_QUEUE_SIZE;
        queue_count++;
    }
}

static uint8_t dequeue_command(void) {
    uint8_t command = 0;
    if (queue_count > 0) {
        command = command_queue[queue_head];
        queue_head = (queue_head + 1) % MAX_QUEUE_SIZE;
        queue_count--;
    }
    return command;
}

// 블루투스 초기화 (USART2 사용)
void Bluetooth_Init(void) {
    // USART2를 블루투스 통신용으로 사용
    huart_bluetooth = &huart2;
    
    // 수신 인터럽트 활성화
    HAL_UART_Receive_IT(huart_bluetooth, &rx_buffer[rx_index], 1);
}

// 블루투스 데이터 전송
void Bluetooth_Send_Data(uint8_t data) {
    HAL_UART_Transmit(huart_bluetooth, &data, 1, 1000);
}

// 블루투스 문자열 전송
void Bluetooth_Send_String(const char* str) {
    HAL_UART_Transmit(huart_bluetooth, (uint8_t*)str, strlen(str), 1000);
}

// 블루투스 데이터 수신 (큐에서)
uint8_t Bluetooth_Receive_Data(void) {
    return dequeue_command();
}

// 블루투스 데이터 수신 가능 여부 확인
uint8_t Bluetooth_Data_Available(void) {
    return (queue_count > 0);
}

// 블루투스 명령 처리
void Bluetooth_Process_Command(uint8_t command) {
    switch (command) {
        case '?': // PING/QUERY
            Bluetooth_Send_String("OK STM32\n");
            break;
        case 'P': // PING
            Bluetooth_Send_String("PONG\n");
            break;
        case 'S': // STATUS
            {
                char status_msg[128];
                snprintf(status_msg, sizeof(status_msg), 
                         "MOTORS=OK,STBY=1,PWMS=%04d,%04d,%04d,%04d\n", 
                         Motor_Get_Speed(0), Motor_Get_Speed(1), 
                         Motor_Get_Speed(2), Motor_Get_Speed(3));
                Bluetooth_Send_String(status_msg);
            }
            break;
        case 'F': // Forward
            Motor_Forward(500);
            Bluetooth_Send_String("OK Forward\n");
            break;
        case 'B': // Backward
            Motor_Backward(500);
            Bluetooth_Send_String("OK Backward\n");
            break;
        case 'L': // Left
            Motor_Turn_Left(500);
            Bluetooth_Send_String("OK Left\n");
            break;
        case 'R': // Right
            Motor_Turn_Right(500);
            Bluetooth_Send_String("OK Right\n");
            break;
        case 'X': // Stop
            Motor_Stop_All();
            Bluetooth_Send_String("OK Stop\n");
            break;
        case 'T': // Test
            Bluetooth_Send_String("Bluetooth Test OK\n");
            break;
        case 'H': // Help
            Bluetooth_Send_String("Commands: ?, P, S, F, B, L, R, X, T, H\n");
            break;
        default:
            // 알 수 없는 명령
            Bluetooth_Send_String("ERROR: Unknown Command\n");
            break;
    }
}

// UART 수신 완료 콜백 (USART2만 처리)
// 이 함수는 stm32f1xx_it.c의 USART2_IRQHandler에서 호출됨
void Bluetooth_UART_Callback(void) {
    // 수신된 데이터를 큐에 저장
    enqueue_command(rx_buffer[rx_index]);
    
    // 다음 수신을 위해 인덱스 증가
    rx_index = (rx_index + 1) % 256;
    
    // 다음 수신 인터럽트 활성화
    HAL_UART_Receive_IT(huart_bluetooth, &rx_buffer[rx_index], 1);
} 	

 



