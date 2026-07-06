#!/usr/bin/env python3
"""
从LVGL C数组文件中提取图片二进制数据
输出格式：宽(2字节) + 高(2字节) + 像素数据
"""
import re
import sys
import os
import struct

def extract_image_data(c_file):
    """从C数组文件中提取图片数据"""
    with open(c_file, 'r', encoding='utf-8') as f:
        content = f.read()

    # 提取宽度和高度
    width_match = re.search(r'Size:\s*(\d+)x(\d+)', content)
    if not width_match:
        raise ValueError("找不到图片尺寸")
    width = int(width_match.group(1))
    height = int(width_match.group(2))

    # 提取数组数据
    array_match = re.search(r'const uint8_t \w+_map\[\] = \{([^}]+)\}', content, re.DOTALL)
    if not array_match:
        raise ValueError("找不到数组数据")

    # 解析十六进制数据
    hex_str = array_match.group(1)
    hex_values = re.findall(r'0x([0-9A-Fa-f]{2})', hex_str)
    pixel_data = bytes([int(h, 16) for h in hex_values])

    # 构建输出数据：宽 + 高 + 像素
    output = struct.pack('<HH', width, height) + pixel_data

    return output, width, height

def main():
    if len(sys.argv) < 2:
        print("用法: python extract_img_data.py <input.c> [output.bin]")
        print("示例: python extract_img_data.py img_robot.c img_robot.bin")
        sys.exit(1)

    input_file = sys.argv[1]
    output_file = sys.argv[2] if len(sys.argv) > 2 else os.path.splitext(input_file)[0] + '.bin'

    if not os.path.exists(input_file):
        print(f"错误: 文件 {input_file} 不存在")
        sys.exit(1)

    data, width, height = extract_image_data(input_file)

    with open(output_file, 'wb') as f:
        f.write(data)

    print(f"提取完成!")
    print(f"  尺寸: {width}x{height}")
    print(f"  数据大小: {len(data)} 字节 (4 + {width*height*2})")
    print(f"  输出文件: {output_file}")

if __name__ == "__main__":
    main()
