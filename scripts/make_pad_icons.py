"""Pad button icons for the menu bar's key prompts (android/app/src/main/cpp/pad_icons_data.inc).

The PC front end shows keyboard keys (PC_KEY_ENTER, PC_KEY_1...) as 32x32 DXT3 textures from
GLOBAL/GLOBALB.BUN: white glyph and outline on black, tinted orange by the game. The port swaps them
for pad buttons in the same style (d3d9_pad_icons.inc), recognising each by the FNV-1a hash of its
1024 bytes as the game uploads them.

Usage: py -3.12 scripts/make_pad_icons.py "<game folder>" [--pack XtendedInputButtons.tpk] [preview.png]
Without --pack the icons are drawn here; with it they come from the Original Button Pack (see PACK_NAMES).
The hashes always come from the game files.
"""
import struct
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

SIZE, SS = 32, 8                      # texture size, supersampling
BUTTONS = ["A", "B", "X", "Y", "L1", "R1", "L2", "R2", "Start", "Select", "ThumbL", "ThumbR",
           "Up", "Down", "Left", "Right"]          # GamepadInput::Button order
LABELS = {  # Xbox, PlayStation
    "L1": ("LB", "L1"), "R1": ("RB", "R1"), "L2": ("LT", "L2"), "R2": ("RT", "R2"),
    "ThumbL": ("LS", "L3"), "ThumbR": ("RS", "R3"),
}
# Texture name in GLOBALB.BUN -> the DirectInput key it shows.
KEYS = {"PC_KEY_ENTER": 0x1C, "PC_KEY_ESC": 0x01, "PC_KEY_ESC_FRENCH": 0x01, "PC_KEY_1": 0x02,
        "PC_KEY_2": 0x03, "PC_KEY_3": 0x04, "PC_KEY_4": 0x05, "PC_KEY_M": 0x32, "PC_KEY_Q": 0x10,
        "PC_KEY_T": 0x14}
FONT = "C:/Windows/Fonts/arialbd.ttf"
W = 255


def canvas():
    im = Image.new("LA", (SIZE * SS, SIZE * SS), (0, 0))
    return im, ImageDraw.Draw(im)


def s(v):
    return int(round(v * SS))


# The icon is drawn on the full 32x32 grid, then shrunk into the box the game's own key glyphs use
# (PC_KEY_*: about 20x19 texels around the centre, measured from GLOBALB.BUN), so strokes are drawn
# thicker to stay as heavy as the keys' outlines once shrunk.
BOX, BOX_AT = 20, 6
STROKE = 1.45


def w(v):
    return int(round(v * STROKE * SS))


def round_button(d):
    d.ellipse([s(1), s(1), s(31), s(31)], fill=(0, 255), outline=(W, 255), width=w(2.2))


def pill(d, top=6, bottom=26):
    d.rounded_rectangle([s(1), s(top), s(31), s(bottom)], radius=s(5), fill=(0, 255), outline=(W, 255),
                        width=w(2.2))


def text(d, label, size, cy=16):
    font = ImageFont.truetype(FONT, s(size))
    box = d.textbbox((0, 0), label, font=font)
    x = s(16) - (box[0] + box[2]) / 2
    y = s(cy) - (box[1] + box[3]) / 2
    d.text((x, y), label, font=font, fill=(W, 255))


def line(d, pts, width=2.6):
    d.line([(s(x), s(y)) for x, y in pts], fill=(W, 255), width=w(width), joint="curve")


def draw(name, ps):
    im, d = canvas()
    if name in ("A", "B", "X", "Y"):
        round_button(d)
        if not ps:
            text(d, name, 18, 16.5)
        elif name == "A":    # cross
            line(d, [(10, 10), (22, 22)]); line(d, [(22, 10), (10, 22)])
        elif name == "B":    # circle
            d.ellipse([s(9), s(9), s(23), s(23)], outline=(W, 255), width=w(2.6))
        elif name == "X":    # square
            d.rectangle([s(10), s(10), s(22), s(22)], outline=(W, 255), width=w(2.6))
        else:                # triangle
            line(d, [(16, 8.5), (24, 22.5), (8, 22.5), (16, 8.5)])
    elif name in ("L1", "R1", "L2", "R2"):
        if name in ("L2", "R2"):
            d.rounded_rectangle([s(3), s(3), s(29), s(29)], radius=s(9), fill=(0, 255), outline=(W, 255),
                                width=w(2.2))
        else:
            pill(d)
        text(d, LABELS[name][ps], 12.5)
    elif name in ("ThumbL", "ThumbR"):
        round_button(d)
        text(d, LABELS[name][ps], 11.5)
    elif name == "Start":    # three lines, the Menu / Options button
        round_button(d)
        for y in (11, 16, 21):
            line(d, [(10, y), (22, y)], 2.4)
    elif name == "Select":   # two overlapping windows, the View / Create button
        round_button(d)
        d.rectangle([s(8.5), s(10), s(18), s(18)], outline=(W, 255), width=w(2))
        d.rectangle([s(14), s(14), s(23.5), s(22)], fill=(0, 255), outline=(W, 255), width=w(2))
    else:                    # d-pad with the pressed arm filled
        arm = {"Up": (12, 3, 20, 13), "Down": (12, 19, 20, 29), "Left": (3, 12, 13, 20), "Right": (19, 12, 29, 20)}
        cross = [(12, 3), (20, 3), (20, 12), (29, 12), (29, 20), (20, 20), (20, 29), (12, 29), (12, 20), (3, 20),
                 (3, 12), (12, 12)]
        d.polygon([(s(x), s(y)) for x, y in cross], fill=(0, 255), outline=(W, 255), width=w(2))
        x0, y0, x1, y1 = arm[name]
        d.rectangle([s(x0 + 1.5), s(y0 + 1.5), s(x1 - 1.5), s(y1 - 1.5)], fill=(W, 255))
    out = Image.new("LA", (SIZE, SIZE), (0, 0))
    out.paste(im.resize((BOX, BOX), Image.LANCZOS), (BOX_AT, BOX_AT))
    return out


# Icons from the "Original Button Pack" (EA Black Box's console button textures, edited by Aero_ for
# NFS-XtendedInput, dumped by Xan1242): GLOBAL/XtendedInputButtons.tpk, 32x32 A8R8G8B8 each.
PACK_NAMES = {  # GamepadInput::Button -> (Xbox 360 as in Most Wanted, PlayStation 3)
    "A": ("XB360MW_A", "PS3_CROSS"), "B": ("XB360MW_B", "PS3_CIRCLE"), "X": ("XB360MW_X", "PS3_SQUARE"),
    "Y": ("XB360MW_Y", "PS3_TRIANGLE"), "L1": ("XB360MW_LB", "PS3_L1"), "R1": ("XB360MW_RB", "PS3_R1"),
    "L2": ("XB360MW_LT", "PS3_L2"), "R2": ("XB360MW_RT", "PS3_R2"), "Start": ("XB360MW_START", "PS3_START"),
    "Select": ("XB360MW_BACK", "PS3_SELECT"), "ThumbL": ("XB360MW_LS", "PS3_L3"), "ThumbR": ("XB360MW_RS", "PS3_R3"),
    "Up": ("XB360MW_DPAD_UP", "PS3_DPAD_UP"), "Down": ("XB360MW_DPAD_DOWN", "PS3_DPAD_DOWN"),
    "Left": ("XB360MW_DPAD_LEFT", "PS3_DPAD_LEFT"), "Right": ("XB360MW_DPAD_RIGHT", "PS3_DPAD_RIGHT"),
}


def pack_textures(path):
    """name -> 32x32 RGBA image of every A8R8G8B8 texture in a .tpk (chunk 0xB3300000)."""
    d = Path(path).read_bytes()
    entries = formats = data = None
    stack = [(8, 8 + struct.unpack_from("<I", d, 4)[0])]
    while stack:
        a, b = stack.pop()
        while a + 8 <= b:
            cid, size = struct.unpack_from("<II", d, a)
            if cid & 0x80000000:
                stack.append((a + 8, a + 8 + size))
            elif cid == 0x33310004:
                entries = (a + 8, size)
            elif cid == 0x33310005:
                formats = a + 8
            elif cid == 0x33320002:
                data = (a + 8 + 0x7F) & ~0x7F
            a += 8 + size
    found = {}
    for i in range(entries[1] // 0x7C):
        e = entries[0] + i * 0x7C
        name = d[e + 0xC:e + 0x24].split(b"\0")[0].decode("latin1")
        offset = struct.unpack_from("<I", d, e + 0x30)[0]
        width, height = struct.unpack_from("<HH", d, e + 0x44)
        if d[formats + i * 0x20 + 0x14:formats + i * 0x20 + 0x18] == b"\x15\0\0\0" and (width, height) == (32, 32):
            found[name] = Image.frombytes("RGBA", (32, 32), d[data + offset:data + offset + 4096], "raw", "BGRA")
    return found


def from_pack(textures, name, ps):
    """The pack's icon, shrunk into the game's key glyph box like the drawn ones."""
    src = textures[PACK_NAMES[name][ps]]
    box = src.getbbox() or (0, 0, 32, 32)
    crop = src.crop(box)
    scale = BOX / max(crop.size)
    size = (max(1, round(crop.width * scale)), max(1, round(crop.height * scale)))
    out = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    out.paste(crop.resize(size, Image.LANCZOS), ((SIZE - size[0]) // 2, (SIZE - size[1]) // 2))
    return out


def rgb565(c):
    return (c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3


def unpack565(v):
    r, g, b = v >> 11, v >> 5 & 63, v & 31
    return (r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2)


def dxt3_color(im):
    """DXT3 of an RGBA image: per block the two most distant visible colours as endpoints."""
    out = bytearray()
    px = im.load()
    for by in range(0, SIZE, 4):
        for bx in range(0, SIZE, 4):
            block = [px[bx + i % 4, by + i // 4] for i in range(16)]
            alpha = 0
            for i, p in enumerate(block):
                alpha |= min(15, (p[3] + 8) // 17) << (4 * i)
            seen = [p[:3] for p in block if p[3] > 8] or [(0, 0, 0)]
            c0, c1 = max(((a, b) for a in seen for b in seen),
                          key=lambda ab: sum((x - y) ** 2 for x, y in zip(*ab)))
            e0, e1 = rgb565(c0), rgb565(c1)
            if e0 < e1:
                e0, e1 = e1, e0
            if e0 == e1:      # one colour: index 0 everywhere
                out += struct.pack("<QHHI", alpha, e0, e1, 0)
                continue
            a, b = unpack565(e0), unpack565(e1)
            pal = [a, b, tuple((2 * x + y) / 3 for x, y in zip(a, b)), tuple((x + 2 * y) / 3 for x, y in zip(a, b))]
            idx = 0
            for i, p in enumerate(block):
                best = min(range(4), key=lambda k: sum((p[j] - pal[k][j]) ** 2 for j in range(3)))
                idx |= best << (2 * i)
            out += struct.pack("<QHHI", alpha, e0, e1, idx)
    return bytes(out)


def dxt3(im):
    """DXT3 of a grey+alpha image: endpoints white and black, 4-bit explicit alpha."""
    if im.mode == "RGBA":
        return dxt3_color(im)
    out = bytearray()
    levels = [1.0, 0.0, 2 / 3, 1 / 3]      # indices 0..3 for c0=white, c1=black
    for by in range(0, SIZE, 4):
        for bx in range(0, SIZE, 4):
            alpha = 0
            idx = 0
            for i in range(16):
                g, a = im.getpixel((bx + i % 4, by + i // 4))
                alpha |= min(15, (a + 8) // 17) << (4 * i)
                lum = g / 255
                best = min(range(4), key=lambda k: abs(levels[k] - lum))
                idx |= best << (2 * i)
            out += struct.pack("<QHHI", alpha, 0xFFFF, 0x0000, idx)
    return bytes(out)


def fnv1a(data):
    h = 0x811C9DC5
    for b in data:
        h = ((h ^ b) * 0x01000193) & 0xFFFFFFFF
    return h


def originals(game):
    """(hash, key) of each PC_KEY_* texture's top level, from GLOBALB.BUN's texture pack."""
    d = (Path(game) / "GLOBAL" / "GLOBALB.BUN").read_bytes()
    found = {}

    def walk(o, end):
        while o + 8 <= end:
            cid, size = struct.unpack_from("<II", d, o)
            body = o + 8
            if cid == 0xB3300000:
                pack(body, body + size)
            elif cid & 0x80000000:
                walk(body, body + size)
            o = body + size

    def pack(o, end):
        entries = formats = data = None
        stack = [(o, end)]
        while stack:
            a, b = stack.pop()
            while a + 8 <= b:
                cid, size = struct.unpack_from("<II", d, a)
                if cid & 0x80000000:
                    stack.append((a + 8, a + 8 + size))
                elif cid == 0x33310004:
                    entries = (a + 8, size)
                elif cid == 0x33310005:
                    formats = a + 8
                elif cid == 0x33320002:
                    data = (a + 8 + 0x7F) & ~0x7F
                a += 8 + size
        if not (entries and formats and data):
            return
        base, size = entries
        for i in range(size // 0x7C):
            e = base + i * 0x7C
            name = d[e + 0xC:e + 0x24].split(b"\0")[0].decode("latin1")
            if name not in KEYS:
                continue
            offset = struct.unpack_from("<I", d, e + 0x30)[0]
            width, height = struct.unpack_from("<HH", d, e + 0x44)
            fourcc = d[formats + i * 0x20 + 0x14:formats + i * 0x20 + 0x18]
            if (width, height, fourcc) != (32, 32, b"DXT3"):
                raise SystemExit(f"{name}: {width}x{height} {fourcc}, expected 32x32 DXT3")
            found[name] = (fnv1a(d[data + offset:data + offset + 1024]), KEYS[name])

    walk(0, len(d))
    missing = set(KEYS) - set(found)
    if missing:
        raise SystemExit(f"not found in GLOBALB.BUN: {sorted(missing)}")
    return found


def main():
    args = sys.argv[1:]
    pack = None
    if "--pack" in args:
        i = args.index("--pack")
        pack = pack_textures(args[i + 1])
        del args[i:i + 2]
    sys.argv[1:] = args
    game = sys.argv[1]
    keys = originals(game)
    if pack:
        icons = [[from_pack(pack, b, ps) for b in BUTTONS] for ps in (0, 1)]
    else:
        icons = [[draw(b, ps) for b in BUTTONS] for ps in (0, 1)]
    root = Path(__file__).resolve().parents[1]
    out = root / "android/app/src/main/cpp/pad_icons_data.inc"
    lines = ["// Generated by scripts/make_pad_icons.py: do not edit.",
             "// The menu bar's keyboard key textures (GLOBALB.BUN, 32x32 DXT3) by FNV-1a of their 1024 bytes.",
             "struct PadIconKey {uint32_t hash;uint8_t scan;};",
             "constexpr PadIconKey padIconKeys[]={"]
    for name, (h, scan) in sorted(keys.items()):
        lines.append(f"    {{0x{h:08X}u,0x{scan:02X}}},  // {name}")
    lines.append("};")
    lines.append("// [style: 0 Xbox, 1 PlayStation][GamepadInput::Button] as DXT3 32x32.")
    lines.append(f"alignas(16) constexpr uint8_t padIconData[2][{len(BUTTONS)}][1024]={{")
    for ps in (0, 1):
        lines.append("  {")
        for b, im in zip(BUTTONS, icons[ps]):
            blob = dxt3(im)
            hexed = ",".join(f"0x{x:02x}" for x in blob)
            lines.append(f"    {{{hexed}}},  // {b}")
        lines.append("  },")
    lines.append("};")
    out.write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")
    print(f"{out}: {len(keys)} key textures, {2 * len(BUTTONS)} icons")
    if len(sys.argv) > 2:      # preview: each icon tinted like the game draws it, on a dark bar
        sheet = Image.new("RGBA", (len(BUTTONS) * 40 + 8, 2 * 40 + 8), (60, 45, 20, 255))
        for ps in (0, 1):
            for i, im in enumerate(icons[ps]):
                if im.mode == "RGBA":
                    r, g, b, a = im.split()
                else:
                    g, a = im.split()
                    r = b = g
                tinted = Image.merge("RGBA", (r.point(lambda v: v * 255 // 255), g.point(lambda v: v * 165 // 255),
                                              b.point(lambda v: v * 0), a))
                sheet.alpha_composite(tinted, (8 + i * 40, 8 + ps * 40))
        sheet.resize((sheet.width * 3, sheet.height * 3), Image.NEAREST).save(sys.argv[2])


if __name__ == "__main__":
    main()
