################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Application/HardWare/PS2/ps2_hal.c \
../Application/HardWare/PS2/pstwo.c 

OBJS += \
./Application/HardWare/PS2/ps2_hal.o \
./Application/HardWare/PS2/pstwo.o 

C_DEPS += \
./Application/HardWare/PS2/ps2_hal.d \
./Application/HardWare/PS2/pstwo.d 


# Each subdirectory must supply rules for building sources it contributes
Application/HardWare/PS2/%.o Application/HardWare/PS2/%.su Application/HardWare/PS2/%.cyclo: ../Application/HardWare/PS2/%.c Application/HardWare/PS2/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xE -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Application/User -I../Application/HardWare/MOTOR -I../Application/HardWare/PS2 -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Application-2f-HardWare-2f-PS2

clean-Application-2f-HardWare-2f-PS2:
	-$(RM) ./Application/HardWare/PS2/ps2_hal.cyclo ./Application/HardWare/PS2/ps2_hal.d ./Application/HardWare/PS2/ps2_hal.o ./Application/HardWare/PS2/ps2_hal.su ./Application/HardWare/PS2/pstwo.cyclo ./Application/HardWare/PS2/pstwo.d ./Application/HardWare/PS2/pstwo.o ./Application/HardWare/PS2/pstwo.su

.PHONY: clean-Application-2f-HardWare-2f-PS2