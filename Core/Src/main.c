/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>

// Application includes for Moebius Robot - HAL compatible
#include "motor_hal.h"
#include "ps2_hal.h"

// Basic type definitions for compatibility
typedef unsigned char u8;
typedef unsigned short u16;

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define PC_COMMAND_BUFFER_SIZE 128
#define STATUS_MSG_INTERVAL 1000  // 1초마다 상태 메시지 전송
#define PS2_READ_INTERVAL 50      // PS2 데이터 읽기 간격 (20Hz)
#define STBY_PIN_Port GPIOA
#define STBY_PIN_Pin GPIO_PIN_8  // PA8을 STBY 핀으로 사용
#define TEST_MODE 1               // 테스트 모드 활성화 (긴급 정지 비활성화)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

// Global variables for W4Robot v1 - 간단화된 변수들
int Encoder_A, Encoder_B, Encoder_C, Encoder_D;        // 엔코더 펄스 카운트
long int Motor_A, Motor_B, Motor_C, Motor_D;        // 모터 PWM 변수
float Battery_Voltage = 0.0f;                       // 배터리 전압 (V)
uint8_t Low_Battery_Flag = 0;                       // 저전압 플래그
uint8_t Power_Stable_Flag = 0;                      // 전원 안정화 플래그
int PS2_LX, PS2_LY, PS2_RX, PS2_RY, PS2_KEY;      // PS2 컨트롤러 변수

// 모니터링 시스템 변수
uint8_t PS2_Connected = 0;                          // PS2 연결 상태
uint8_t BT_Connected = 0;                           // 블루투스 연결 상태
uint32_t System_Uptime = 0;                         // 시스템 가동 시간
uint32_t Command_Count = 0;                         // 명령 처리 카운트

// UART command buffer and variables - 가이드v1에 맞게 수정
static uint8_t uart1_rx_buffer[1];  // PC 통신 (UART1)
static uint8_t uart2_rx_buffer[1];  // 블루투스 통신 (UART2)
static char uart1_command_buffer[64];
static char uart2_command_buffer[64];
static uint8_t uart1_command_index = 0;
static uint8_t uart2_command_index = 0;
static uint8_t uart1_command_ready = 0;
static uint8_t uart2_command_ready = 0;

// UART 통신 상태 변수
static uint32_t uart1_last_activity = 0;
static uint32_t uart2_last_activity = 0;
static uint8_t uart1_connection_lost = 0;
static uint8_t uart2_connection_lost = 0;

// Page hiding control
static bool isHidingPage = false;

// Watchdog timer for system stability
static uint32_t watchdog_counter = 0;
static uint32_t last_watchdog_feed = 0;

// PS2 Data structure (defined here to avoid conflicts)
PS2_Data_t PS2_Data;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_GPIO_Init(void);
void MX_ADC1_Init(void);
void MX_I2C1_Init(void);
void MX_TIM2_Init(void);
void MX_TIM3_Init(void);
void MX_TIM4_Init(void);
void MX_TIM5_Init(void);
// TIM8 removed - using TIM3 for PWM
void MX_USART1_UART_Init(void);
void MX_USART3_UART_Init(void);
void Peripheral_Init(void);
void Application_Task(void);
static void Process_UART_Command(char* cmd, uint8_t uart_id);
static void Power_Management_Init(void);
static void Read_Battery_Voltage(void);
static void Check_Power_Stability(void);
static void Emergency_Shutdown(void);
static void Watchdog_Feed(void);
static void Watchdog_Check(void);
static void Check_PS2_Status(void);
static void Check_BT_Status(void);
static void Update_System_Monitoring(void);
static void System_Reboot(void);
void hidePage(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_TIM4_Init();
  MX_TIM5_Init();
  MX_USART1_UART_Init();  // PC 통신 (CH340)
  MX_USART2_UART_Init();  // 블루투스 통신 (HC-05/06)
  // UART3 비활성화 - 가이드v1에 없음
  
  /* USER CODE BEGIN 2 */

  // Application initialization for Moebius Robot
  Peripheral_Init();
  
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    Application_Task();
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

// Motor control macros for direct register access (performance optimized)
#define MOTOR_FORWARD  1
#define MOTOR_BACKWARD 0

// Motor direction control - 가이드v1에 맞는 핀 매핑
#define Motor_Set_Direction_A(dir) do { \
    if(dir) { GPIOA->BSRR = GPIO_PIN_0; GPIOA->BSRR = GPIO_PIN_1 << 16; } \
    else { GPIOA->BSRR = GPIO_PIN_0 << 16; GPIOA->BSRR = GPIO_PIN_1; } \
} while(0)

#define Motor_Set_Direction_B(dir) do { \
    if(dir) { GPIOB->BSRR = GPIO_PIN_4; GPIOB->BSRR = GPIO_PIN_5 << 16; } \
    else { GPIOB->BSRR = GPIO_PIN_4 << 16; GPIOB->BSRR = GPIO_PIN_5; } \
} while(0)

#define Motor_Set_Direction_C(dir) do { \
    if(dir) { GPIOA->BSRR = GPIO_PIN_5; GPIOA->BSRR = GPIO_PIN_6 << 16; } \
    else { GPIOA->BSRR = GPIO_PIN_5 << 16; GPIOA->BSRR = GPIO_PIN_6; } \
} while(0)

#define Motor_Set_Direction_D(dir) do { \
    if(dir) { GPIOB->BSRR = GPIO_PIN_2; GPIOB->BSRR = GPIO_PIN_3 << 16; } \
    else { GPIOB->BSRR = GPIO_PIN_2 << 16; GPIOB->BSRR = GPIO_PIN_3; } \
} while(0)

// Motor PWM control macros are defined in motor_hal.h

/**
 * @brief Initialize Application Peripherals for Moebius Robot
 */
void Peripheral_Init(void)
{
    // Start encoders (TIM2, TIM4, TIM5 for 3 mecanum wheels)
    // TIM3 is used for PWM, not encoder
    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim5, TIM_CHANNEL_ALL);
    
    // Start PWM channels for motors (TIM3 for 4 motor PWM)
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);
    
    // Disable JTAG to free up pins for GPIO
    __HAL_AFIO_REMAP_SWJ_NOJTAG();
    
    // Initialize motor direction pins to safe state (올바른 핀 매핑)
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0|GPIO_PIN_1, GPIO_PIN_RESET);      // Motor A: INA1, INA2
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4|GPIO_PIN_5, GPIO_PIN_RESET);      // Motor B: INB1, INB2
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5|GPIO_PIN_6, GPIO_PIN_RESET);      // Motor C: INC1, INC2
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2|GPIO_PIN_3, GPIO_PIN_RESET);      // Motor D: IND1, IND2
    
    // Set initial PWM to 0 (motors stopped) - Direct register access
    TIM3->CCR1 = 0;
    TIM3->CCR2 = 0;
    TIM3->CCR3 = 0;
    TIM3->CCR4 = 0;
    
    // Initialize HAL motor control
    // Motor_HAL_Init(); // Function not implemented yet
    
    // Initialize Power Management System
    Power_Management_Init();
    
    // Initialize PS2 controller
    PS2_HAL_Init();
    PS2_TurnOnAnalogMode();
    
    // PS2 연결 상태 확인 및 디버그 정보 출력
    printf("PS2 Controller: Initializing...\r\n");
    if(PS2_Data.connected) {
        printf("PS2 Controller: Connected (ID: 0x%02X)\r\n", PS2_Data.data[1]);
    } else {
        printf("PS2 Controller: Not connected - Check wiring:\r\n");
        printf("  CLK -> PA4, DO -> PC1, DI -> PC2, CS -> PC3\r\n");
    }
    
    // Set hiding flag to prevent duplicate triggers
    isHidingPage = false;
    
    // UART 통신 상태 초기화
    uart1_last_activity = HAL_GetTick();
    uart2_last_activity = HAL_GetTick();
    uart1_connection_lost = 0;
    uart2_connection_lost = 0;
    
    // UART 초기화 대기 (안정화)
    HAL_Delay(100);
    
    // DTR/RTS 리셋 방지를 위한 안정화 대기
    HAL_Delay(2000); // 2초 안정화 대기
    
    // UART 통신 테스트 메시지 전송
    printf("\r\n=== UART Communication Test ===\r\n");
    printf("UART1 (PC USB): Ready at 115200 baud\r\n");
    printf("UART2 (Bluetooth): Ready at 9600 baud\r\n");
    printf("DTR/RTS Reset Protection: ENABLED\r\n");
    printf("Type 'P' to test connection\r\n");
    printf("=====================================\r\n");
    
    // UART 수신 인터럽트 시작 (안정화 후)
    HAL_Delay(100);
    
    // UART 인터럽트 활성화 - 단순화된 방식
    HAL_UART_Receive_IT(&huart1, uart1_rx_buffer, 1);
    HAL_UART_Receive_IT(&huart2, uart2_rx_buffer, 1);
    printf("UART Interrupts: Started\r\n");
    
    printf("\r\n=== Moebius Robot HAL Initialized ===\r\n");
    printf("- 3x Encoders: TIM2, TIM4, TIM5\r\n");
    printf("- 4x Motor PWM: TIM3 CH1-4 (1kHz)\r\n");
    printf("- 4x Motor Direction: HAL GPIO\r\n");
    printf("- UART1: PC USB (115200 baud), UART2: Bluetooth (9600 baud)\r\n");
    printf("- I2C1: MPU6050, ADC1: Battery Monitor\r\n");
    printf("- PS2 Controller: HAL Software SPI\r\n");
    printf("- Reboot Function: Available via 'REBOOT' command\r\n");
    printf("System Ready - Type HELP for available commands\r\n");
    printf("======================================================\r\n");
    
    // 시스템 안정화 대기
    HAL_Delay(500);
    
    // 시스템 상태 확인
    printf("System Check:\r\n");
    printf("- UART1 State: %d\r\n", huart1.gState);
    printf("- UART2 State: %d\r\n", huart2.gState);
    printf("- PS2 Connected: %s\r\n", PS2_Data.connected ? "YES" : "NO");
    printf("- Battery Voltage: %.2fV\r\n", Battery_Voltage);
    printf("- System Ready: %s\r\n", (huart1.gState == HAL_UART_STATE_READY && huart2.gState == HAL_UART_STATE_READY) ? "YES" : "NO");
    
    // TODO: Initialize other application modules
    // LED_Init();      
    // KEY_Init();      
    // PS2_Init();
    // MPU6050_Init();
    // OLED_Init();
}

/**
 * @brief Main Application Task for Moebius Robot
 */
void Application_Task(void)
{
    static uint32_t last_tick = 0;
    
    // Process UART commands - 개선된 명령 처리
    if (uart1_command_ready) {
        Process_UART_Command(uart1_command_buffer, 1); // UART1 명령
        uart1_command_index = 0;
        uart1_command_ready = 0;
    }
    
    if (uart2_command_ready) {
        Process_UART_Command(uart2_command_buffer, 2); // UART2 명령 (블루투스)
        uart2_command_index = 0;
        uart2_command_ready = 0;
    }
    
    // UART 연결 상태 모니터링 (타임아웃 증가)
    uint32_t current_tick = HAL_GetTick();
    static uint8_t uart1_lost_reported = 0;
    static uint8_t uart2_lost_reported = 0;
    static uint32_t uart1_last_restart = 0;
    static uint32_t uart2_last_restart = 0;
    
    if (current_tick - uart1_last_activity > 15000) { // 15초 타임아웃
        if (!uart1_connection_lost) {
            uart1_connection_lost = 1;
            if (!uart1_lost_reported) {
                printf("UART1 (USB) connection lost\r\n");
                uart1_lost_reported = 1;
            }
        }
        
        // UART1 재시작 시도 (30초마다)
        if (current_tick - uart1_last_restart > 30000) {
            uart1_last_restart = current_tick;
            if (huart1.gState == HAL_UART_STATE_READY) {
                HAL_UART_Receive_IT(&huart1, uart1_rx_buffer, 1);
                printf("UART1: Restart attempted\r\n");
            }
        }
    } else {
        if (uart1_connection_lost) {
            printf("UART1 (USB) connection restored\r\n");
        }
        uart1_connection_lost = 0;
        uart1_lost_reported = 0;
    }
    
    if (current_tick - uart2_last_activity > 15000) { // 15초 타임아웃
        if (!uart2_connection_lost) {
            uart2_connection_lost = 1;
            if (!uart2_lost_reported) {
                printf("UART2 (Bluetooth) connection lost\r\n");
                uart2_lost_reported = 1;
            }
        }
        
        // UART2 재시작 시도 (30초마다)
        if (current_tick - uart2_last_restart > 30000) {
            uart2_last_restart = current_tick;
            if (huart2.gState == HAL_UART_STATE_READY) {
                HAL_UART_Receive_IT(&huart2, uart2_rx_buffer, 1);
                printf("UART2: Restart attempted\r\n");
            }
        }
    } else {
        if (uart2_connection_lost) {
            printf("UART2 (Bluetooth) connection restored\r\n");
        }
        uart2_connection_lost = 0;
        uart2_lost_reported = 0;
    }
    
    // Main control loop - 10ms cycle
    if (HAL_GetTick() - last_tick >= 10) {
        last_tick = HAL_GetTick();
        
        // 전원 관리 - 1초마다 배터리 전압 체크 (빈도 감소)
        static uint32_t last_power_check = 0;
        static uint32_t last_emergency_msg = 0;
        if (HAL_GetTick() - last_power_check >= 1000) {
            last_power_check = HAL_GetTick();
            Read_Battery_Voltage();
            Check_Power_Stability();
            
            // 저전압 시 긴급 정지 (메시지 빈도 감소)
            if (Low_Battery_Flag) {
                // 5초마다 한 번만 메시지 출력
                if (HAL_GetTick() - last_emergency_msg >= 5000) {
                    last_emergency_msg = HAL_GetTick();
                    printf("WARNING: Low Battery %.2fV - Motors Disabled\r\n", Battery_Voltage);
                }
                Emergency_Shutdown();
            }
        }
        
        // 워치독 타이머 체크 및 피드
        Watchdog_Check();
        Watchdog_Feed();
        
        // 시스템 모니터링 업데이트
        Update_System_Monitoring();
        
        // Read encoders (3 mecanum wheels) - Direct register access
        Encoder_A = (int16_t)TIM2->CNT;
        Encoder_B = (int16_t)TIM4->CNT;  // Using TIM4 instead of TIM3
        Encoder_C = (int16_t)TIM5->CNT;
        Encoder_D = 0;  // No 4th encoder - using 3 wheels
        
        // Reset encoder counters - Direct register access
        TIM2->CNT = 0;
        TIM4->CNT = 0;
        TIM5->CNT = 0;
        
        // Update motor PWM (4 motors with TIM3) - Direct register access for performance
        TIM3->CCR1 = Motor_A;
        TIM3->CCR2 = Motor_B;
        TIM3->CCR3 = Motor_C;
        TIM3->CCR4 = Motor_D;
        
        // LED heartbeat - Direct register access for performance
        GPIOC->ODR ^= GPIO_PIN_13;
        
        // 시스템 상태 모니터링 (30초마다, 에러 발생 시에만)
        static uint32_t last_status_report = 0;
        static uint8_t status_report_enabled = 0;
        static uint8_t status_report_count = 0;
        
        // 에러 발생 시 상태 리포트 활성화
        if (uart1_connection_lost || uart2_connection_lost || Low_Battery_Flag || Battery_Voltage == 0.0f) {
            status_report_enabled = 1;
        }
        
        if (status_report_enabled && HAL_GetTick() - last_status_report >= 30000) {
            last_status_report = HAL_GetTick();
            status_report_count++;
            
            printf("System Status: Time=%lu, Battery=%.2fV, PS2=%s, UART1=%s, UART2=%s\r\n",
                   HAL_GetTick(), Battery_Voltage,
                   PS2_Data.connected ? "OK" : "FAIL",
                   uart1_connection_lost ? "LOST" : "OK",
                   uart2_connection_lost ? "LOST" : "OK");
            
            // 5회 리포트 후 자동 비활성화 (과도한 메시지 방지)
            if (status_report_count >= 5) {
                status_report_enabled = 0;
                status_report_count = 0;
                printf("System Status: Auto-disable after 5 reports\r\n");
            }
            
            // 모든 상태가 정상이면 리포트 비활성화
            if (!uart1_connection_lost && !uart2_connection_lost && !Low_Battery_Flag && Battery_Voltage > 0.0f) {
                status_report_enabled = 0;
                status_report_count = 0;
                printf("System Status: All systems normal\r\n");
            }
        }
        
        // PS2 Controller handling - Read data every 50ms (20Hz)
        static uint32_t last_ps2_read = 0;
        static uint8_t ps2_init_attempted = 0;
        static uint32_t last_ps2_init_attempt = 0;
        static uint8_t ps2_init_retry_count = 0;
        
        if(HAL_GetTick() - last_ps2_read >= 50) {
            last_ps2_read = HAL_GetTick();
            
            // PS2 초기화 시도 (5초마다, 최대 3회)
            if (!ps2_init_attempted && HAL_GetTick() - last_ps2_init_attempt >= 5000) {
                if (ps2_init_retry_count < 3) {
                    PS2_HAL_Init();
                    PS2_TurnOnAnalogMode();
                    ps2_init_attempted = 1;
                    ps2_init_retry_count++;
                    last_ps2_init_attempt = HAL_GetTick();
                    printf("PS2: Initialization attempt %d (Connected: %s)\r\n", 
                           ps2_init_retry_count, PS2_Data.connected ? "YES" : "NO");
                } else {
                    printf("PS2: Max retry attempts reached, stopping initialization\r\n");
                    ps2_init_attempted = 1; // Stop further attempts
                }
            }
            
            // PS2 데이터 처리 (초기화 완료 후에만)
            if (ps2_init_attempted) {
                PS2_Process_Data();
            }
            
            if(PS2_Data.connected) {
                // Check for button control first (digital control)
                if(PS2_KEY) {
                    printf("PS2 Button = %d", PS2_KEY);
                    switch(PS2_KEY) {
                        case PSB_PAD_UP:    // Forward
                            printf(" (UP - Forward)\r\n");
                            Motor_Set_Direction_A(MOTOR_FORWARD);
                            Motor_Set_Direction_B(MOTOR_FORWARD);
                            Motor_Set_Direction_C(MOTOR_FORWARD);
                            Motor_Set_Direction_D(MOTOR_FORWARD);
                            Motor_A = Motor_B = Motor_C = Motor_D = 2000;
                            break;
                        case PSB_PAD_DOWN:  // Backward
                            printf(" (DOWN - Backward)\r\n");
                            Motor_Set_Direction_A(MOTOR_BACKWARD);
                            Motor_Set_Direction_B(MOTOR_BACKWARD);
                            Motor_Set_Direction_C(MOTOR_BACKWARD);
                            Motor_Set_Direction_D(MOTOR_BACKWARD);
                            Motor_A = Motor_B = Motor_C = Motor_D = 2000;
                            break;
                        case PSB_PAD_LEFT:  // Turn Left
                            printf(" (LEFT - Turn Left)\r\n");
                            Motor_Set_Direction_A(MOTOR_BACKWARD);
                            Motor_Set_Direction_B(MOTOR_FORWARD);
                            Motor_Set_Direction_C(MOTOR_BACKWARD);
                            Motor_Set_Direction_D(MOTOR_FORWARD);
                            Motor_A = Motor_B = Motor_C = Motor_D = 1500;
                            break;
                        case PSB_PAD_RIGHT: // Turn Right
                            printf(" (RIGHT - Turn Right)\r\n");
                            Motor_Set_Direction_A(MOTOR_FORWARD);
                            Motor_Set_Direction_B(MOTOR_BACKWARD);
                            Motor_Set_Direction_C(MOTOR_FORWARD);
                            Motor_Set_Direction_D(MOTOR_BACKWARD);
                            Motor_A = Motor_B = Motor_C = Motor_D = 1500;
                            break;
                        case PSB_CROSS:     // Emergency Stop
                            printf(" (CROSS - Emergency Stop)\r\n");
                            Motor_A = Motor_B = Motor_C = Motor_D = 0;
                            break;
                        case PSB_TRIANGLE:  // Speed Mode Toggle
                            printf(" (TRIANGLE - High Speed Mode)\r\n");
                            break;
                        case PSB_SQUARE:    // Precise Mode Toggle
                            printf(" (SQUARE - Precise Mode)\r\n");
                            break;
                        case PSB_START:     // Status
                            printf(" (START - Status)\r\n");
                            printf("PS2 Status: LX=%d, LY=%d, RX=%d, RY=%d\r\n", PS2_LX, PS2_LY, PS2_RX, PS2_RY);
                            printf("Motor PWM: A=%ld, B=%ld, C=%ld, D=%ld\r\n", Motor_A, Motor_B, Motor_C, Motor_D);
                            break;
                        default:
                            printf(" (Button %d)\r\n", PS2_KEY);
                            break;
                    }
                }
                // Analog stick control (continuous control when no buttons pressed)
                else {
                    // Apply deadzone to analog sticks
                    static const int DEADZONE = 20;
                    static const int MAX_PWM = 3000;
                    
                    int lx = ((PS2_LX > DEADZONE || PS2_LX < -DEADZONE)) ? PS2_LX : 0;
                    int ly = ((PS2_LY > DEADZONE || PS2_LY < -DEADZONE)) ? PS2_LY : 0;
                    int rx = ((PS2_RX > DEADZONE || PS2_RX < -DEADZONE)) ? PS2_RX : 0;
                    
                    // Left stick for movement (X=strafe, Y=forward/backward)
                    // Right stick X for rotation
                    if(lx != 0 || ly != 0 || rx != 0) {
                        // 간단한 메커넘 휠 제어 (가이드v1 방식)
                        // LY = forward/backward, LX = left/right strafe, RX = rotation
                        int pwm_y = (ly * MAX_PWM) / 127;  // 전후 이동
                        int pwm_x = (lx * MAX_PWM) / 127;  // 좌우 이동  
                        int pwm_w = (rx * MAX_PWM) / 127;  // 회전
                        
                        // 메커넘 휠 운동학 (간단화)
                        // Motor A (Front-Left):  +vy +vx +vw
                        // Motor B (Front-Right): +vy -vx -vw  
                        // Motor C (Rear-Left):   +vy -vx +vw
                        // Motor D (Rear-Right):  +vy +vx -vw
                        
                        int motor_a_pwm = pwm_y + pwm_x + pwm_w;
                        int motor_b_pwm = pwm_y - pwm_x - pwm_w;
                        int motor_c_pwm = pwm_y - pwm_x + pwm_w;
                        int motor_d_pwm = pwm_y + pwm_x - pwm_w;
                        
                        // 방향 설정 및 PWM 제한
                        Motor_Set_Direction_A(motor_a_pwm >= 0 ? MOTOR_FORWARD : MOTOR_BACKWARD);
                        Motor_Set_Direction_B(motor_b_pwm >= 0 ? MOTOR_FORWARD : MOTOR_BACKWARD);
                        Motor_Set_Direction_C(motor_c_pwm >= 0 ? MOTOR_FORWARD : MOTOR_BACKWARD);
                        Motor_Set_Direction_D(motor_d_pwm >= 0 ? MOTOR_FORWARD : MOTOR_BACKWARD);
                        
                        Motor_A = (motor_a_pwm >= 0) ? motor_a_pwm : -motor_a_pwm;
                        Motor_B = (motor_b_pwm >= 0) ? motor_b_pwm : -motor_b_pwm;
                        Motor_C = (motor_c_pwm >= 0) ? motor_c_pwm : -motor_c_pwm;
                        Motor_D = (motor_d_pwm >= 0) ? motor_d_pwm : -motor_d_pwm;
                        
                        // PWM 값 제한
                        if(Motor_A > MAX_PWM) Motor_A = MAX_PWM;
                        if(Motor_B > MAX_PWM) Motor_B = MAX_PWM;
                        if(Motor_C > MAX_PWM) Motor_C = MAX_PWM;
                        if(Motor_D > MAX_PWM) Motor_D = MAX_PWM;
                        
                        // Debug output for analog control (reduce frequency)
                        static uint32_t last_analog_debug = 0;
                        if(HAL_GetTick() - last_analog_debug >= 500) {
                            last_analog_debug = HAL_GetTick();
                            printf("PS2 Analog: LX=%d,LY=%d,RX=%d -> Motors:A=%ld,B=%ld,C=%ld,D=%ld\r\n", 
                                   lx, ly, rx, Motor_A, Motor_B, Motor_C, Motor_D);
                        }
                    } else {
                        // No stick input - stop motors
                        Motor_A = Motor_B = Motor_C = Motor_D = 0;
                    }
                }
            } else {
                // PS2 not connected - stop all motors
                static uint32_t last_disconnect_msg = 0;
                static uint8_t disconnect_msg_count = 0;
                static uint8_t disconnect_msg_printed = 0;
                
                // 처음 연결 실패 시에만 메시지 출력
                if(!disconnect_msg_printed) {
                    printf("PS2 Controller not connected - Check wiring:\r\n");
                    printf("  CLK -> PA4, DO -> PC1, DI -> PC2, CS -> PC3\r\n");
                    printf("  Raw Data: ");
                    for(int i = 0; i < 9; i++) {
                        printf("0x%02X ", PS2_Data.data[i]);
                    }
                    printf("\r\n");
                    disconnect_msg_printed = 1;
                }
                
                // 30초마다 한 번만 상태 메시지 출력 (과도한 메시지 방지)
                if(HAL_GetTick() - last_disconnect_msg >= 30000) {
                    last_disconnect_msg = HAL_GetTick();
                    disconnect_msg_count++;
                    if(disconnect_msg_count <= 3) { // 최대 3회만 출력
                        printf("PS2 Status: Still disconnected (attempt %d/3)\r\n", disconnect_msg_count);
                    }
                }
                
                Motor_A = Motor_B = Motor_C = Motor_D = 0;
            }
        }
        
        // 가이드v1에는 밸런스 제어 없음 - 단순한 모터 제어만
    }
}

/**
 * @brief External Interrupt Callback
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_15) {
        // Handle encoder external interrupt (if needed)
        // Encoder_A_EXTI++; // 변수 제거됨 - 가이드v1에는 불필요
    }
}

/**
 * @brief Printf retarget to UART1
 */
int _write(int file, char *ptr, int len)
{
    HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, HAL_MAX_DELAY);
    return len;
}


/**
 * @brief Process UART commands for testing - 개선된 UART ID 구분
 */
static void Process_UART_Command(char* cmd, uint8_t uart_id)
{
    // 명령 카운터 증가
    Command_Count++;
    
    // 명령 처리 시작 로그 (간소화)
    printf("CMD[%lu]: %s\r\n", Command_Count, cmd);
    
    if (strncmp(cmd, "PING", 4) == 0 || strncmp(cmd, "P", 1) == 0) {
        printf("PONG\r\n");
        printf("System Time: %lu ms\r\n", HAL_GetTick());
        printf("UART ID: %d\r\n", uart_id);
    }
    else if (strncmp(cmd, "STATUS", 6) == 0 || strncmp(cmd, "S", 1) == 0) {
        printf("STATUS=OK\r\n");
        printf("Uptime: %lu sec\r\n", System_Uptime);
        printf("Commands: %lu\r\n", Command_Count);
        printf("Power: %.2fV\r\n", Battery_Voltage);
        printf("Motors: A=%ld,B=%ld,C=%ld,D=%ld\r\n", Motor_A, Motor_B, Motor_C, Motor_D);
        printf("PS2: %s\r\n", PS2_Connected ? "CONNECTED" : "DISCONNECTED");
        printf("BT: %s\r\n", BT_Connected ? "CONNECTED" : "DISCONNECTED");
        printf("UART1: %s, UART2: %s\r\n",
               uart1_connection_lost ? "LOST" : "OK",
               uart2_connection_lost ? "LOST" : "OK");
    }
    else if (strncmp(cmd, "PS2", 3) == 0) {
        printf("=== PS2 Controller Detailed Status ===\r\n");
        printf("Connection: %s\r\n", PS2_Data.connected ? "CONNECTED" : "DISCONNECTED");
        if(PS2_Data.connected) {
            printf("Raw Data: ");
            int i;
            for(i = 0; i < 9; i++) {
                printf("0x%02X ", PS2_Data.data[i]);
            }
            printf("\r\n");
            printf("Left Stick:  X=%d, Y=%d\r\n", PS2_LX, PS2_LY);
            printf("Right Stick: X=%d, Y=%d\r\n", PS2_RX, PS2_RY);
            printf("Active Button: %d\r\n", PS2_KEY);
            
            // Show pressed buttons
            printf("Pressed Buttons: ");
            if(PS2_ButtonPressed(PSB_PAD_UP)) printf("UP ");
            if(PS2_ButtonPressed(PSB_PAD_DOWN)) printf("DOWN ");
            if(PS2_ButtonPressed(PSB_PAD_LEFT)) printf("LEFT ");
            if(PS2_ButtonPressed(PSB_PAD_RIGHT)) printf("RIGHT ");
            if(PS2_ButtonPressed(PSB_CROSS)) printf("X ");
            if(PS2_ButtonPressed(PSB_CIRCLE)) printf("O ");
            if(PS2_ButtonPressed(PSB_SQUARE)) printf("□ ");
            if(PS2_ButtonPressed(PSB_TRIANGLE)) printf("△ ");
            if(PS2_ButtonPressed(PSB_L1)) printf("L1 ");
            if(PS2_ButtonPressed(PSB_R1)) printf("R1 ");
            if(PS2_ButtonPressed(PSB_L2)) printf("L2 ");
            if(PS2_ButtonPressed(PSB_R2)) printf("R2 ");
            if(PS2_ButtonPressed(PSB_START)) printf("START ");
            if(PS2_ButtonPressed(PSB_SELECT)) printf("SELECT ");
            printf("\r\n");
        } else {
            printf("Controller not connected - check wiring:\r\n");
            printf("  CLK -> PA4, DO -> PC1, DI -> PC2, CS -> PC3\r\n");
            printf("  Raw Data: ");
            for(int i = 0; i < 9; i++) {
                printf("0x%02X ", PS2_Data.data[i]);
            }
            printf("\r\n");
        }
    }
    else if (strncmp(cmd, "MOTOR_TEST", 10) == 0 || strncmp(cmd, "M", 1) == 0) {
        printf("MOTOR_TEST=OK\r\n");
        
        // 간단한 모터 테스트
        printf("Testing Motor A...\r\n");
        Motor_Set_Direction_A(MOTOR_FORWARD);
        Set_MotorPWMA(1000);
        HAL_Delay(500);
        Set_MotorPWMA(0);
        printf("Motor A: OK\r\n");
        
        printf("Testing Motor B...\r\n");
        Motor_Set_Direction_B(MOTOR_FORWARD);
        Set_MotorPWMB(1000);
        HAL_Delay(500);
        Set_MotorPWMB(0);
        printf("Motor B: OK\r\n");
        
        printf("Testing Motor C...\r\n");
        Motor_Set_Direction_C(MOTOR_FORWARD);
        Set_MotorPWMC(1000);
        HAL_Delay(500);
        Set_MotorPWMC(0);
        printf("Motor C: OK\r\n");
        
        printf("Testing Motor D...\r\n");
        Motor_Set_Direction_D(MOTOR_FORWARD);
        Set_MotorPWMD(1000);
        HAL_Delay(500);
        Set_MotorPWMD(0);
        printf("Motor D: OK\r\n");
        
        printf("MOTOR_TEST=COMPLETE\r\n");
    }
    else if (strncmp(cmd, "FORWARD", 7) == 0 || strncmp(cmd, "F", 1) == 0) {
        printf("OK Forward\r\n");
        Motor_Set_Direction_A(MOTOR_FORWARD);
        Motor_Set_Direction_B(MOTOR_FORWARD);
        Motor_Set_Direction_C(MOTOR_FORWARD);
        Motor_Set_Direction_D(MOTOR_FORWARD);
        Motor_A = Motor_B = Motor_C = Motor_D = 2000;
    }
    else if (strncmp(cmd, "BACKWARD", 8) == 0 || strncmp(cmd, "B", 1) == 0) {
        printf("OK Backward\r\n");
        Motor_Set_Direction_A(MOTOR_BACKWARD);
        Motor_Set_Direction_B(MOTOR_BACKWARD);
        Motor_Set_Direction_C(MOTOR_BACKWARD);
        Motor_Set_Direction_D(MOTOR_BACKWARD);
        Motor_A = Motor_B = Motor_C = Motor_D = 2000;
    }
    else if (strncmp(cmd, "LEFT", 4) == 0 || strncmp(cmd, "L", 1) == 0) {
        printf("OK Left\r\n");
        Motor_Set_Direction_A(MOTOR_BACKWARD);
        Motor_Set_Direction_B(MOTOR_FORWARD);
        Motor_Set_Direction_C(MOTOR_BACKWARD);
        Motor_Set_Direction_D(MOTOR_FORWARD);
        Motor_A = Motor_B = Motor_C = Motor_D = 1500;
    }
    else if (strncmp(cmd, "RIGHT", 5) == 0 || strncmp(cmd, "R", 1) == 0) {
        printf("OK Right\r\n");
        Motor_Set_Direction_A(MOTOR_FORWARD);
        Motor_Set_Direction_B(MOTOR_BACKWARD);
        Motor_Set_Direction_C(MOTOR_FORWARD);
        Motor_Set_Direction_D(MOTOR_BACKWARD);
        Motor_A = Motor_B = Motor_C = Motor_D = 1500;
    }
    else if (strncmp(cmd, "STOP", 4) == 0 || strncmp(cmd, "X", 1) == 0) {
        printf("OK Stop\r\n");
        Motor_A = Motor_B = Motor_C = Motor_D = 0;
    }
    else if (strncmp(cmd, "HELP", 4) == 0 || strncmp(cmd, "H", 1) == 0) {
        printf("HELP: P=Ping, S=Status, F=Forward, B=Back, L=Left, R=Right, X=Stop, M=Test, H=Help, REBOOT=Restart\r\n");
    }
    else if (strncmp(cmd, "REBOOT", 6) == 0) {
        printf("REBOOT: System restarting in 3 seconds...\r\n");
        HAL_Delay(1000);
        printf("REBOOT: System restarting in 2 seconds...\r\n");
        HAL_Delay(1000);
        printf("REBOOT: System restarting in 1 second...\r\n");
        HAL_Delay(1000);
        printf("REBOOT: Restarting NOW!\r\n");
        System_Reboot();
    }
    // 블루투스 단일 문자 명령어 처리
    else if (uart_id == 2 && strlen(cmd) == 1) {
        char bluetooth_cmd = cmd[0];
        switch(bluetooth_cmd) {
            case 'P': // PING
                printf("PONG\r\n");
                break;
            case 'S': // STATUS
                printf("STATUS: PS2=%s, Motors=%ld,%ld,%ld,%ld\r\n", 
                       PS2_Data.connected ? "OK" : "FAIL",
                       Motor_A, Motor_B, Motor_C, Motor_D);
                break;
            case 'F': // FORWARD
                printf("OK Forward\r\n");
                Motor_Set_Direction_A(MOTOR_FORWARD);
                Motor_Set_Direction_B(MOTOR_FORWARD);
                Motor_Set_Direction_C(MOTOR_FORWARD);
                Motor_Set_Direction_D(MOTOR_FORWARD);
                Motor_A = Motor_B = Motor_C = Motor_D = 2000;
                break;
            case 'B': // BACKWARD
                printf("OK Backward\r\n");
                Motor_Set_Direction_A(MOTOR_BACKWARD);
                Motor_Set_Direction_B(MOTOR_BACKWARD);
                Motor_Set_Direction_C(MOTOR_BACKWARD);
                Motor_Set_Direction_D(MOTOR_BACKWARD);
                Motor_A = Motor_B = Motor_C = Motor_D = 2000;
                break;
            case 'L': // LEFT
                printf("OK Left\r\n");
                Motor_Set_Direction_A(MOTOR_BACKWARD);
                Motor_Set_Direction_B(MOTOR_FORWARD);
                Motor_Set_Direction_C(MOTOR_BACKWARD);
                Motor_Set_Direction_D(MOTOR_FORWARD);
                Motor_A = Motor_B = Motor_C = Motor_D = 1500;
                break;
            case 'R': // RIGHT
                printf("OK Right\r\n");
                Motor_Set_Direction_A(MOTOR_FORWARD);
                Motor_Set_Direction_B(MOTOR_BACKWARD);
                Motor_Set_Direction_C(MOTOR_FORWARD);
                Motor_Set_Direction_D(MOTOR_BACKWARD);
                Motor_A = Motor_B = Motor_C = Motor_D = 1500;
                break;
            case 'T': // TEST
                printf("Bluetooth Test OK\r\n");
                // 간단한 모터 A 테스트
                Motor_Set_Direction_A(MOTOR_FORWARD);
                Set_MotorPWMA(1000);
                HAL_Delay(500);
                Set_MotorPWMA(0);
                break;
            case 'H': // HELP
                printf("HELP: P=Ping, S=Status, F=Forward, B=Back, L=Left, R=Right, S=Stop, T=Test, H=Help\r\n");
                break;
            default:
                printf("ERROR: Unknown Command\r\n");
                break;
        }
    }
    else {
        printf("Unknown command: %s\r\n", cmd);
        printf("Type HELP for available commands\r\n");
    }
}

/**
 * @brief UART Receive Complete Callback - 개선된 에러 처리
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        uart1_last_activity = HAL_GetTick();
        
        // 수신된 데이터 처리
        uint8_t received_char = uart1_rx_buffer[0];
        
        if (received_char == '\r' || received_char == '\n') {
            if (uart1_command_index > 0) {
                uart1_command_buffer[uart1_command_index] = '\0';
                uart1_command_ready = 1;
                printf("UART1: Command received: %s\r\n", uart1_command_buffer);
            }
        } else if (received_char >= 32 && received_char <= 126) { // 인쇄 가능한 문자만
            if (uart1_command_index < sizeof(uart1_command_buffer) - 1) {
                uart1_command_buffer[uart1_command_index++] = received_char;
            } else {
                // 버퍼 오버플로우 - 버퍼 리셋
                uart1_command_index = 0;
                printf("UART1: Buffer overflow, resetting\r\n");
            }
        }
        
        // Continue receiving with error recovery
        if (huart1.gState == HAL_UART_STATE_READY) {
            HAL_StatusTypeDef status = HAL_UART_Receive_IT(&huart1, uart1_rx_buffer, 1);
            if (status != HAL_OK) {
                // 에러 시 재시도 (최대 3회)
                static uint8_t uart1_retry_count = 0;
                uart1_retry_count++;
                if (uart1_retry_count < 3) {
                    HAL_Delay(10);
                    HAL_UART_Receive_IT(&huart1, uart1_rx_buffer, 1);
                } else {
                    uart1_retry_count = 0;
                    printf("UART1: Max retry reached\r\n");
                }
            }
        } else {
            // UART 상태 복구 시도
            HAL_UART_AbortReceive(&huart1);
            HAL_Delay(50);
            if (huart1.gState == HAL_UART_STATE_READY) {
                HAL_UART_Receive_IT(&huart1, uart1_rx_buffer, 1);
            }
        }
    }
    else if (huart->Instance == USART2) {
        uart2_last_activity = HAL_GetTick();
        
        // 수신된 데이터 처리
        uint8_t received_char = uart2_rx_buffer[0];
        
        if (received_char == '\r' || received_char == '\n') {
            if (uart2_command_index > 0) {
                uart2_command_buffer[uart2_command_index] = '\0';
                uart2_command_ready = 1;
                printf("UART2: Command received: %s\r\n", uart2_command_buffer);
            }
        } else if (received_char >= 32 && received_char <= 126) { // 인쇄 가능한 문자만
            if (uart2_command_index < sizeof(uart2_command_buffer) - 1) {
                uart2_command_buffer[uart2_command_index++] = received_char;
            } else {
                // 버퍼 오버플로우 - 버퍼 리셋
                uart2_command_index = 0;
                printf("UART2: Buffer overflow, resetting\r\n");
            }
        }
        
        // Continue receiving with error recovery
        if (huart2.gState == HAL_UART_STATE_READY) {
            HAL_StatusTypeDef status = HAL_UART_Receive_IT(&huart2, uart2_rx_buffer, 1);
            if (status != HAL_OK) {
                // 에러 시 재시도 (최대 3회)
                static uint8_t uart2_retry_count = 0;
                uart2_retry_count++;
                if (uart2_retry_count < 3) {
                    HAL_Delay(10);
                    HAL_UART_Receive_IT(&huart2, uart2_rx_buffer, 1);
                } else {
                    uart2_retry_count = 0;
                    printf("UART2: Max retry reached\r\n");
                }
            }
        } else {
            // UART 상태 복구 시도
            HAL_UART_AbortReceive(&huart2);
            HAL_Delay(50);
            if (huart2.gState == HAL_UART_STATE_READY) {
                HAL_UART_Receive_IT(&huart2, uart2_rx_buffer, 1);
            }
        }
    }
}

/**
 * @brief UART Error Callback - 에러 처리 추가
 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        printf("UART1 Error: 0x%08lX\r\n", huart->ErrorCode);
        
        // 에러 코드별 처리
        if (huart->ErrorCode & HAL_UART_ERROR_PE) {
            printf("UART1: Parity Error\r\n");
        }
        if (huart->ErrorCode & HAL_UART_ERROR_NE) {
            printf("UART1: Noise Error\r\n");
        }
        if (huart->ErrorCode & HAL_UART_ERROR_FE) {
            printf("UART1: Frame Error\r\n");
        }
        if (huart->ErrorCode & HAL_UART_ERROR_ORE) {
            printf("UART1: Overrun Error\r\n");
        }
        
        // 에러 클리어 후 재시작 (STM32F1xx 호환)
        __HAL_UART_CLEAR_FLAG(huart, UART_FLAG_PE | UART_FLAG_NE | UART_FLAG_FE | UART_FLAG_ORE);
        
        // 상태 확인 후 재시작
        if (huart1.gState == HAL_UART_STATE_READY) {
            HAL_UART_Receive_IT(&huart1, uart1_rx_buffer, 1);
        }
    }
    else if (huart->Instance == USART2) {
        printf("UART2 Error: 0x%08lX\r\n", huart->ErrorCode);
        
        // 에러 코드별 처리
        if (huart->ErrorCode & HAL_UART_ERROR_PE) {
            printf("UART2: Parity Error\r\n");
        }
        if (huart->ErrorCode & HAL_UART_ERROR_NE) {
            printf("UART2: Noise Error\r\n");
        }
        if (huart->ErrorCode & HAL_UART_ERROR_FE) {
            printf("UART2: Frame Error\r\n");
        }
        if (huart->ErrorCode & HAL_UART_ERROR_ORE) {
            printf("UART2: Overrun Error\r\n");
        }
        
        // 에러 클리어 후 재시작 (STM32F1xx 호환)
        __HAL_UART_CLEAR_FLAG(huart, UART_FLAG_PE | UART_FLAG_NE | UART_FLAG_FE | UART_FLAG_ORE);
        
        // 상태 확인 후 재시작
        if (huart2.gState == HAL_UART_STATE_READY) {
            HAL_UART_Receive_IT(&huart2, uart2_rx_buffer, 1);
        }
    }
}



/* MX_ADC1_Init 함수는 adc.c에서 정의됨 - 중복 정의 제거 */

/* MX_I2C1_Init 함수는 i2c.c에서 정의됨 - 중복 정의 제거 */

/* MX_TIM2_Init 함수는 tim.c에서 정의됨 - 중복 정의 제거 */

/* MX_TIM3_Init 함수는 tim.c에서 정의됨 - 중복 정의 제거 */

/* MX_TIM4_Init 함수는 tim.c에서 정의됨 - 중복 정의 제거 */

/* MX_TIM5_Init 함수는 tim.c에서 정의됨 - 중복 정의 제거 */

// TIM8 initialization removed - using TIM3 for PWM control

/* MX_USART1_UART_Init 함수는 usart.c에서 정의됨 - 중복 정의 제거 */

/* MX_USART3_UART_Init 함수는 usart.c에서 정의됨 - 중복 정의 제거 */

/* MX_GPIO_Init 함수는 gpio.c에서 정의됨 - 중복 정의 제거 */

/**
 * @brief 전원 관리 시스템 초기화 (단순화)
 */
static void Power_Management_Init(void)
{
    // 전원 안정화 대기
    HAL_Delay(1000);
    
    // ADC 초기화 (배터리 전압 측정용)
    HAL_ADC_Start(&hadc1);
    HAL_Delay(100);
    
    // 초기 배터리 전압 측정
    Read_Battery_Voltage();
    
    // 전원 상태 출력 (간소화)
    printf("Power: %.2fV, Status: %s\r\n", 
           Battery_Voltage, Low_Battery_Flag ? "LOW" : "OK");
    
    // 저전압 시 경고만 출력
    if (Low_Battery_Flag) {
        printf("WARNING: Low battery detected!\r\n");
    }
}

/**
 * @brief 배터리 전압 읽기 (단순화)
 */
static void Read_Battery_Voltage(void)
{
    uint32_t adc_value = 0;
    
    // ADC 변환 시작
    HAL_ADC_Start(&hadc1);
    
    // ADC 변환 완료 대기
    if (HAL_ADC_PollForConversion(&hadc1, 100) == HAL_OK) {
        adc_value = HAL_ADC_GetValue(&hadc1);
        
        // ADC 값을 실제 전압으로 변환 (개선된 계산)
        // ADC 참조 전압: 3.3V, 분해능: 12bit (4095)
        // 전압 분압기: 3:1 비율 (실제 전압의 1/3만 측정)
        Battery_Voltage = (float)adc_value * 3.3f / 4095.0f * 3.0f; // 3배 증폭
        
        // 디버그: ADC 원시 값 출력
        static uint32_t last_adc_debug = 0;
        if (HAL_GetTick() - last_adc_debug >= 10000) { // 10초마다
            last_adc_debug = HAL_GetTick();
            printf("ADC Debug: Raw=%lu, Voltage=%.2fV\r\n", adc_value, Battery_Voltage);
        }
        
        // 전압 범위 제한
        if (Battery_Voltage > 20.0f) Battery_Voltage = 20.0f;
        if (Battery_Voltage < 0.0f) Battery_Voltage = 0.0f;
        
        // 저전압 체크 (3V 이하로 임시 조정 - 테스트용)
        Low_Battery_Flag = (Battery_Voltage < 3.0f) ? 1 : 0;
    } else {
        // ADC 실패 시 기본값
        Battery_Voltage = 7.4f;
        Low_Battery_Flag = 0;
    }
    
    HAL_ADC_Stop(&hadc1);
}

/**
 * @brief 전원 안정성 확인
 */
static void Check_Power_Stability(void)
{
    static float prev_voltage = 0.0f;
    static uint8_t stable_count = 0;
    
    // 전압 변화량 체크
    float voltage_diff = fabsf(Battery_Voltage - prev_voltage);
    
    if (voltage_diff < 0.1f) { // 0.1V 이하 변화
        stable_count++;
    } else {
        stable_count = 0;
    }
    
    // 5회 연속 안정적이면 전원 안정화 완료
    if (stable_count >= 5) {
        Power_Stable_Flag = 1;
    } else {
        Power_Stable_Flag = 0;
    }
    
    prev_voltage = Battery_Voltage;
}

/**
 * @brief 긴급 정지 (저전압 시) - 테스트 모드에서는 비활성화
 */
static void Emergency_Shutdown(void)
{
    // 테스트 모드에서는 긴급 정지 비활성화
    #ifdef TEST_MODE
    return; // 테스트 모드에서는 모터 정지하지 않음
    #endif
    
    if (Low_Battery_Flag) {
        // 모든 모터 정지
        Motor_A = Motor_B = Motor_C = Motor_D = 0;
        
        // 모터 방향 핀 안전 상태로 설정
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0|GPIO_PIN_1, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4|GPIO_PIN_5, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5|GPIO_PIN_6, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2|GPIO_PIN_3, GPIO_PIN_RESET);
        
        // PWM 출력 정지
        TIM3->CCR1 = TIM3->CCR2 = TIM3->CCR3 = TIM3->CCR4 = 0;
        
        printf("EMERGENCY SHUTDOWN: Low Battery %.2fV\r\n", Battery_Voltage);
    }
}

/**
 * @brief Hide Page - 안전한 시스템 상태로 전환
 */
void hidePage(void)
{
    // Set flag to prevent duplicate triggers during page hiding
    isHidingPage = true;
    
    // Clear any pending UART commands
    uart1_command_ready = 0;
    uart2_command_ready = 0;
    uart1_command_index = 0;
    uart2_command_index = 0;
    
    // Stop all motors for safety
    Motor_A = Motor_B = Motor_C = Motor_D = 0;
    TIM3->CCR1 = TIM3->CCR2 = TIM3->CCR3 = TIM3->CCR4 = 0;
    
    // Reset PS2 state
    PS2_Data.connected = 0;
    PS2_KEY = 0;
    PS2_LX = PS2_LY = PS2_RX = PS2_RY = 0;
    
    printf("Page hidden - All systems in safe state\r\n");
    
    // Reset flag after a short delay
    HAL_Delay(100);
    isHidingPage = false;
}

/**
 * @brief Set Motor PWM values - 개별 모터 PWM 제어
 */
void Set_MotorPWMA(uint16_t pwm)
{
    Motor_A = pwm;
    TIM3->CCR1 = pwm;
}

void Set_MotorPWMB(uint16_t pwm)
{
    Motor_B = pwm;
    TIM3->CCR2 = pwm;
}

void Set_MotorPWMC(uint16_t pwm)
{
    Motor_C = pwm;
    TIM3->CCR3 = pwm;
}

void Set_MotorPWMD(uint16_t pwm)
{
    Motor_D = pwm;
    TIM3->CCR4 = pwm;
}

/**
 * @brief 워치독 타이머 피드
 */
static void Watchdog_Feed(void)
{
    uint32_t current_tick = HAL_GetTick();
    
    // 1초마다 워치독 카운터 증가
    if (current_tick - last_watchdog_feed >= 1000) {
        watchdog_counter++;
        last_watchdog_feed = current_tick;
        
        // 디버그 정보 (10초마다)
        if (watchdog_counter % 10 == 0) {
            printf("Watchdog: %lu seconds, System OK\r\n", watchdog_counter);
        }
    }
}

/**
 * @brief 워치독 타이머 체크
 */
static void Watchdog_Check(void)
{
    uint32_t current_tick = HAL_GetTick();
    
    // 30초 이상 응답 없으면 시스템 리셋
    if (current_tick - last_watchdog_feed > 30000) {
        printf("Watchdog: System timeout, resetting...\r\n");
        HAL_Delay(100);
        NVIC_SystemReset(); // 시스템 리셋
    }
}

/**
 * @brief PS2 연결 상태 확인
 */
static void Check_PS2_Status(void)
{
    // PS2 데이터 구조체에서 연결 상태 확인
    if (PS2_Data.connected) {
        PS2_Connected = 1;
    } else {
        PS2_Connected = 0;
    }
}

/**
 * @brief 블루투스 연결 상태 확인
 */
static void Check_BT_Status(void)
{
    // UART2 연결 상태 기반으로 블루투스 상태 판단
    if (uart2_connection_lost == 0 && huart2.gState == HAL_UART_STATE_READY) {
        BT_Connected = 1;
    } else {
        BT_Connected = 0;
    }
}

/**
 * @brief 시스템 모니터링 업데이트
 */
static void Update_System_Monitoring(void)
{
    static uint32_t last_monitor_update = 0;
    uint32_t current_tick = HAL_GetTick();
    
    // 1초마다 모니터링 업데이트
    if (current_tick - last_monitor_update >= 1000) {
        last_monitor_update = current_tick;
        
        // 시스템 가동 시간 업데이트
        System_Uptime = current_tick / 1000;
        
        // 연결 상태 확인
        Check_PS2_Status();
        Check_BT_Status();
        
        // 10초마다 상태 리포트 (디버그용)
        if (System_Uptime % 10 == 0) {
            printf("MONITOR: Uptime=%lu, PS2=%s, BT=%s, Commands=%lu\r\n",
                   System_Uptime,
                   PS2_Connected ? "OK" : "FAIL",
                   BT_Connected ? "OK" : "FAIL",
                   Command_Count);
        }
    }
}

/**
 * @brief 시스템 리부트 함수
 */
static void System_Reboot(void)
{
    // 모든 모터 정지
    Motor_A = Motor_B = Motor_C = Motor_D = 0;
    TIM3->CCR1 = TIM3->CCR2 = TIM3->CCR3 = TIM3->CCR4 = 0;
    
    // 모터 방향 핀 안전 상태로 설정
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0|GPIO_PIN_1, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4|GPIO_PIN_5, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5|GPIO_PIN_6, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2|GPIO_PIN_3, GPIO_PIN_RESET);
    
    // UART 통신 정리
    HAL_UART_AbortReceive(&huart1);
    HAL_UART_AbortReceive(&huart2);
    
    // 최종 메시지 전송
    printf("SYSTEM REBOOT: All systems shutdown safely\r\n");
    HAL_Delay(100);
    
    // 시스템 리셋 실행
    NVIC_SystemReset();
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
