################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../lvgl/demos/keypad_encoder/lv_demo_keypad_encoder.c 

C_DEPS += \
./lvgl/demos/keypad_encoder/lv_demo_keypad_encoder.d 

OBJS += \
./lvgl/demos/keypad_encoder/lv_demo_keypad_encoder.o 

DIR_OBJS += \
./lvgl/demos/keypad_encoder/*.o \

DIR_DEPS += \
./lvgl/demos/keypad_encoder/*.d \

DIR_EXPANDS += \
./lvgl/demos/keypad_encoder/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
lvgl/demos/keypad_encoder/%.o: ../lvgl/demos/keypad_encoder/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -DLV_CONF_INCLUDE_SIMPLE -I"d:/zuomian/naokon/CH32V307VCT/Debug" -I"d:/zuomian/naokon/CH32V307VCT/Core" -I"d:/zuomian/naokon/CH32V307VCT/User" -I"d:/zuomian/naokon/CH32V307VCT/Peripheral/inc" -I"d:/zuomian/naokon/CH32V307VCT/lvgl" -I"d:/zuomian/naokon/CH32V307VCT/lvgl/src" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

