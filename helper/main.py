from PIL import Image

img = Image.open("example.jpg").convert("RGB")
img = img.resize((80, 80))

with open("image_rgb565.h", "w") as f:
    f.write("#ifndef IMAGE_RGB565_H\n")
    f.write("#define IMAGE_RGB565_H\n\n")
    f.write("#include <stdint.h>\n\n")
    f.write("#define IMAGE_WIDTH 80\n")
    f.write("#define IMAGE_HEIGHT 80\n\n")
    f.write("const uint16_t image_rgb565[IMAGE_WIDTH * IMAGE_HEIGHT] = {\n")

    for y in range(80):
        f.write("    ")
        for x in range(80):
            r, g, b = img.getpixel((x, y))

            r5 = r >> 3
            g6 = g >> 2
            b5 = b >> 3

            rgb565 = (r5 << 11) | (g6 << 5) | b5
            f.write(f"0x{rgb565:04X}, ")

        f.write("\n")

    f.write("};\n\n")
    f.write("#endif\n")