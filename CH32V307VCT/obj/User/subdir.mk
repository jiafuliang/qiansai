################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../User/bci_ctrl.c \
../User/cdc.c \
../User/ch32v30x_it.c \
../User/comm.c \
../User/config.c \
../User/kinematics.c \
../User/lcd.c \
../User/lhe7909.c \
../User/lv_main.c \
../User/lv_port_disp.c \
../User/lv_port_indev.c \
../User/main.c \
../User/motion.c \
../User/pca9685.c \
../User/servo.c \
../User/system_ch32v30x.c \
../User/touch.c \
../User/touch_calib.c \
../User/w25qxx.c \
../User/w25qxx_img.c 

C_DEPS += \
./User/bci_ctrl.d \
./User/cdc.d \
./User/ch32v30x_it.d \
./User/comm.d \
./User/config.d \
./User/kinematics.d \
./User/lcd.d \
./User/lhe7909.d \
./User/lv_main.d \
./User/lv_port_disp.d \
./User/lv_port_indev.d \
./User/main.d \
./User/motion.d \
./User/pca9685.d \
./User/servo.d \
./User/system_ch32v30x.d \
./User/touch.d \
./User/touch_calib.d \
./User/w25qxx.d \
./User/w25qxx_img.d 

OBJS += \
./User/bci_ctrl.o \
./User/cdc.o \
./User/ch32v30x_it.o \
./User/comm.o \
./User/config.o \
./User/kinematics.o \
./User/lcd.o \
./User/lhe7909.o \
./User/lv_main.o \
./User/lv_port_disp.o \
./User/lv_port_indev.o \
./User/main.o \
./User/motion.o \
./User/pca9685.o \
./User/servo.o \
./User/system_ch32v30x.o \
./User/touch.o \
./User/touch_calib.o \
./User/w25qxx.o \
./User/w25qxx_img.o 

DIR_OBJS += \
./User/*.o \

DIR_DEPS += \
./User/*.d \

DIR_EXPANDS += \
./User/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
User/%.o: ../User/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -DLV_CONF_INCLUDE_SIMPLE -I"d:/zuomian/naokon/CH32V307VCT/Debug" -I"d:/zuomian/naokon/CH32V307VCT/Core" -I"d:/zuomian/naokon/CH32V307VCT/User" -I"d:/zuomian/naokon/CH32V307VCT/Peripheral/inc" -I"d:/zuomian/naokon/CH32V307VCT/lvgl" -I"d:/zuomian/naokon/CH32V307VCT/lvgl/src" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

