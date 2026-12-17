"""Compare full and steady-state screen costs on the same Blackfin simulator."""

from pathlib import Path
import struct
import subprocess as sp
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root))
import build

sys.path.insert(0, str(build.OF / "tools"))
import module_build as cc

work = build.OUT / "host"
work.mkdir(exist_ok=True)
build.recipe("dice", work)
lists = "pickerKnob" in (root / "src/dice_field.h").read_text()
obj = []
for src in [
    root / "tests/dice_display.cpp",
    build.OF / "module/build_r6b_paint.cpp",
    root / "tests/blackfin.s",
]:
    asm = src
    if src.suffix == ".cpp":
        asm = work / (src.stem + ".s")
        sp.check_call(
            [
                cc.tool("bfin-elf-g++"),
                *cc.CXX_FLAGS,
                *(["-DDICE_LISTS"] if lists else []),
                "-I" + str(build.OF / "module"),
                "-fstack-usage",
                "-S",
                src,
                "-o",
                asm,
            ]
        )
    f = work / ("disp-" + src.stem + ".o")
    sp.check_call([cc.tool("bfin-elf-as"), cc.CPU, "-o", f, asm])
    obj.append(f)
exe = work / "dice_display.elf"
sp.check_call(
    [
        cc.tool("bfin-elf-ld"),
        "-e",
        "__start",
        "-Ttext=0x10000",
        "-o",
        exe,
        *obj,
        "--defsym=op1f_card_dice=0x7000",
    ]
)
data = sp.check_output([build.OUT / "simulator/obj/sim/bfin/run", exe])
print(
    "Blackfin cycles per display callback, stock paint helpers, 3 music ticks per frame"
)
print("Screen         full    third  mean(64)  max(64)")
for i, label in enumerate(
    "Rhythm Loop Notes Motion Timing Memory Input Routing Scales Edit Learn Send Beat Shift Confirm Selector MovingSend".split()
):
    cols = struct.unpack_from("<4I", data, i * 16)
    assert 0 < cols[2] <= cols[3] and cols[0] > 0
    if lists:
        # A stable retained page must not regress to a full redraw. Allow
        # the selector to expire and restore the controls during the run.
        if label in (
            "Timing",
            "Memory",
            "Scales",
            "Edit",
            "Learn",
            "Beat",
            "Shift",
            "Confirm",
            "Selector",
        ):
            assert cols[1] < 5_000, (label, cols)
        if label == "Routing":
            assert cols[3] < 5000, (label, cols)
        if label == "MovingSend":
            assert cols[2] < 80000, (label, cols)
    print(f"{label:10}", *(f"{c:8}" for c in cols))
print("Hold peaks       full     down    chord      cue  release   steady")
for i, label in enumerate(("T1 orange", "T2 blue", "T2 orange")):
    *cols, action, _ = struct.unpack_from("<8I", data, (68 + i * 8) * 4)
    print(f"{label:10}", *(f"{c:8}" for c in cols))
    assert action == 1 and all(cols), (label, action, cols)
    # Crossing two seconds should only repaint the caption. Adding/removing
    # a key from a chord should leave the panel alone.
    full, down, chord, cue, release, steady = cols
    assert max(chord, steady) < 5_000 and cue < full // 3, (label, cols)
    if i:
        assert max(down, release) < full // 2, (label, cols)
print("Drum screen      full   steady   peak after first two frames")
for i, label in enumerate(["Expression", "Kit route", "Kit loop", "Kit input", "Kit shift"]):
    cols = struct.unpack_from("<3I", data, (96 + i * 3) * 4)
    print(f"{label:10}", *(f"{c:8}" for c in cols))
    assert 0 < cols[1] <= cols[2] < 5000 and cols[0] > 0

print("Shift + ochre    mean turn redraw   max redraw   max knob callback")
for i, label in enumerate(["Synth", "Drum"]):
    total, high, turn, bad = struct.unpack_from("<4I", data, (112 + i * 4) * 4)
    assert not bad and 0 < total // 28 <= high and turn > 0, (label, total, high, turn, bad)
    print(f"{label:10} {total//28:15} {high:12} {turn:19}")
    assert high < 350000 and turn < 2000, (label, high, turn)

print("Quick load   click peak    frame peak    frame mean (simulated file, no drawing)")
for i, label in enumerate(["Synth", "Drum"]):
    press, high, total, bad = struct.unpack_from("<4I", data, (120 + i * 4) * 4)
    print(f"{label:10} {press:10} {high:13} {total//32:13}")
    assert not bad and 0 < total // 32 <= high and press > 0, (label, bad)

print("Roll, 3 parts + HOLD + Y    full   retained mean   retained peak")
for i, name in enumerate(("Synth", "Drum")):
    full,total,peak,count,bad = struct.unpack_from("<5I",data,(128+8*i)*4)
    assert not bad and count == 1021 and 0 < total//count <= peak
    assert full < 680000 and total//count < 50000 and peak < 125000, (name,full,total//count,peak)
    print(f"{name:22} {full:10} {total//count:12} {peak:14}")
