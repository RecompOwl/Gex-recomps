"""Makes the icon of the program from icon/paw.png: icon/gex.ico, icon/gex.png and src/platform/icon_data.c.

The paw is a drawing of its own, 16 x 14 pixels, inspired by the ones of the status display. Needs Pillow."""
import os

from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
PAW_SIZE = 16
SIZES = [16, 24, 32, 48, 64, 128, 256]
DATA_SIZE = 64


def make_picture(paw, size):
    """Enlarges the paw with sharp pixels. Only 24 is no multiple of 16: it is made from 48"""
    if size % PAW_SIZE != 0:
        return make_picture(paw, size * 2).resize((size, size), Image.BOX)
    return paw.resize((size, size), Image.NEAREST)


def main():
    paw = Image.open(os.path.join(ROOT, "icon", "paw.png")).convert("RGBA")
    square = Image.new("RGBA", (PAW_SIZE, PAW_SIZE), (0, 0, 0, 0))
    # A paint program can leave pixels that are nearly invisible around the drawing
    paw.putalpha(paw.getchannel("A").point(lambda alpha: 255 if alpha >= 128 else 0))
    square.paste(paw, ((PAW_SIZE - paw.width) // 2, (PAW_SIZE - paw.height) // 2))
    pictures = [make_picture(square, size) for size in SIZES]
    pictures[-1].save(os.path.join(ROOT, "icon", "gex.png"))
    pictures[-1].save(os.path.join(ROOT, "icon", "gex.ico"), sizes=[(size, size) for size in SIZES],
                      append_images=pictures[:-1])
    small = pictures[SIZES.index(DATA_SIZE)]
    data = small.tobytes()
    values = ["0x%02x%02x%02x%02x," % (data[i + 3], data[i], data[i + 1], data[i + 2]) for i in range(0, len(data), 4)]
    with open(os.path.join(ROOT, "src", "platform", "icon_data.c"), "w", newline="\n") as f:
        f.write("/* The icon of the program as 0xAARRGGBB, made by tools/make_icon.py */\n#include \"gex.h\"\n\n")
        f.write("const uint auProgramIcon[PROGRAM_ICON_SIZE * PROGRAM_ICON_SIZE] = {\n")
        for i in range(0, len(values), 9):
            f.write("    " + " ".join(values[i:i + 9]) + "\n")
        f.write("};\n")


if __name__ == "__main__":
    main()
