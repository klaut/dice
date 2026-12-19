"""Optional Blackfin simulator timing, after python3 build.py."""

from pathlib import Path
import struct
import hashlib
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
switches = "--switch" in sys.argv
if switches:
    sys.argv.remove("--switch")
driver = "dice_switch_cpu" if switches else "dice_cpu"
steps = "--steps" in sys.argv
if steps:
    sys.argv.remove("--steps")
    driver = "dice_steps_cpu"
three = "--three" in sys.argv
if three:
    sys.argv.remove("--three")
    driver = "dice_three_cpu"
asm = work / (driver + ".s")
sp.check_call(
    [
        cc.tool("bfin-elf-g++"),
        *cc.CXX_FLAGS,
        "-I" + str(build.OF / "module"),
        "-fstack-usage",
        "-S",
        root / "tests" / (driver + ".cpp"),
        "-o",
        asm,
    ]
)
objects = []
entry = work / "dice-start.s"
size = 1920 + 11 * 7 * 6 * 4
entry.write_text((root / "tests/blackfin.s").read_text().replace("1920, 0", f"{size}, 0"))
for f in [asm, entry]:
    obj = work / (f.stem + ".o")
    sp.check_call([cc.tool("bfin-elf-as"), cc.CPU, "-o", obj, f])
    objects.append(obj)
unused = [
    "card_dice",
    "extra_join",
    "extra_state",
    "riding",
    "layer_start",
    "layer_end",
    "page_stand_in",
    "page_hold",
    "option",
    "paint_line",
    "paint_box",
    "paint_text",
    "read",
    "write",
]
exe = work / (driver + ".elf")
sp.check_call(
    [
        cc.tool("bfin-elf-ld"),
        "-e",
        "__start",
        "-Ttext=0x10000",
        "-o",
        exe,
        *objects,
        *["--defsym=op1f_" + s + "=0" for s in unused],
    ]
)
sim = sys.argv[1] if len(sys.argv) > 1 else build.OUT / "simulator/obj/sim/bfin/run"
data = sp.check_output([sim, exe])
assert len(data) == size
print("Simulated cycles per tick, no synthesis, display, disk or queue cost")
if three:
    for i,label in enumerate(("Tresillo", "Ratios", "Pitch", "PulseLive")):
        total,peak,n,attack,a,b,c,stream=struct.unpack_from("<8I",data,40*i)
        print(label, "avg",total//3072,"peak",peak,"attack",attack//max(1,n),
              "between",(total-attack)//(3072-n),"notes",a,b,c,hex(stream))
        assert min(a,b,c) and peak and stream
        # v20 gates, pitches, bends, routes and roll markers on every tick.
        assert stream == (0x17b21505,0x1bf3b2c5,0xb02fc675,0xbfe36605)[i]
        if i != 1:
            assert (a,b,c) == (24,64,16)
    sys.exit(0)
if steps:
    print("Rhythm Mode Steps mean peak state")
    for k in range(36):
        avg, peak, state = struct.unpack_from("<3I",data,k*12)
        assert 0 < avg <= peak and state
        print(k//6+1, ["Together","Mirror","Tilt"][(k//2)%3],
              ["Original","Shared"][k%2], avg,peak,hex(state))
    sys.exit(0)
if switches:
    labels = ["Coin", "Bursts", "Drums", "Separate", "Ratios", "Rests",
              "Backbeat", "Offbeat", "Tresillo", "Five", "Seven"]
    print("Host mode restart_peak switch_peak prepare_peak long_prepare_peak between_mean")
    for i in range(22):
        start, swap, prep, long_prep, total, bad, ticks = struct.unpack_from("<7I", data, i*28)
        print("Drum" if i>=11 else "Synth", labels[i%11], start, swap, prep, long_prep, total//ticks)
        assert not bad and ticks==64*47*4 and min(start,swap,prep)>0, (i,bad,ticks)
    sys.exit(0)
labels = [
    "default",
    "Coin toss",
    "Bursts",
    "Drums",
    "Separate",
    "Ratios",
    "Rests",
    "Bursts Free with Rate modulation",
    "Ratios Free with Rate modulation",
]
end = len(labels) * 8
for label, (avg, peak) in zip(labels, struct.iter_unpack("<II", data[:end])):
    print(label, avg, peak)
    assert 0 < avg <= peak
# Measured with the same driver on Dice v3, including the RNG and X/Y histories.
expected = (
    0xE4855941,
    0xE3C1AA1C,
    0x2B9DB70A,
    0xFD74D231,
    0x8A0E5103,
    0x84C639AF,
    0x4ABA3A24,
)
if struct.unpack_from("<7I", data, end) != expected:
    raise RuntimeError("Generator state differs from the Dice v3 simulator runs")
print("All seven Field-clock generator states match v3.")
if struct.unpack_from("<2I", data, end + 28) != (0x00BFFB54, 0xF2D86E5D):
    raise RuntimeError("Free clock generator state differs from earlier v6")
print("Both Free clock generator states match the preceding v6 build.")
synth, fx, changed = struct.unpack_from("<3I", data, 108)
assert not changed and 0 < synth <= 1200 and 0 < fx <= 1200
print("Send wave peak per block, synth", synth, "FX", fx)
assert struct.unpack_from("<2I", data, 124) == (0x6BC2B1C4, 6706)
print("All 6,748 Send calls match the earlier v6 knob values and movement count.")
seed, fingerprint, mask = 27, 2166136261, 0xFFFFFFFF
for i in range(65536):
    seed = (seed * 1664525 + 1013904223) & mask
    d = i if i < 32768 else seed >> (i & 31)
    if not (i & 1):
        seed = (seed * 1664525 + 1013904223) & mask
    n = mask if i & 1 else seed
    fingerprint = ((fingerprint ^ (n // d if d else 0)) * 16777619) & mask
assert struct.unpack_from("<I", data, 120)[0] == fingerprint
print("65,536 Blackfin divisions match integer arithmetic.")
assert struct.unpack_from("<3I", data, 33 * 4) == (1, 35, 1)
phrase = [(63, 48, 72), (67, 43, 79), (65, 51, 70), (58, 51, 72)]
expected_notes = [
    note | (route << 8) for chord in phrase * 2 for note, route in zip(chord, [1, 3, 4])
]
assert list(struct.unpack_from("<24I", data, 36 * 4)) == expected_notes
assert struct.unpack_from("<I", data, 60 * 4) == (1,)
print("Saved pattern, 24 notes on the expected routes, Send settings and stop passed.")
avg, peak, wave, stream, moving, recall, swapped = struct.unpack_from("<7I", data, 61 * 4)
print("Trio 32 loops, average", avg, "peak", peak, "Send peak", wave, "live recall", recall)
# Do not lose the savings of the previous v7, including recall on beat 129.
assert 0 < avg <= 1355 and avg <= peak <= 6150 and 0 < wave <= 234 and 0 < recall <= 6433
assert (stream, moving, swapped) == (0x4519F740, 11867, 1)
print("12,288 Trio ticks match the first v7 notes, routes, gate lengths and grey movement.")
assert struct.unpack_from("<4I", data, 68 * 4) == (1, 1, 1, 1)
print("Saved pattern passed late recall, immediate key, first chord and release on Blackfin.")
hits = struct.unpack_from("<8I", data, 72 * 4)
busy_peak, stopped = struct.unpack_from("<2I", data, 80 * 4)
assert hits == (7, 3, 3, 1, 1, 7, 3, 7) and stopped and 0 < busy_peak <= 6150
print("Trio under simulated pressure, expected parts and clean stop, peak", busy_peak)

for i, name in enumerate(("grey", "pitch", "fast grey", "fast pitch", "stock FX", "stock FX unison")):
    avg, peak, wave, stream, sounding, moves = struct.unpack_from("<6I", data, (82 + 6 * i) * 4)
    print("Share Y", name, "average", avg, "peak", peak, "Send peak", wave,
          "events", hex(stream), "sounding", sounding, "moves", moves)
    assert (stream, sounding, moves) == (
        (0xC3E6249C, 18432, 11867), (0xCCF8453E, 18432, 0),
        (0x79C53261, 17921, 12071), (0xDB41E888, 17921, 0),
        (0x4379A34E, 18432, 11867), (0x0293C7B0, 12803, 12071),
    )[i]
    assert 0 < avg < peak < 6150 and 0 < wave <= (302 if i >= 4 else 234)

for i, name in enumerate(("FX", "fast FX", "pitch", "fast pitch")):
    avg, peak, wave, stream, sounding, moves = struct.unpack_from("<6I", data, (118 + 6 * i) * 4)
    print("Keys 3 parts, Y", name, "average", avg, "peak", peak, "Send peak", wave, "notes", hex(stream))
    assert struct.unpack_from("<I", data, (142 + i) * 4)[0] == 0x91
    assert stream == (0xB93574C2, 0xA3EE8C90, 0x59ACC0CD, 0xF77DA720)[i]
    assert 0 < avg < peak < 6150 and 0 < wave <= 302 and sounding and bool(moves) == (i < 2)

assert struct.unpack_from("<3I", data, 152 * 4) == (1, 1, 1)
for i, size in enumerate((3, 24, 128)):
    press, release = struct.unpack_from("<2I", data, (146 + i * 2) * 4)
    print("Hold", size, "keys, peak press", press, "release", release)
    assert press and release

names = ["Backbeat", "Offbeat", "Tresillo", "Five", "Seven"]
modes = ["Keys pitch", "Keys unison", "Keys FX", "Random pitch", "Random FX",
         "Keys t bias", "Free rate", "Random Steps"]
# Pre-optimization v14 output, in the order of names and modes above.
# Covers note start, gate, pitch bend, Y curve and FX movement on every tick.
beat_output = [
    (0x4cf7e53b, 0x416d6e2f, 0x5c786e64, 0x291cdfeb,
     0x140702fa, 0x6f1d7e08, 0x883794c8, 0xde61ebab),
    (0x2b0cd3b2, 0xbd47b3ff, 0x7cfdc38b, 0xa042bc82,
     0xbb4246eb, 0x7e7fe503, 0xc6895b80, 0x81614c00),
    (0x38665f7d, 0x4801076a, 0x7744b470, 0xe9b2ae59,
     0x701d7c1b, 0x8ce36c4d, 0xf4639507, 0x1bce740d),
    (0x163980fb, 0xc00e8211, 0xc441dfdb, 0x31e53288,
     0xba1af821, 0x10e2923d, 0x1f7d9f44, 0xf444e22a),
    (0x41ad0cb0, 0x80ce899d, 0xda56c4a0, 0xeb81f32b,
     0x4febe9b7, 0x14ad0c19, 0x74865e63, 0xbc06fa62),
]
# Maximum over the five beats in each scenario before this pass.
# Regression limits for this driver only, not a hardware CPU budget.
beat_peaks = (3667, 5039, 4500, 5600, 6412, 4559, 6748, 6904)
for bank, name in enumerate(names):
    for i, mode in enumerate(modes):
        row = struct.unpack_from("<8I", data, 640 + (bank * 8 + i) * 32)
        avg, peak, send, stream, active, moves, y, stopped = row
        print("Beat", name, mode, "avg", avg, "peak", peak, "Send", send, "events", hex(stream))
        assert active == 7 and stopped == 1 and y and bool(moves) == (i in [2, 4]), row
        assert 0 < avg <= peak <= beat_peaks[i] and 0 < send <= 302, row
        assert stream == beat_output[bank][i], (name, mode, hex(stream))

kit_streams = hashlib.sha256()
stepped_streams = hashlib.sha256()
wide_streams = hashlib.sha256()
for j, name in enumerate(labels[1:7] + names):
    for i, setup in enumerate(("Accents", "Mixed", "MixedFX", "FreeRate",
                               "SteppedFX", "SharedPad", "SpreadFX")):
        avg, peak, wave, stream, active, stopped = struct.unpack_from(
            "<6I", data, 1920 + (7 * j + i) * 24)
        print("Kit", name, setup, "avg", avg, "peak", peak, "Send", wave, "events", hex(stream))
        # Main has first choice when the two rows hit a shared pad together.
        required = 3 if i == 5 else 7
        assert active & required == required, (name, setup, active)
        assert stopped and 0 < avg <= peak < 5000 and 0 < wave < 350, (name, setup, peak, wave)
        group = kit_streams if i < 4 else stepped_streams if i < 6 else wide_streams
        group.update(struct.pack("<I", stream))
assert wide_streams.hexdigest() == "aba41844f2d6dae43ef4055384215153d69b611e256373d2128a3df91cce6beb"
print("All 11 off-centre X and Y streams match the previous v16 kit build.")
assert stepped_streams.hexdigest() == "2895693b68d5e631616a5a020b9b419b98b0847e2786bf4d0d9cae6a3e48c2c6"
print("All 22 quantized Y streams match the previous v16 kit build.")
# Per-tick gates, notes, drum tuning, X decisions and FX values from the
# first v16 simulator, before optimizing the gate and silent tick paths.
assert kit_streams.hexdigest() == "56c74bb28bfbdaa3a693d7e8caa02d10714d0d3b867279b07f1e268e05e9a01e"
print("All 44 Drum streams match the first v16 build.")
