#include "soft_spi.h"

/**
 * @brief 소프트웨어 SPI1 초기화
 * @retval None
 */
void Soft_SPI_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    // GPIO 클럭 활성화
    __HAL_RCC_GPIOB_CLK_ENABLE();
    
    // CS 핀 설정 (출력)
    GPIO_InitStruct.Pin = SOFT_SPI_CS_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(SOFT_SPI_CS_PORT, &GPIO_InitStruct);
    
    // SCK 핀 설정 (출력)
    GPIO_InitStruct.Pin = SOFT_SPI_SCK_PIN;
    HAL_GPIO_Init(SOFT_SPI_SCK_PORT, &GPIO_InitStruct);
    
    // MOSI 핀 설정 (출력)
    GPIO_InitStruct.Pin = SOFT_SPI_MOSI_PIN;
    HAL_GPIO_Init(SOFT_SPI_MOSI_PORT, &GPIO_InitStruct);
    
    // MISO 핀 설정 (입력)
    GPIO_InitStruct.Pin = SOFT_SPI_MISO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(SOFT_SPI_MISO_PORT, &GPIO_InitStruct);
    
    // 초기 상태 설정
    HAL_GPIO_WritePin(SOFT_SPI_CS_PORT, SOFT_SPI_CS_PIN, GPIO_PIN_SET);   // CS High
    HAL_GPIO_WritePin(SOFT_SPI_SCK_PORT, SOFT_SPI_SCK_PIN, GPIO_PIN_RESET); // SCK Low
    HAL_GPIO_WritePin(SOFT_SPI_MOSI_PORT, SOFT_SPI_MOSI_PIN, GPIO_PIN_RESET); // MOSI Low
}

/**
 * @brief CS 핀을 Low로 설정 (PS2 선택)
 * @retval None
 */
void Soft_SPI_CS_Low(void) {
    HAL_GPIO_WritePin(SOFT_SPI_CS_PORT, SOFT_SPI_CS_PIN, GPIO_PIN_RESET);
}

/**
 * @brief CS 핀을 High로 설정 (PS2 비선택)
 * @retval None
 */
void Soft_SPI_CS_High(void) {
    HAL_GPIO_WritePin(SOFT_SPI_CS_PORT, SOFT_SPI_CS_PIN, GPIO_PIN_SET);
}

/**
 * @brief SPI 데이터 전송 및 수신 (MSB First, Mode 0)
 * @param data: 전송할 데이터
 * @retval 수신된 데이터
 */
uint8_t Soft_SPI_Transmit_Receive(uint8_t data) {
    uint8_t received_data = 0;
    
    // 8비트 데이터 전송/수신
    for (int i = 7; i >= 0; i--) {
        // MOSI 설정 (MSB First)
        if (data & (1 << i)) {
            HAL_GPIO_WritePin(SOFT_SPI_MOSI_PORT, SOFT_SPI_MOSI_PIN, GPIO_PIN_SET);
        } else {
            HAL_GPIO_WritePin(SOFT_SPI_MOSI_PORT, SOFT_SPI_MOSI_PIN, GPIO_PIN_RESET);
        }
        
        // SCK High (데이터 래치)
        HAL_GPIO_WritePin(SOFT_SPI_SCK_PORT, SOFT_SPI_SCK_PIN, GPIO_PIN_SET);
        
        // MISO 읽기
        if (HAL_GPIO_ReadPin(SOFT_SPI_MISO_PORT, SOFT_SPI_MISO_PIN) == GPIO_PIN_SET) {
            received_data |= (1 << i);
        }
        
        // SCK Low (다음 비트 준비)
        HAL_GPIO_WritePin(SOFT_SPI_SCK_PORT, SOFT_SPI_SCK_PIN, GPIO_PIN_RESET);
    }
    
    return received_data;
}

/**
 * @brief SPI 데이터 전송만 (수신 데이터 무시)
 * @param data: 전송할 데이터
 * @retval None
 */
void Soft_SPI_Transmit(uint8_t data) {
    Soft_SPI_Transmit_Receive(data);
}

/**
 * @brief SPI 데이터 수신만 (전송 데이터 0x00)
 * @retval 수신된 데이터
 */
uint8_t Soft_SPI_Receive(void) {
    return Soft_SPI_Transmit_Receive(0x00);
}
