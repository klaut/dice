"""Build Dice from pinned sources. No device or stock files."""

import hashlib
import json
import os
import subprocess as sp
import sys
import tempfile
from pathlib import Path

import dice_data

ROOT = Path(__file__).resolve().parent
OF = Path(os.environ.get("OPEN_FIELD", ROOT / "vendor/open-field")).resolve()
MI = ROOT / "vendor/eurorack"
OUT = ROOT / "build"
SDK_RELEASES = {
    "4c3f408cb63a356295971354ff3aa857a8bae1c3": (76, "0.50"),
    "a5d46203dd5187777137c0f19181d7e1fa56fecb": (77, "0.51"),
    "789ebd1231be9c07b0d95767aa5393101bf393ae": (79, "0.52"),
    "8d344622a32afdff0f9839d565d50fd87c120534": (81, "0.53"),
    # The updated installer and pack tools use the same released base.
    "fe8798b72abfe8eb54187adfa84e8b64581f657d": (81, "0.53"),
    # 0.54 release and the installer with Twine24 in Synths and Dice in Beta.
    "597f77f4b7b68a01ebd33bc182ddbd01a482eba3": (82, "0.54"),
    "9328c93ce66992c788d198e51949fb460acd4a22": (82, "0.54"),
}
MI_REV = "f4cfa7697095a28d292bff758beb51deb49b5a86"
ST_REV = "e3bd7c9cc00e4364166f9905c0509b6ffd0535ec"
XY_REV = "f10f6bdc397b2766bb02ee68041687fcc478bdd1"
# Label, maximum and starting value. Minimum is zero except for the 1-based model selector.
PACKS = {
    "dice": (
        "sequencer",
        "DEJA VU",
        [("deja vu", 100, 32), ("length", 16, 8), ("rhythm", 2, 1), ("notes", 2, 1)],
    ),
}


def verify(repo, expected):
    if (
        sp.check_output(["git", "rev-parse", "HEAD"], cwd=repo, text=True).strip()
        != expected
    ):
        raise RuntimeError(f"{repo}: expected {expected}")
    sp.run(["git", "diff", "--quiet", "HEAD", "--"], cwd=repo, check=True)


def tables():
    values = [round((i/50)**2 * 16777216) for i in range(51)]
    (OUT / "tables.h").write_text("static const int probability[] = {" +
                                 ",".join(map(str,values)) + "};\n")


def recipe(name, folder):
    kind, title, knobs = PACKS[name]
    ask = {"kind": kind, "name": name, "shown": "visible"}
    ask.update(tick="tick", key="key_event", run="run_event", synth_only=False,
               all_midi=True, octave=None, playing=None)
    card = {
        "level": 10,
        "frame": "draw",
        "pick": None,
        "pictures": False,
        "input": "knob" if kind != "engine" else None,
        "asks": [ask],
    }
    card["folders"] = [{"shown": False}]
    card["asks"].append({
        "kind": "lfo", "name": "dice send", "drum": True, "shown": None,
        "wave": "dice_wave", "cycles": 1200,
    })
    card["asks"].append({
        "kind": "options", "name": name, "changed": None,
        "options": [{"name": "Display", "choices": ["Classic", "Visual"], "first": 0}],
    })
    src = folder / (name + ".cpp")
    asm = folder / (name + "_card.s")
    specs = "".join(f'{{"{k}", {m}, {v}}},' for k, m, v in knobs)
    src.write_text(f'''#include "build_r6e_card.h"
#include "../../src/{name}.h"
#define CARD op1f_card_{name}
#define DSP {name}
#define TITLE "{name.upper()}    /    {title}"
#define KIND_{kind.upper()}
#define MULTI 0
static const struct Knob {{const char* label; int top, start;}} knobs[] = {{{specs}}};
#include "../../src/field.h"
''')
    data = {
        "name": name,
        "version": 21,
        "interface": 1,
        "build": "build_mi_" + name,
        "sources": [str(src), str(asm)],
        "sum": True,
        "card": card,
    }
    path = folder / (name + ".json")
    path.write_text(json.dumps(data, indent=2))
    return path, asm


def build():
    sdk = sp.check_output(["git", "rev-parse", "HEAD"], cwd=OF, text=True).strip()
    if sdk not in SDK_RELEASES:
        raise RuntimeError("Select a pinned Open Field SDK from SDK_RELEASES")
    for repo, rev in [
        (OF, sdk),
        (OF / "open-xy", XY_REV),
        (MI, MI_REV),
        (MI / "stmlib", ST_REV),
    ]:
        verify(repo, rev)
    sys.path.insert(0, str(OF / "tools"))
    import pack_build

    base = (OF / "builder/base.pack").read_bytes()
    manifest = json.loads((OF / "builder/base-pack.json").read_text())
    if (
        (manifest["version"], manifest["release"]) != SDK_RELEASES[sdk]
        or len(base) != manifest["bytes"]
        or hashlib.sha256(base).hexdigest() != manifest["sha256"]
    ):
        raise RuntimeError("The base must match the pinned SDK release")
    header = pack_build.parse(base)[0]
    exports = dict(header["lists"]["exports"])
    OUT.mkdir(exist_ok=True)
    tables()
    dice_data.generate(MI, OUT)

    def pack(*args):
        return sp.check_output(
            [sys.executable, "-I", "tools/pack_build.py", *args], cwd=OF, text=True
        )

    with tempfile.TemporaryDirectory(dir=OUT) as td:
        folder = Path(td)
        recipes = []
        for name in PACKS:
            path, asm = recipe(name, folder)
            pack("card", "--recipe", path, "--out", asm)
            recipes.extend(["--recipe", path])
        log = pack(
            "build3",
            *recipes,
            "--profile",
            "profiles/op1f-1.7.3.json",
            "--build-dir",
            folder,
            "--out-dir",
            folder,
        )
        for line in log.splitlines():
            if line.startswith("wrote "):
                print(line.split("/")[-1])
        for name in PACKS:
            file = folder / (name + ".pack")
            meta = pack_build.parse(file.read_bytes())[0]
            if (
                meta["name"] != name
                or meta["entries"]
                or meta["os_id"] != header["os_id"]
            ):
                raise RuntimeError(
                    f"Unexpected pack identity or patch request in {name}"
                )
            missing = [
                key
                for key, needed in meta["lists"]["imports"]
                if needed and key not in exports
            ]
            if missing:
                raise RuntimeError(f"Missing base exports for {name}: {missing}")
            options = pack_build.ask_tables(file.read_bytes())[-1]
            if (options[0] != 10 or options[4] is not None or
                    options[3][4]["options"] != [("Display", 1, 2, 0, 0, ["Classic", "Visual"])]):
                raise RuntimeError("Expected a pack Display option starting in Classic")
            info = pack("check", "--pack", file)
            count = 3
            if f"{count} ask(s): {PACKS[name][0]} '{name}'" not in info:
                raise RuntimeError(f"Unexpected pack registration for {name}")
            if name == "dice" and ("lfo layer 'dice send'" not in info or
                                   "op1f_wave_1" not in info or "op1f_layer_start" not in info):
                raise RuntimeError("Missing Dice Send layer")
            if name == "dice" and ("synth only" in info or "op1f_note_at_drum_1" not in info):
                raise RuntimeError("Missing Drum sequencer or per-hit tuning")
            (OUT / (name + ".txt")).write_text(info)
            (folder / (name + ".cpp.s")).replace(OUT / (name + ".s"))
            file.replace(OUT / file.name)
    checks = "".join(
        hashlib.sha256((OUT / (k + ".pack")).read_bytes()).hexdigest()
        + "  "
        + k
        + ".pack\n"
        for k in PACKS
    )
    (OUT / "SHA256SUMS").write_text(checks)


if __name__ == "__main__":
    build()
