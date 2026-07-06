################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../lvgl/src/extra/themes/mono/lv_theme_mono.c 

C_DEPS += \
./lvgl/src/extra/themes/mono/lv_theme_mono.d 

OBJS += \
./lvgl/src/extra/themes/mono/lv_theme_mono.o 

DIR_OBJS += \
./lvgl/src/extra/themes/mono/*.o \

DIR_DEPS += \
./lvgl/src/extra/themes/mono/*.d \

DIR_EXPANDS += \
./lvgl/src/extra/themes/mono/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
lvgl/src/extra/themes/mono/%.o: ../lvgl/src/extra/themes/mono/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -DLV_CONF_INCLUDE_SIMPLE -I"d:/zuomian/naokon/CH32V307VCT/Debug" -I"d:/zuomian/naokon/CH32V307VCT/Core" -I"d:/zuomian/naokon/CH32V307VCT/User" -I"d:/zuomian/naokon/CH32V307VCT/Peripheral/inc" -I"d:/zuomian/naokon/CH32V307VCT/lvgl" -I"d:/zuomian/naokon/CH32V307VCT/lvgl/src" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

