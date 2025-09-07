################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Application/HardWare/IIC/IOI2C.c 

OBJS += \
./Application/HardWare/IIC/IOI2C.o 

C_DEPS += \
./Application/HardWare/IIC/IOI2C.d 


# Each subdirectory must supply rules for building sources it contributes
Application/HardWare/IIC/%.o Application/HardWare/IIC/%.su Application/HardWare/IIC/%.cyclo: ../Application/HardWare/IIC/%.c Application/HardWare/IIC/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xE -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Application/User -I../Application/HardWare/MOTOR -I../Application/HardWare/PS2 -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Application-2f-HardWare-2f-IIC

clean-Application-2f-HardWare-2f-IIC:
	-$(RM) ./Application/HardWare/IIC/IOI2C.cyclo ./Application/HardWare/IIC/IOI2C.d ./Application/HardWare/IIC/IOI2C.o ./Application/HardWare/IIC/IOI2C.su

.PHONY: clean-Application-2f-HardWare-2f-IIC