"""Recover the flat RomFS from a locally prepared N7 build."""
import hashlib
import json
from pathlib import Path
import struct
import sys

root = Path(__file__).resolve().parent
manifest = json.loads((root / "resources.json").read_text())
if len(sys.argv) != 2:
    sys.exit("Usage: python resources.py path/to/your/N7.3dsx")
dest = root / "preview"
if dest.exists():
    sys.exit("Keep your existing preview folder safe. Use a clean checkout.")
with open(sys.argv[1], "rb") as f:
    header = f.read(44)
    if header[:4] != b"3DSX" or len(header) != 44 or int.from_bytes(header[4:6],"little") != 44:
        sys.exit("Expected an extended 3DSX header")
    base = struct.unpack_from("<I", header, 40)[0]
    f.seek(base)
    size, _, _, _, _, _, _, table, length, data = struct.unpack("<10I", f.read(40))
    if size != 40 or length > 65536 or table + length > data:
        sys.exit("Unsupported RomFS layout")
    f.seek(base + table)
    meta = f.read(length)
    pos = 0
    files = {}
    while pos < length:
        parent, _, offset, count, _, n = struct.unpack_from("<IIQQII", meta, pos)
        name = meta[pos+32:pos+32+n].decode("utf-16le")
        if parent or name not in manifest or name in files or not name.isalnum() or count != manifest[name][0]:
            sys.exit("Wrong resource set")
        files[name] = (base + data + offset, count)
        pos += 32 + ((n+3) & ~3)
    if files.keys() != manifest.keys():
        sys.exit("Incomplete N7 resource set")
    def read(name):
        start, count = files[name]
        f.seek(start)
        blob = f.read(count)
        if hashlib.sha256(blob).hexdigest() != manifest[name][1]:
            sys.exit("Resource mismatch for " + name)
        return blob
    for name in files:
        read(name)
    dest.mkdir()
    for name in files:
        (dest / name).write_bytes(read(name))
    print("Verified and recovered", len(files), "resources")
