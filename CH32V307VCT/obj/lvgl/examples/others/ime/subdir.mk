################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../lvgl/examples/others/ime/lv_example_ime_pinyin_1.c \
../lvgl/examples/others/ime/lv_example_ime_pinyin_2.c 

C_DEPS += \
./lvgl/examples/others/ime/lv_example_ime_pinyin_1.d \
./lvgl/examples/others/ime/lv_example_ime_pinyin_2.d 

OBJS += \
./lvgl/examples/others/ime/lv_example_ime_pinyin_1.o \
./lvgl/examples/others/ime/lv_example_ime_pinyin_2.o 

DIR_OBJS += \
./lvgl/examples/others/ime/*.o \

DIR_DEPS += \
./lvgl/examples/others/ime/*.d \

DIR_EXPANDS += \
./lvgl/examples/others/ime/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
lvgl/examples/others/ime/%.o: ../lvgl/examples/others/ime/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -DLV_CONF_INCLUDE_SIMPLE -I"d:/zuomian/naokon/CH32V307VCT/Debug" -I"d:/zuomian/naokon/CH32V307VCT/Core" -I"d:/zuomian/naokon/CH32V307VCT/User" -I"d:/zuomian/naokon/CH32V307VCT/Peripheral/inc" -I"d:/zuomian/naokon/CH32V307VCT/lvgl" -I"d:/zuomian/naokon/CH32V307VCT/lvgl/src" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

