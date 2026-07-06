################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../lvgl/src/extra/widgets/animimg/lv_animimg.c 

C_DEPS += \
./lvgl/src/extra/widgets/animimg/lv_animimg.d 

OBJS += \
./lvgl/src/extra/widgets/animimg/lv_animimg.o 

DIR_OBJS += \
./lvgl/src/extra/widgets/animimg/*.o \

DIR_DEPS += \
./lvgl/src/extra/widgets/animimg/*.d \

DIR_EXPANDS += \
./lvgl/src/extra/widgets/animimg/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
lvgl/src/extra/widgets/animimg/%.o: ../lvgl/src/extra/widgets/animimg/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -DLV_CONF_INCLUDE_SIMPLE -I"d:/zuomian/naokon/CH32V307VCT/Debug" -I"d:/zuomian/naokon/CH32V307VCT/Core" -I"d:/zuomian/naokon/CH32V307VCT/User" -I"d:/zuomian/naokon/CH32V307VCT/Peripheral/inc" -I"d:/zuomian/naokon/CH32V307VCT/lvgl" -I"d:/zuomian/naokon/CH32V307VCT/lvgl/src" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

