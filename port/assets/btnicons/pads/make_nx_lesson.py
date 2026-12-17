#!/usr/bin/env python3
"""The trick tutorial's pad and gold markers for the Nintendo button style:
the Switch Pro Controller (src/pro_controller.png, the artwork the Options >
Configure Controller picture uses too) in place of the Duke.

As make_pads.py does for the modern styles: the pad at 4x (one texel of the
trick HUD's 256 x 256 atlas = 4 x 4 pixels), its width the modern pad's (206
texels), and the gold markers drawn around its buttons, in the same colours.
The buttons' places were measured on the artwork (pixels of the 880 x 656
picture, below); the shoulders and D-pad arms are rounded boxes, the face
buttons circles. ZL's marker is kept off L's place (the two sit close).

Output, next to this script: nx_lesson_pad.png and
nx_lesson_{ring,l1,l2,dpad_v,dpad_h}.png (l1 / l2 = L / ZL; R, ZR and the
other D-pad arms are the same pictures mirrored by the shapes' UVs; dpad_h
is the right arm, dpad_v the up arm), and nx_lesson.txt: the pictures'
places in the atlas and each marker's corner on the pad (texels), the table
nv2a_btnicons.c carries (k_lesson_nx).

    python make_nx_lesson.py          (Pillow)
"""
import math
import os

from PIL import Image, ImageChops, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
X4 = 4
SS = 4                           # supersampling of the markers' shapes
RING_IN, RING_OUT = 0.5, 2.5     # as make_pads.py
GOLD = (214, 160, 32, 255)
GOLD_EDGE = (120, 84, 10, 255)
FILL = (40, 32, 20, 120)
ATLAS_ROWS = 180
PAD_W = 206                      # texels, as the modern pad

ART = os.path.join(HERE, "src", "pro_controller.png")
CROP = (96, 19, 784, 523)        # the controller's box in the artwork (alpha)
K = PAD_W / (CROP[2] - CROP[0])  # artwork pixels -> texels

# Buttons in artwork pixels: circles (cx, cy, r), boxes (x0, y0, x1, y1, radius)
FACES = {"cross": (616.7, 264.9, 25.5),     # Xbox A, bottom: Switch B
         "circle": (667.0, 220.4, 25.5),    # Xbox B, right: Switch A
         "square": (563.9, 220.2, 25.5),    # Xbox X, left: Switch Y
         "triangle": (615.1, 174.3, 25.5)}  # Xbox Y, top: Switch X
L_BOX = (176, 69, 340, 118, 18)             # L (White = L1)
ZL_BOX = (186, 18, 318, 62, 18)             # ZL (LT = L2)
MID_X = (CROP[0] + CROP[2]) / 2             # the artwork's mirror line
DPAD = (325.5, 315.0)
ARM_HW, ARM_LEN = 16.5, 43.5                # half width of an arm, centre to its end


def t(x, y):
    """artwork pixel -> pad texel"""
    return (x - CROP[0]) * K, (y - CROP[1]) * K


def mirror_box(b):
    x0, y0, x1, y1, r = b
    return (2 * MID_X - x1, y0, 2 * MID_X - x0, y1, r)


def arm(name):
    cx, cy = DPAD
    return {"up": (cx - ARM_HW, cy - ARM_LEN, cx + ARM_HW, cy - ARM_HW, 3),
            "down": (cx - ARM_HW, cy + ARM_HW, cx + ARM_HW, cy + ARM_LEN, 3),
            "left": (cx - ARM_LEN, cy - ARM_HW, cx - ARM_HW, cy + ARM_HW, 3),
            "right": (cx + ARM_HW, cy - ARM_HW, cx + ARM_LEN, cy + ARM_HW, 3)}[name]


def shape_mask(size, shape, grow, origin):
    """the shape grown by `grow` texels, as an 'L' mask at X4*SS pixels per
    texel over `size` texels from `origin` (texels)"""
    s = X4 * SS
    m = Image.new("L", (int(size[0] * s), int(size[1] * s)), 0)
    d = ImageDraw.Draw(m)
    if len(shape) == 3:
        (cx, cy), r = t(shape[0], shape[1]), shape[2] * K + grow
        cx, cy = cx - origin[0], cy - origin[1]
        d.ellipse([(cx - r) * s, (cy - r) * s, (cx + r) * s, (cy + r) * s], fill=255)
    else:
        (x0, y0), (x1, y1) = t(shape[0], shape[1]), t(shape[2], shape[3])
        r = shape[4] * K + grow
        x0, y0, x1, y1 = x0 - grow - origin[0], y0 - grow - origin[1], x1 + grow - origin[0], y1 + grow - origin[1]
        d.rounded_rectangle([x0 * s, y0 * s, x1 * s, y1 * s], radius=max(r, 0) * s, fill=255)
    return m


def bounds(shape):
    """the marker's box on the pad, in whole texels"""
    if len(shape) == 3:
        (cx, cy), r = t(shape[0], shape[1]), shape[2] * K
        x0, y0, x1, y1 = cx - r, cy - r, cx + r, cy + r
    else:
        (x0, y0), (x1, y1) = t(shape[0], shape[1]), t(shape[2], shape[3])
    g = RING_OUT
    return (math.floor(x0 - g), math.floor(y0 - g)), (math.ceil(x1 + g), math.ceil(y1 + g))


def marker(shape, clip=None):
    (x0, y0), (x1, y1) = bounds(shape)
    size, org = (x1 - x0, y1 - y0), (x0, y0)
    inner = shape_mask(size, shape, RING_IN, org)
    outer = shape_mask(size, shape, RING_OUT, org)
    edge = ImageChops.subtract(outer, shape_mask(size, shape, RING_OUT - 0.5, org))
    if clip is not None:
        keep = ImageChops.invert(shape_mask(size, clip, RING_OUT, org))
        inner, outer, edge = (ImageChops.multiply(m, keep) for m in (inner, outer, edge))
    big = Image.new("RGBA", outer.size, (0, 0, 0, 0))
    big.paste(Image.new("RGBA", big.size, GOLD), (0, 0), outer)
    big.paste(Image.new("RGBA", big.size, FILL), (0, 0), inner)
    big.paste(Image.new("RGBA", big.size, GOLD_EDGE), (0, 0), edge)
    img = big.resize((size[0] * X4, size[1] * X4), Image.BOX)
    return img, (x0, y0)


def main():
    art = Image.open(ART).convert("RGBA").crop(CROP)
    ph = round(art.height * K)
    pad = art.resize((PAD_W * X4, ph * X4), Image.LANCZOS)
    pics, pos = {"pad": pad}, {}
    pics["l1"], pos["L1"] = marker(L_BOX)
    pics["l2"], pos["L2"] = marker(ZL_BOX, clip=L_BOX)
    pos["R1"] = marker(mirror_box(L_BOX))[1]
    pos["R2"] = marker(mirror_box(ZL_BOX), clip=mirror_box(L_BOX))[1]
    for j, (n, c) in enumerate(FACES.items()):
        img, pos[n] = marker(c)
        if j == 0:
            pics["ring"] = img
    pics["dpad_v"], pos["up"] = marker(arm("up"))
    pos["down"] = marker(arm("down"))[1]
    pics["dpad_h"], pos["right"] = marker(arm("right"))
    pos["left"] = marker(arm("left"))[1]

    # places in the composed atlas: the pad at the corner, the markers in a row under it
    at = {"pad": (0, 0, PAD_W, ph)}
    x, y = 0, ph + 2
    for n in ("ring", "l2", "l1", "dpad_v", "dpad_h"):
        w, h = pics[n].width // X4, pics[n].height // X4
        at[n] = (x, y, w, h)
        x += w + 2
        assert y + h <= ATLAS_ROWS and x <= 256, n
    for n, im in pics.items():
        im.save(os.path.join(HERE, "nx_lesson_%s.png" % n), optimize=True)

    order = ("pad", "ring", "l2", "l1", "dpad_v", "dpad_h")     # N_LESSON order
    marks = ("L2", "R2", "cross", "circle", "square", "triangle", "L1", "R1", "left", "right", "down", "up")
    with open(os.path.join(HERE, "nx_lesson.txt"), "w") as f:
        f.write("pad %d x %d texels\n" % (PAD_W, ph))
        for n in order:
            f.write("at %-7s %d %d %d x %d\n" % ((n,) + at[n]))
        for n in marks:
            f.write("marker %-8s %d %d\n" % ((n,) + pos[n]))
        f.write("C at:   %s\n" % ", ".join("{ %d, %d, %d, %d }" % at[n] for n in order))
        f.write("C mark: %s\n" % ", ".join("{ %d, %d }" % pos[n] for n in marks))
    print(open(os.path.join(HERE, "nx_lesson.txt")).read())


if __name__ == "__main__":
    main()
