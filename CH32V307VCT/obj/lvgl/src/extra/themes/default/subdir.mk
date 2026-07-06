################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../lvgl/src/extra/themes/default/lv_theme_default.c 

C_DEPS += \
./lvgl/src/extra/themes/default/lv_theme_default.d 

OBJS += \
./lvgl/src/extra/themes/default/lv_theme_default.o 

DIR_OBJS += \
./lvgl/src/extra/themes/default/*.o \

DIR_DEPS += \
./lvgl/src/extra/themes/default/*.d \

DIR_EXPANDS += \
./lvgl/src/extra/themes/default/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
lvgl/src/extra/themes/default/%.o: ../lvgl/src/extra/themes/default/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -DLV_CONF_INCLUDE_SIMPLE -I"d:/zuomian/naokon/CH32V307VCT/Debug" -I"d:/zuomian/naokon/CH32V307VCT/Core" -I"d:/zuomian/naokon/CH32V307VCT/User" -I"d:/zuomian/naokon/CH32V307VCT/Peripheral/inc" -I"d:/zuomian/naokon/CH32V307VCT/lvgl" -I"d:/zuomian/naokon/CH32V307VCT/lvgl/src" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

