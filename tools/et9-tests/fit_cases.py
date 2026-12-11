"""Regression cases from independent review; no device/image writes."""
import copy
import ctypes
import importlib.util
from pathlib import Path
import struct
import sys
repo = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("platform", repo / "tools/et9_stock_platform.py")
platform = importlib.util.module_from_spec(spec); spec.loader.exec_module(platform)
raw = Path(sys.argv[1]).read_bytes(); original, total = platform.decode(raw)
bootfs, _ = platform.payload(raw, original, total, "bootfs")
lib = ctypes.CDLL(sys.argv[2]); check = lib.et8pro_check_pkgtb_boardid
check.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_char_p]; check.restype = ctypes.c_int

def prefix(tree):
    metadata = platform.encode(tree)
    return metadata + b"\0" * (-len(metadata) % 4) + bootfs[:65536]

def expect(tree, result):
    data = prefix(tree)
    assert check(data, len(data), b"ET8PRO") == result

expect(original, 1)
secure = copy.deepcopy(original); secure["props"]["description"] = b"ET8PRO_sec\0"; expect(secure, 2)
wrong = copy.deepcopy(original); wrong["props"]["description"] = b"ET8PRO_sec_extra\0"; expect(wrong, -1)
moved = copy.deepcopy(original); desc = moved["props"].pop("description"); moved["props"]["description"] = desc; expect(moved, 1)
duplicate = copy.deepcopy(original); images = platform.child(duplicate, "images")
boot = platform.child(images, next(n["name"] for n in images["children"] if n["props"].get("description") == b"bootfs\0"))
key = "data-offset" if "data-offset" in boot["props"] else "data-position"
value = boot["props"].pop(key)
images["children"].append({"name": boot["name"], "props": {key: value}, "children": []}); expect(duplicate, -1)
invalid = bytearray(prefix(original)); invalid[16:20] = struct.pack(">I", 0xfffffff8)
data = bytes(invalid); assert check(data, len(data), b"ET8PRO") == -1
print("FIT review regressions: secure name, moved description, duplicate nodes and reservation bounds passed")
