"""Packaging integration: pass the checksum-pinned public stock ZIP as argv[1]."""
import hashlib
import importlib.util
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

script = Path(__file__).resolve().parents[1] / "et9_stock_platform.py"
spec = importlib.util.spec_from_file_location("platform_packager", script)
platform = importlib.util.module_from_spec(spec)
spec.loader.exec_module(platform)
stock_zip = Path(sys.argv[1]).resolve()
with zipfile.ZipFile(stock_zip) as archive:
    stock = archive.read(next(n for n in archive.namelist() if n.endswith(".pkgtb")))
assert hashlib.sha256(stock).hexdigest() == platform.IMAGE_SHA256
tree, total = platform.decode(stock)
bootfs, _ = platform.payload(stock, tree, total, "bootfs")
rootfs, _ = platform.payload(stock, tree, total, "rootfs")
with tempfile.TemporaryDirectory() as work:
    work = Path(work)
    source = work / "rootfs.img"
    source.write_bytes(rootfs)
    args = [sys.executable, str(script), "--images", str(work / "images"),
            "--rootfs", str(source), "--stock-zip", str(stock_zip)]
    subprocess.run(args, check=True, stdout=subprocess.DEVNULL)
    output = work / "images/et8pro-stock-platform/ET8PRO-experimental_nand_squashfs.pkgtb"
    result = output.read_bytes()
    final_tree, final_total = platform.decode(result)
    assert platform.payload(result, final_tree, final_total, "bootfs")[0] == bootfs
    final_rootfs, _ = platform.payload(result, final_tree, final_total, "rootfs")
    assert final_rootfs[:4] == b"hsqs"
    assert source.read_bytes() == rootfs
    assert list(output.parent.iterdir()) == [output]
    source.write_bytes(b"not a filesystem")
    failure = subprocess.run(args, capture_output=True)
    assert failure.returncode != 0
    assert output.read_bytes() == result
    source.unlink()
    source.symlink_to(output)
    assert subprocess.run(args, capture_output=True).returncode != 0
print("Raw rootfs packaging passed: stock bootfs, source preservation, no loader, invalid input rejection")
