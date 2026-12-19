"""Package the Dice beta and its offline guides. Run after test.sh."""

from hashlib import sha256
import json
from pathlib import Path
import re
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

root = Path(__file__).resolve().parents[1]
release = json.loads((root / "changes.json").read_text())["changes"][0]
name = f"Dice-v{release['version']}-beta"
date = tuple(map(int, release["date"].split("-"))) + (0, 0, 0)
files = [
    "START HERE.txt", "dice.pack", "Dice.pdf", "Dice-Quick-Start.html",
    "Dice-Guide.html", "Dice-Marbles-Map.html", "Dice-Patches.html",
    "TESTING.md", "LICENSE", "NOTICES.md", "manual.md",
]
images = re.findall(r"!\[[^\]]*\]\((pictures/[-\w]+\.png)\)", (root / "manual.md").read_text())
files.extend(sorted(set(images)))
out = root / "dist"
out.mkdir(exist_ok=True)
archive = out / (name + ".zip")
if (root / "dice.pack").read_bytes() != (root / "build/dice.pack").read_bytes():
    raise SystemExit("Build and release pack differ. Check the tested build first.")


def sums(folder, paths):
    return "".join(sha256((folder / f).read_bytes()).hexdigest() + "  " + f + "\n" for f in paths)


(root / "SHA256SUMS").write_text(sums(root, files))
files.append("SHA256SUMS")
with ZipFile(archive, "w") as z:
    for f in files:
        item = ZipInfo(name + "/" + f, date)
        item.external_attr = 0o100644 << 16
        item.compress_type = ZIP_DEFLATED
        z.writestr(item, (root / f).read_bytes())
with ZipFile(archive) as z:
    assert z.testzip() is None and len(z.namelist()) == len(files)
    for f in files:
        assert z.read(name + "/" + f) == (root / f).read_bytes()
(out / "SHA256SUMS").write_text(sums(out, [archive.name]) + sums(root, files[1:7]))
print(archive, archive.stat().st_size)
