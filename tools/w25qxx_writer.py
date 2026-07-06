#!/usr/bin/env python3
"""
W25QXX 图片写入工具
通过串口把图片数据写入W25QXX Flash
"""
import serial
import struct
import sys
import time

def send_command(ser, cmd, wait_response=True):
    """发送命令并等待响应"""
    ser.write(cmd.encode())
    ser.flush()
    if wait_response:
        time.sleep(0.1)
        response = ser.read(ser.in_waiting or 1).decode('utf-8', errors='ignore')
        return response.strip()
    return ""

def write_image_to_flash(ser, addr, bin_file):
    """写入图片到W25QXX"""
    with open(bin_file, 'rb') as f:
        data = f.read()

    print(f"写入地址: 0x{addr:06X}")
    print(f"数据大小: {len(data)} 字节")

    # 发送写入命令
    cmd = f"[w25q_write,{addr},{len(data)}]\r\n"
    response = send_command(ser, cmd)
    print(f"命令响应: {response}")

    # 发送数据
    for i in range(0, len(data), 32):
        chunk = data[i:i+32]
        hex_str = ' '.join(f'{b:02X}' for b in chunk)
        data_cmd = f"[w25q_data,{hex_str}]\r\n"
        send_command(ser, data_cmd, wait_response=False)
        time.sleep(0.01)  # 等待写入完成
        print(f"\r写入进度: {i+32}/{len(data)}", end="", flush=True)

    print("\n写入完成!")

def main():
    if len(sys.argv) < 4:
        print("用法: python w25qxx_writer.py <COM口> <地址> <bin文件>")
        print("示例: python w25qxx_writer.py COM3 0 img_robot.bin")
        print("")
        print("预定义地址:")
        print("  0x000000 - img_robot (机器人图标)")
        print("  0x000800 - img_brain (大脑图标)")
        sys.exit(1)

    com_port = sys.argv[1]
    addr = int(sys.argv[2], 16) if sys.argv[2].startswith('0x') else int(sys.argv[2])
    bin_file = sys.argv[3]

    # 打开串口
    try:
        ser = serial.Serial(com_port, 115200, timeout=1)
        print(f"已打开串口: {com_port}")

        # 发送测试命令
        response = send_command(ser, "[test]\r\n")
        print(f"连接测试: {response}")

        # 写入图片
        write_image_to_flash(ser, addr, bin_file)

        # 验证
        response = send_command(ser, f"[w25q_verify,{addr}]\r\n")
        print(f"验证结果: {response}")

        ser.close()

    except serial.SerialException as e:
        print(f"串口错误: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()
