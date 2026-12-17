"""Generate fixed-point Marbles resources without copying the embedded drivers."""

import math
import re


def generate(mi, out):
    src = mi / "marbles"
    data = (src / "resources.cc").read_text()
    t = (src / "random/t_generator.cc").read_text()
    settings = (src / "settings.cc").read_text()

    def section(text, name):
        return text.split(name, 1)[1].split("= {", 1)[1].split("};", 1)[0]

    def emit(f, ctype, name, items, width=16):
        f.write(f"static const {ctype} {name}[] = {{\n")
        for i in range(0, len(items), width):
            f.write("  " + ", ".join(map(str, items[i : i + width])) + ",\n")
        f.write("};\n")

    with (out / "dice_data.h").open("w") as f:
        f.write("// Derived from Emilie Gillet's Marbles. See NOTICES.md.\n")
        tables = []
        for b in range(5):
            for s in range(9):
                samples = [
                    float(v)
                    for v in section(data, f"dist_icdf_{b}_{s}[]").split(",")
                    if v.strip()
                ]
                assert len(samples) == 387
                tables.extend(round(32767 * v) for v in samples)
        emit(f, "unsigned short", "icdf", tables)
        for sym, name in [
            ("divider_patterns", "bursts"),
            ("fixed_divider_patterns", "ratios"),
        ]:
            nums = list(map(int, re.findall(r"\d+", section(t, "::" + sym + "["))))
            assert len(nums) == 85
            # Number of pulses on each side per pattern, exact numerator,
            # denominator and period. Preserve the original asymmetric pairs.
            emit(f, "unsigned char", name, nums, 5)
        pat = list(map(int, re.findall(r"\d+", section(t, "::drum_patterns["))))
        assert len(pat) == 144
        emit(f, "unsigned char", "drums", pat, 8)
        scales = re.findall(
            r"1\.0f,\s*(\d+),\s*\{([^{}]*(?:\{[^}]+\}[^{}]*)*)\}",
            section(settings, "preset_scales[6]"),
        )
        assert len(scales) == 6
        f.write("static const Tuning originals[] = {\n")
        for size, text in scales:
            pairs = re.findall(r"\{\s*([\d\.]+)f,\s*(\d+)\s*\}", text)
            assert len(pairs) == int(size)
            cents = ",".join(str(round(float(x) * 1200)) for x, _ in pairs)
            weights = ",".join(w for _, w in pairs)
            f.write("  {" + size + ",{" + cents + "},{" + weights + "}},\n")
        f.write("};\n")
        emit(
            f,
            "unsigned short",
            "rateFactors",
            [round(4096 * 2 ** (i / 128)) for i in range(-384, 385)],
        )
        emit(
            f,
            "unsigned short",
            "glide",
            [round(256 * 0.25 * 2 ** (j * 7 / 50)) for j in range(51)],
        )
        emit(
            f,
            "unsigned short",
            "cosine",
            [round(16384 * (1 - math.cos(math.pi * i / 128))) for i in range(129)],
        )
