#!/usr/bin/env python3
"""
PNG to LVGL C Array Converter
将PNG图片转换成LVGL可用的C数组格式
"""
import struct
import zlib
import sys
import os

def read_png(filename):
    """读取PNG文件并提取像素数据"""
    with open(filename, 'rb') as f:
        data = f.read()

    # 解析PNG头
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError("不是有效的PNG文件")

    offset = 8
    width = height = 0
    pixel_data = b''
    idat_chunks = []

    while offset < len(data):
        length = struct.unpack('>I', data[offset:offset+4])[0]
        chunk_type = data[offset+4:offset+8]
        chunk_data = data[offset+8:offset+8+length]
        offset += 12 + length

        if chunk_type == b'IHDR':
            width, height = struct.unpack('>II', chunk_data[:8])
            bit_depth = chunk_data[8]
            color_type = chunk_data[9]
            print(f"图片尺寸: {width}x{height}, 位深: {bit_depth}, 颜色类型: {color_type}")
        elif chunk_type == b'IDAT':
            idat_chunks.append(chunk_data)
        elif chunk_type == b'IEND':
            break

    # 解压像素数据
    compressed = b''.join(idat_chunks)
    pixel_data = zlib.decompress(compressed)

    return width, height, pixel_data

def rgb565(r, g, b):
    """将RGB888转换为RGB565"""
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)

def png_to_lvgl_c_array(filename, output_name):
    """将PNG转换为LVGL C数组"""
    width, height, pixel_data = read_png(filename)

    # 解析PNG的filter和scanline
    pixels = []
    stride = 1 + width * 3  # filter byte + RGB for each pixel
    prev_row = [0] * (width * 3)

    for y in range(height):
        row_start = y * stride
        filter_type = pixel_data[row_start]
        row_data = list(pixel_data[row_start+1:row_start+stride])

        # 应用filter
        if filter_type == 0:  # None
            pass
        elif filter_type == 1:  # Sub
            for i in range(3, len(row_data)):
                row_data[i] = (row_data[i] + row_data[i-3]) & 0xFF
        elif filter_type == 2:  # Up
            for i in range(len(row_data)):
                row_data[i] = (row_data[i] + prev_row[i]) & 0xFF
        elif filter_type == 3:  # Average
            for i in range(len(row_data)):
                left = row_data[i-3] if i >= 3 else 0
                up = prev_row[i]
                row_data[i] = (row_data[i] + (left + up) // 2) & 0xFF
        elif filter_type == 4:  # Paeth
            for i in range(len(row_data)):
                left = row_data[i-3] if i >= 3 else 0
                up = prev_row[i]
                up_left = prev_row[i-3] if i >= 3 else 0
                p = left + up - up_left
                pa, pb, pc = abs(p-left), abs(p-up), abs(p-up_left)
                if pa <= pb and pa <= pc:
                    row_data[i] = (row_data[i] + left) & 0xFF
                elif pb <= pc:
                    row_data[i] = (row_data[i] + up) & 0xFF
                else:
                    row_data[i] = (row_data[i] + up_left) & 0xFF

        prev_row = row_data

        # 提取RGB像素
        for x in range(width):
            idx = x * 3
            r, g, b = row_data[idx], row_data[idx+1], row_data[idx+2]
            pixels.append(rgb565(r, g, b))

    # 生成C数组
    c_array = f"/*\n * LVGL Image: {output_name}\n * Size: {width}x{height}\n * Format: RGB565\n */\n\n"
    c_array += f"#include \"lvgl.h\"\n\n"
    c_array += f"const uint8_t {output_name}_map[] = {{\n"

    for i, pixel in enumerate(pixels):
        if i % 16 == 0:
            c_array += "    "
        c_array += f"0x{(pixel >> 8) & 0xFF:02X}, 0x{pixel & 0xFF:02X}, "
        if i % 16 == 15:
            c_array += "\n"

    c_array += "};\n\n"
    c_array += f"const lv_img_dsc_t {output_name} = {{\n"
    c_array += f"    .header.always_zero = 0,\n"
    c_array += f"    .header.w = {width},\n"
    c_array += f"    .header.h = {height},\n"
    c_array += f"    .data_size = {len(pixels) * 2},\n"
    c_array += f"    .data = {output_name}_map,\n"
    c_array += f"}};\n"

    return c_array

def main():
    if len(sys.argv) < 3:
        print("用法: python png2lvgl.py <input.png> <output_name>")
        print("示例: python png2lvgl.py robot.png img_robot")
        sys.exit(1)

    input_file = sys.argv[1]
    output_name = sys.argv[2]

    if not os.path.exists(input_file):
        print(f"错误: 文件 {input_file} 不存在")
        sys.exit(1)

    c_array = png_to_lvgl_c_array(input_file, output_name)

    output_file = f"{output_name}.c"
    with open(output_file, 'w', encoding='utf-8') as f:
        f.write(c_array)

    print(f"转换完成! 输出文件: {output_file}")
    print(f"在代码中使用: extern const lv_img_dsc_t {output_name};")

if __name__ == "__main__":
    main()
