"""Copies the sources of the viewer into a folder for publishing.

    python -B tools/export_open_source.py DESTINATION [--check]

Only text goes there: sources, tests and the generator of the looks. No program, no
table, no picture, no weights, and nothing that names a computer or its owner. In the
folder above the destination's "src" SOURCE_MANIFEST_SHA256.txt is brought up to date;
lines about files of others are kept as they are.
"""
import hashlib
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FILES = ["build.py", "self_test.bat", "contracts_readonly/fm2006_3d_shm.h", "contracts_readonly/SHA256SUMS.txt", "game_mode/pixel25d_extra.h",
         "tests/test_main.cpp", "tests/test_juice.h", "tests/test_retro.h", "tests/test_v23.h", "tests/test_eras.h", "tests/fake_fm.cpp", "tests/stage.cpp", "tests/dev_sheet.cpp",
         "tools/build_player_traits.py", "tools/face_net.py", "tools/train_face_net.py", "tools/tune_face_net.py", "tools/build_leaders.py", "tools/face_labels.csv", "tools/face_labels_retro.csv", "tools/face_labels_1999.csv", "tools/nations.csv", "tools/make_showcase.py", "tools/export_open_source.py"]
RENAMED = {"tools/release/OPEN_SOURCE.md": "README.md", "tools/release/OPEN_SOURCE_LICENSE.txt": "LICENSE_CC0.txt"}
LEAKS = [rb"[A-Za-z]:[\\/]{1,2}Users[\\/]", rb"(?i)Downloads[\\/]{1,2}FM2006", rb"(?i)Music[\\/]{1,2}Football", rb"\.ge" + rb"mini", rb"anti" + rb"gravity", rb"AppData[\\/]", rb"[\w.+-]{3,40}@[\w-]{2,30}\.(?:com|net|org|ru|ua)"]


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


def main():
    flags = [a for a in sys.argv[1:] if a.startswith("--")]
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(args) != 1 or set(flags) - {"--check"}:
        print(__doc__)
        return 2
    out = os.path.abspath(args[0])
    names = {f: f for f in FILES} | {"src/" + f: "src/" + f for f in sorted(os.listdir(os.path.join(ROOT, "src")))} | RENAMED
    files, leaks = {}, []
    for src, dst in names.items():
        with open(os.path.join(ROOT, src), "rb") as f:
            data = f.read()
        data.decode("utf-8")  # text only
        leaks += [f"{src}: {m.group(0)[:60]!r}" for p in LEAKS for m in re.finditer(p, data)]
        files[dst] = data
    if leaks:
        print("\n".join(["Nothing was copied, local traces:"] + leaks))
        return 1
    there = {}
    for folder, _, found in os.walk(out):
        for f in found:
            p = os.path.join(folder, f)
            there[os.path.relpath(p, out).replace(os.sep, "/")] = p
    strange = sorted(set(there) - set(files))
    changed = sorted(n for n, d in files.items() if n not in there or open(there[n], "rb").read() != d)
    print(f"  {len(files)} files, local_path_leaks=0, {len(changed)} new or changed" + (f", not ours: {strange}" if strange else ""))
    if "--check" in flags:
        return 0
    for n in changed:
        p = os.path.join(out, n.replace("/", os.sep))
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, "wb") as f:
            f.write(files[n])
    top = os.path.dirname(os.path.dirname(out))
    manifest = os.path.join(top, "SOURCE_MANIFEST_SHA256.txt")
    if os.path.isfile(manifest):
        prefix = os.path.relpath(out, top).replace(os.sep, "/") + "/"
        with open(manifest, "rb") as f:
            raw = f.read()
        end = b"\r\n" if b"\r\n" in raw else b"\n"
        lines = [x for x in raw.decode("ascii").splitlines() if x and not x[66:].startswith(prefix)]
        lines += [f"{sha(d)}  {prefix}{n}" for n, d in files.items()]
        lines.sort(key=lambda x: x[66:].lower())
        with open(manifest, "wb") as f:
            f.write(end.join(x.encode("ascii") for x in lines) + end)
        print(f"  manifest: {len(lines)} lines")
    return 0


if __name__ == "__main__":
    sys.exit(main())
