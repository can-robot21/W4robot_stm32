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
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

// Global variables from original Moebius.c
u8 Flag_Left, Flag_Right, Flag_Direction = 0;        //遥控手柄相关变量
u8 Flag_Stop = 1, Flag_Show = 0;                     //停止标志位， 显示标志位 默认停止 显示开
int Encoder_A, Encoder_B, Encoder_C, Encoder_D;        //编码器的脉冲计数
long int Position_A, Position_B, Position_C, Position_D, Rate_A, Rate_B, Rate_C, Rate_D; //PID控制相关变量
int Encoder_A_EXTI;                                    //通过外部中断读取的编码器数据                       
long int Motor_A, Motor_B, Motor_C, Motor_D;        //电机PWM变量
long int Target_A = 6, Target_B = 6, Target_C = 6, Target_D = 6;    //电机目标数值
int Voltage;                                        //电池电压采集相关变量
float Show_Data_Mb;                                    //全局显示变量，用于显示需要查看的数据                         
u8 delay_50, delay_flag;                            //延时相关变量
u8 Run_Flag = 0;                                      //遥控手柄相关变量，运行状态标志位
u8 rxbuf[8], Urxbuf[8], CAN_ON_Flag = 0, Usart_ON_Flag = 0, PS2_ON_Flag = 0, Usart_Flag, PID_Send, Flash_Send;  //CAN和串口控制相关变量
u8 txbuf[8], txbuf2[8], Turn_Flag;                    //CAN发送相关变量
float Pitch, Roll, Yaw, Move_X, Move_Y, Move_Z;        //欧拉角度和XYZ轴目标速度
u16 PID_Parameter[10], Flash_Parameter[10];            //Flash存储数组
float    Position_KP = 6, Position_KI = 0, Position_KD = 3;    //位置控制PID参数
float Velocity_KP = 10, Velocity_KI = 10;            //速度控制PID参数
int RC_Velocity = 30, RC_Position = 1000;            //遥控手柄的速度和位置数值
int PS2_LX, PS2_LY, PS2_RX, PS2_RY, PS2_KEY;
int Gryo_Z;

// UART command buffer and variables
static uint8_t uart_rx_buffer[1];
static char command_buffer[64];
static uint8_t command_index = 0;
static uint8_t command_ready = 0;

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
static void Process_UART_Command(char* cmd);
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
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_USART3_UART_Init();
  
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

// Motor direction control - Direct GPIO register access
#define Motor_Set_Direction_A(dir) do { \
    if(dir) GPIOA->BSRR = GPIO_PIN_0; else GPIOA->BSRR = GPIO_PIN_0 << 16; \
} while(0)

#define Motor_Set_Direction_B(dir) do { \
    if(dir) GPIOB->BSRR = GPIO_PIN_0; else GPIOB->BSRR = GPIO_PIN_0 << 16; \
} while(0)

#define Motor_Set_Direction_C(dir) do { \
    if(dir) GPIOB->BSRR = GPIO_PIN_4; else GPIOB->BSRR = GPIO_PIN_4 << 16; \
} while(0)

#define Motor_Set_Direction_D(dir) do { \
    if(dir) GPIOC->BSRR = GPIO_PIN_4; else GPIOC->BSRR = GPIO_PIN_4 << 16; \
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
    
    // Initialize motor direction pins to safe state
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0|GPIO_PIN_1, GPIO_PIN_RESET);      // INA1, INA2
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_4|GPIO_PIN_5, GPIO_PIN_RESET); // INB1, INB2, INC1, INC2
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_12, GPIO_PIN_RESET); // IND1, IND2, INC2
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);                   // INB2
    
    // Set initial PWM to 0 (motors stopped) - Direct register access
    TIM3->CCR1 = 0;
    TIM3->CCR2 = 0;
    TIM3->CCR3 = 0;
    TIM3->CCR4 = 0;
    
    // Initialize HAL motor control
    // Motor_HAL_Init(); // Function not implemented yet
    
    // Initialize PS2 controller
    PS2_HAL_Init();
    PS2_TurnOnAnalogMode();
    
    // Start UART receive interrupt
    HAL_UART_Receive_IT(&huart1, uart_rx_buffer, 1);
    
    printf("\r\n=== Moebius Robot HAL Initialized ===\r\n");
    printf("- 3x Encoders: TIM2, TIM4, TIM5\r\n");
    printf("- 4x Motor PWM: TIM3 CH1-4 (1kHz)\r\n");
    printf("- 4x Motor Direction: HAL GPIO\r\n");
    printf("- UART1: Debug (9600 baud), UART3: Bluetooth\r\n");
    printf("- I2C1: MPU6050, ADC1: Battery Monitor\r\n");
    printf("- PS2 Controller: HAL Software SPI\r\n");
    printf("Type HELP for available commands\r\n");
    printf("PS2 Controls:\r\n");
    printf("  Digital: UP/DOWN=Forward/Back, LEFT/RIGHT=Turn, X=Stop\r\n");
    printf("  Analog: Left Stick=Move+Strafe, Right Stick X=Rotate\r\n");
    printf("  Debug: START=Status, PS2 command=Detailed status\r\n");
    printf("======================================================\r\n");
    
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
    
    // Process UART commands
    if (command_ready) {
        Process_UART_Command(command_buffer);
        command_index = 0;
        command_ready = 0;
    }
    
    // Main control loop - 10ms cycle
    if (HAL_GetTick() - last_tick >= 10) {
        last_tick = HAL_GetTick();
        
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
        
        // PS2 Controller handling - Read data every 50ms (20Hz)
        static uint32_t last_ps2_read = 0;
        if(HAL_GetTick() - last_ps2_read >= 50) {
            last_ps2_read = HAL_GetTick();
            PS2_Process_Data();
            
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
                    static const float SPEED_SCALE = 0.8f;  // Speed scaling factor
                    
                    int lx = ((PS2_LX > DEADZONE || PS2_LX < -DEADZONE)) ? PS2_LX : 0;
                    int ly = ((PS2_LY > DEADZONE || PS2_LY < -DEADZONE)) ? PS2_LY : 0;
                    int rx = ((PS2_RX > DEADZONE || PS2_RX < -DEADZONE)) ? PS2_RX : 0;
                    
                    // Left stick for movement (X=strafe, Y=forward/backward)
                    // Right stick X for rotation
                    if(lx != 0 || ly != 0 || rx != 0) {
                        // Mecanum wheel kinematics
                        // LY = forward/backward, LX = left/right strafe, RX = rotation
                        float vx = (float)lx / 127.0f;  // Strafe velocity (-1 to 1)
                        float vy = -(float)ly / 127.0f; // Forward velocity (-1 to 1) - inverted
                        float vw = (float)rx / 127.0f;  // Rotation velocity (-1 to 1)
                        
                        // Mecanum wheel motor calculations
                        // Motor A (Front-Left):  +vy +vx +vw
                        // Motor B (Front-Right): +vy -vx -vw  
                        // Motor C (Rear-Left):   +vy -vx +vw
                        // Motor D (Rear-Right):  +vy +vx -vw
                        
                        float motor_a_speed = (vy + vx + vw) * SPEED_SCALE;
                        float motor_b_speed = (vy - vx - vw) * SPEED_SCALE;
                        float motor_c_speed = (vy - vx + vw) * SPEED_SCALE;
                        float motor_d_speed = (vy + vx - vw) * SPEED_SCALE;
                        
                        // Apply motor directions and PWM values
                        Motor_Set_Direction_A(motor_a_speed >= 0 ? MOTOR_FORWARD : MOTOR_BACKWARD);
                        Motor_Set_Direction_B(motor_b_speed >= 0 ? MOTOR_FORWARD : MOTOR_BACKWARD);
                        Motor_Set_Direction_C(motor_c_speed >= 0 ? MOTOR_FORWARD : MOTOR_BACKWARD);
                        Motor_Set_Direction_D(motor_d_speed >= 0 ? MOTOR_FORWARD : MOTOR_BACKWARD);
                        
                        Motor_A = (long int)(fabsf(motor_a_speed) * MAX_PWM);
                        Motor_B = (long int)(fabsf(motor_b_speed) * MAX_PWM);
                        Motor_C = (long int)(fabsf(motor_c_speed) * MAX_PWM);
                        Motor_D = (long int)(fabsf(motor_d_speed) * MAX_PWM);
                        
                        // Limit PWM values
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
                if(HAL_GetTick() - last_disconnect_msg >= 2000) {
                    last_disconnect_msg = HAL_GetTick();
                    printf("PS2 Controller not connected\r\n");
                }
                Motor_A = Motor_B = Motor_C = Motor_D = 0;
            }
        }
        
        // TODO: Add balance control algorithms here
        // Balance_Control();
        // Remote_Control();
    }
}

/**
 * @brief External Interrupt Callback
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_15) {
        // Handle encoder external interrupt
        Encoder_A_EXTI++;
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
 * @brief Process UART commands for testing
 */
static void Process_UART_Command(char* cmd)
{
    if (strncmp(cmd, "PING", 4) == 0) {
        printf("PONG - Moebius Robot Ready\r\n");
    }
    else if (strncmp(cmd, "STATUS", 6) == 0) {
        printf("=== Moebius Robot Status ===\r\n");
        printf("Encoders: A=%d, B=%d, C=%d, D=%d\r\n", 
               Encoder_A, Encoder_B, Encoder_C, Encoder_D);
        printf("Motors: A=%ld, B=%ld, C=%ld, D=%ld\r\n", 
               Motor_A, Motor_B, Motor_C, Motor_D);
        printf("PS2 Controller: %s\r\n", 
               PS2_Data.connected ? "Connected" : "Disconnected");
        if(PS2_Data.connected) {
            printf("PS2 Analog: LX=%d, LY=%d, RX=%d, RY=%d\r\n", 
                   PS2_LX, PS2_LY, PS2_RX, PS2_RY);
            printf("PS2 Button: %d\r\n", PS2_KEY);
        }
        printf("System: Ready\r\n");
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
        }
    }
    else if (strncmp(cmd, "MOTOR_TEST", 10) == 0) {
        printf("Testing Motors...\r\n");
        
        // Test Motor A
        printf("Motor A Forward\r\n");
        Motor_Set_Direction_A(MOTOR_FORWARD);
        Set_MotorPWMA(1000);
        HAL_Delay(1000);
        Set_MotorPWMA(0);
        
        // Test Motor B  
        printf("Motor B Forward\r\n");
        Motor_Set_Direction_B(MOTOR_FORWARD);
        Set_MotorPWMB(1000);
        HAL_Delay(1000);
        Set_MotorPWMB(0);
        
        // Test Motor C
        printf("Motor C Forward\r\n");
        Motor_Set_Direction_C(MOTOR_FORWARD);
        Set_MotorPWMC(1000);
        HAL_Delay(1000);
        Set_MotorPWMC(0);
        
        // Test Motor D
        printf("Motor D Forward\r\n");
        Motor_Set_Direction_D(MOTOR_FORWARD);
        Set_MotorPWMD(1000);
        HAL_Delay(1000);
        Set_MotorPWMD(0);
        
        printf("Motor Test Complete\r\n");
    }
    else if (strncmp(cmd, "FORWARD", 7) == 0) {
        printf("Moving Forward\r\n");
        Motor_Set_Direction_A(MOTOR_FORWARD);
        Motor_Set_Direction_B(MOTOR_FORWARD);
        Motor_Set_Direction_C(MOTOR_FORWARD);
        Motor_Set_Direction_D(MOTOR_FORWARD);
        Motor_A = Motor_B = Motor_C = Motor_D = 2000;
    }
    else if (strncmp(cmd, "BACKWARD", 8) == 0) {
        printf("Moving Backward\r\n");
        Motor_Set_Direction_A(MOTOR_BACKWARD);
        Motor_Set_Direction_B(MOTOR_BACKWARD);
        Motor_Set_Direction_C(MOTOR_BACKWARD);
        Motor_Set_Direction_D(MOTOR_BACKWARD);
        Motor_A = Motor_B = Motor_C = Motor_D = 2000;
    }
    else if (strncmp(cmd, "LEFT", 4) == 0) {
        printf("Turning Left\r\n");
        Motor_Set_Direction_A(MOTOR_BACKWARD);
        Motor_Set_Direction_B(MOTOR_FORWARD);
        Motor_Set_Direction_C(MOTOR_BACKWARD);
        Motor_Set_Direction_D(MOTOR_FORWARD);
        Motor_A = Motor_B = Motor_C = Motor_D = 1500;
    }
    else if (strncmp(cmd, "RIGHT", 5) == 0) {
        printf("Turning Right\r\n");
        Motor_Set_Direction_A(MOTOR_FORWARD);
        Motor_Set_Direction_B(MOTOR_BACKWARD);
        Motor_Set_Direction_C(MOTOR_FORWARD);
        Motor_Set_Direction_D(MOTOR_BACKWARD);
        Motor_A = Motor_B = Motor_C = Motor_D = 1500;
    }
    else if (strncmp(cmd, "STOP", 4) == 0) {
        printf("Stopping All Motors\r\n");
        Motor_A = Motor_B = Motor_C = Motor_D = 0;
    }
    else if (strncmp(cmd, "HELP", 4) == 0) {
        printf("=== Available Commands ===\r\n");
        printf("PING       - Test connection\r\n");
        printf("STATUS     - Show system status\r\n");
        printf("MOTOR_TEST - Test all motors\r\n");
        printf("FORWARD    - Move forward\r\n");
        printf("BACKWARD   - Move backward\r\n");
        printf("LEFT       - Turn left\r\n");
        printf("RIGHT      - Turn right\r\n");
        printf("STOP       - Stop all motors\r\n");
        printf("HELP       - Show this help\r\n");
    }
    else {
        printf("Unknown command: %s\r\n", cmd);
        printf("Type HELP for available commands\r\n");
    }
}

/**
 * @brief UART Receive Complete Callback
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        if (uart_rx_buffer[0] == '\r' || uart_rx_buffer[0] == '\n') {
            if (command_index > 0) {
                command_buffer[command_index] = '\0';
                command_ready = 1;
            }
        } else if (command_index < sizeof(command_buffer) - 1) {
            command_buffer[command_index++] = uart_rx_buffer[0];
        }
        
        // Continue receiving
        HAL_UART_Receive_IT(&huart1, uart_rx_buffer, 1);
    }
}



/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
void MX_ADC1_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
// I2C handle definition
I2C_HandleTypeDef hi2c1;

void MX_I2C1_Init(void)
{
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM2 Initialization Function - Encoder A
  * @param None
  * @retval None
  */
void MX_TIM2_Init(void)
{
  TIM_Encoder_InitTypeDef sConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 0;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 65535;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  sConfig.EncoderMode = TIM_ENCODERMODE_TI12;
  sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC1Filter = 0;
  sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC2Filter = 0;
  if (HAL_TIM_Encoder_Init(&htim2, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM3 Initialization Function - Encoder B
  * @param None
  * @retval None
  */
void MX_TIM3_Init(void)
{
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  // TIM3 configured for PWM (not encoder) - 1kHz PWM frequency
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 71;  // 72MHz / (71+1) = 1MHz
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 999;    // 1MHz / 1000 = 1kHz PWM
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM4 Initialization Function - Encoder C
  * @param None
  * @retval None
  */
void MX_TIM4_Init(void)
{
  TIM_Encoder_InitTypeDef sConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 0;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 65535;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  sConfig.EncoderMode = TIM_ENCODERMODE_TI12;
  sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC1Filter = 0;
  sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC2Filter = 0;
  if (HAL_TIM_Encoder_Init(&htim4, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM5 Initialization Function - Encoder D
  * @param None
  * @retval None
  */
void MX_TIM5_Init(void)
{
  TIM_Encoder_InitTypeDef sConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  htim5.Instance = TIM5;
  htim5.Init.Prescaler = 0;
  htim5.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim5.Init.Period = 65535;
  htim5.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim5.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  sConfig.EncoderMode = TIM_ENCODERMODE_TI12;
  sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC1Filter = 0;
  sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC2Filter = 0;
  if (HAL_TIM_Encoder_Init(&htim5, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim5, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

// TIM8 initialization removed - using TIM3 for PWM control

/**
  * @brief USART1 Initialization Function - Debug Console
  * @param None
  * @retval None
  */
void MX_USART1_UART_Init(void)
{
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART3 Initialization Function - Bluetooth Communication
  * @param None
  * @retval None
  */
void MX_USART3_UART_Init(void)
{
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 9600;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0|GPIO_PIN_1, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_4|GPIO_PIN_5, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_12, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);

  /*Configure PS2 GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);        // PS2_CLK initial HIGH
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_1|GPIO_PIN_3, GPIO_PIN_SET); // PS2_DO, PS2_CS initial HIGH

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PA12 */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PA0 PA1 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure PS2 CLK pin : PA4 */
  GPIO_InitStruct.Pin = GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure PS2 DO pin : PC1 */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure PS2 DI pin : PC2 */
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure PS2 CS pin : PC3 */
  GPIO_InitStruct.Pin = GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PB0 PB1 PB4 PB5 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_4|GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PC4 PC5 PC12 */
  GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PD2 */
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /*Configure GPIO pin : PC15 */
  GPIO_InitStruct.Pin = GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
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
