#ifndef SOFT_SPI_H
#define SOFT_SPI_H

#include "main.h"
#include "gpio.h"

// 소프트웨어 SPI1 핀 정의
#define SOFT_SPI_CS_PIN     GPIO_PIN_4
#define SOFT_SPI_CS_PORT    GPIOB
#define SOFT_SPI_SCK_PIN    GPIO_PIN_5
#define SOFT_SPI_SCK_PORT   GPIOB
#define SOFT_SPI_MISO_PIN   GPIO_PIN_6
#define SOFT_SPI_MISO_PORT  GPIOB
#define SOFT_SPI_MOSI_PIN   GPIO_PIN_7
#define SOFT_SPI_MOSI_PORT  GPIOB

// 소프트웨어 SPI 함수 선언
void Soft_SPI_Init(void);
void Soft_SPI_CS_Low(void);
void Soft_SPI_CS_High(void);
uint8_t Soft_SPI_Transmit_Receive(uint8_t data);
void Soft_SPI_Transmit(uint8_t data);
uint8_t Soft_SPI_Receive(void);

#endif // SOFT_SPI_H
