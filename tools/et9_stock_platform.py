#!/usr/bin/env python3
"""Package experimental Merlin userspace with the pinned stock ET9 platform.

The stock bootfs (kernel, DTBs, ATF, U-Boot) remains byte-identical. Kernel
modules, radio firmware/board data, PHY firmware and matching radio tools are
copied as a set from the same public ASUS image. No loader image is emitted.
This prepares test artifacts only; it does not establish flash safety.
"""
import argparse
import copy
import hashlib
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import zipfile

URL = "https://dlcdnets.asus.com/pub/ASUS/wireless/ZenWiFi_ET9/FW_ZenWiFi_ET9_300438825307.zip"
IMAGE_SHA256 = "4263ce7c6101824d08e1fee5aabbc777d122922e37e74c77b7337501fa773497"
PLATFORM = ("lib/modules", "rom/etc/wlan", "rom/etc/fw", "rom/etc/96756GW",
            "rom/etc/init.d/bcm-base-drivers.sh", "rom/etc/init.d/bcm-wlan-drivers.sh",
            "rom/etc/init.d/hndnvram.sh", "lib/libethctl.so", "lib/libethswctl.so",
            "lib/libarcher.so", "lib/libwlcsm.so", "lib/libbcm_flashutil.so",
            "lib/libbcm_boardctl.so", "lib/libbcm_util.so", "lib/libsys_util.so",
            "lib/libgen_util.so", "lib/libnvram.so")
TOOLS = ("wl", "dhd", "ethctl", "ethswctl", "archerctl", "bcm_bootstate",
         "bcm_flasher", "wlconf", "wlceventd", "nvram", "envram", "envrams", "wlaffinity")
PATH_DIRS = ("usr/sbin", "usr/bin", "sbin", "bin")


def align(value):
    return (value + 3) & ~3


def decode(data):
    if len(data) < 40:
        raise ValueError("Short FIT header")
    magic, total, begin, strings, reservation, version, compatible, cpu, names_size, structure_size = struct.unpack_from(">10I", data)
    if magic != 0xd00dfeed or version < 17 or compatible > 17 or not (40 <= total <= len(data)):
        raise ValueError("Invalid FIT header")
    if begin % 4 or begin < 40 or begin + structure_size > total or strings < 40 or strings + names_size > total:
        raise ValueError("FIT section outside metadata")
    if begin < strings + names_size and strings < begin + structure_size:
        raise ValueError("Overlapping FIT sections")
    if reservation < 40 or reservation % 8:
        raise ValueError("Invalid FIT reservation offset")
    reservation_end = reservation
    while True:
        if reservation_end + 16 > total:
            raise ValueError("Unterminated FIT reservation map")
        address, size = struct.unpack_from(">QQ", data, reservation_end)
        reservation_end += 16
        if not address and not size:
            break
    if (reservation < begin + structure_size and begin < reservation_end) or (reservation < strings + names_size and strings < reservation_end):
        raise ValueError("Overlapping FIT reservation map")
    names = data[strings:strings + names_size]
    stack, root, pos, end = [], None, begin, begin + structure_size
    while pos + 4 <= end:
        token = struct.unpack_from(">I", data, pos)[0]; pos += 4
        if token == 1:
            stop = data.find(b"\0", pos, end)
            if stop < 0 or len(stack) >= 16:
                raise ValueError("Invalid FIT node")
            name = data[pos:stop].decode("ascii"); pos = align(stop + 1)
            if pos > end or "/" in name or (stack and not name):
                raise ValueError("Invalid FIT node name")
            node = {"name": name, "props": {}, "children": []}
            if stack:
                if any(child["name"] == name for child in stack[-1]["children"]):
                    raise ValueError("Duplicate FIT child")
                stack[-1]["children"].append(node)
            elif root is not None or name:
                raise ValueError("Invalid FIT root")
            else:
                root = node
            stack.append(node)
        elif token == 2:
            if not stack:
                raise ValueError("FIT nesting underflow")
            stack.pop()
        elif token == 3:
            if not stack or stack[-1]["children"] or pos + 8 > end:
                raise ValueError("Invalid FIT property")
            size, name_offset = struct.unpack_from(">II", data, pos); pos += 8
            stop = names.find(b"\0", name_offset)
            if name_offset >= len(names) or stop < 0 or pos + size > end or align(pos + size) > end:
                raise ValueError("FIT property outside metadata")
            name = names[name_offset:stop].decode("ascii")
            if name in stack[-1]["props"]:
                raise ValueError("Duplicate FIT property")
            stack[-1]["props"][name] = data[pos:pos + size]; pos = align(pos + size)
        elif token == 4:
            continue
        elif token == 9:
            if stack or root is None:
                raise ValueError("Unclosed FIT tree")
            return root, total
        else:
            raise ValueError("Unknown FIT token")
    raise ValueError("Missing FIT terminator")


def child(node, name):
    matches = [item for item in node["children"] if item["name"] == name]
    if len(matches) != 1:
        raise ValueError("Missing/ambiguous FIT child: " + name)
    return matches[0]


def text(value):
    if not value or value[-1:] != b"\0" or b"\0" in value[:-1]:
        raise ValueError("Not a single FIT string")
    return value[:-1].decode("ascii")


def integer(value):
    if len(value) != 4:
        raise ValueError("Not a FIT u32")
    return struct.unpack(">I", value)[0]


def payload(data, root, total, role):
    configurations = child(root, "configurations")
    configuration = child(configurations, text(configurations["props"]["default"]))
    image = child(child(root, "images"), text(configuration["props"][role]))
    props = image["props"]
    if ("data-offset" in props) == ("data-position" in props):
        raise ValueError("Ambiguous image extent")
    start = integer(props["data-position"]) if "data-position" in props else align(total) + integer(props["data-offset"])
    size = integer(props["data-size"])
    if start < total or start > len(data) or size > len(data) - start:
        raise ValueError("Image extent outside bundle")
    body = data[start:start + size]
    hashes = [item for item in image["children"] if item["name"].startswith("hash")]
    if not hashes or any(text(item["props"]["algo"]) != "sha256" or item["props"]["value"] != hashlib.sha256(body).digest() for item in hashes):
        raise ValueError("Image hash mismatch")
    return body, image


def encode(root):
    names, offsets, structure = bytearray(), {}, bytearray()
    def u(value):
        return struct.pack(">I", value)
    def padded(value):
        return value + b"\0" * (-len(value) % 4)
    def walk(node):
        structure.extend(u(1) + padded(node["name"].encode("ascii") + b"\0"))
        for name, value in node["props"].items():
            if name not in offsets:
                offsets[name] = len(names); names.extend(name.encode("ascii") + b"\0")
            structure.extend(u(3) + u(len(value)) + u(offsets[name]) + padded(value))
        for item in node["children"]:
            walk(item)
        structure.extend(u(2))
    walk(root); structure.extend(u(9))
    string_start = 56 + len(structure)
    total = string_start + len(names)
    return struct.pack(">10I", 0xd00dfeed, total, 56, string_start, 40, 17, 16, 0, len(names), len(structure)) + b"\0" * 16 + structure + names


def replace_platform(source, destination, relative):
    target = destination / relative
    # Never follow a rootfs symlink into the host/container filesystem.
    for parent in target.parents:
        if parent == destination:
            break
        if parent.is_symlink():
            raise ValueError("Symlink destination ancestor: " + relative)
    original = source / relative
    if not original.exists() or original.is_symlink():
        raise ValueError("Missing/non-regular stock platform root: " + relative)
    if os.path.lexists(target) and not target.is_dir() or target.is_symlink():
        target.unlink()
    elif target.is_dir():
        shutil.rmtree(target)
    target.parent.mkdir(parents=True, exist_ok=True)
    if original.is_dir():
        shutil.copytree(original, target, symlinks=True)
    else:
        shutil.copy2(original, target)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--images", required=True, type=Path)
    parser.add_argument("--rootfs", type=Path, help="Compiled ET8PRO targets/96756GW/rootfs.img; bypass intermediate bootloader packaging")
    parser.add_argument("--stock-zip", type=Path)
    parser.add_argument("--output-dir", type=Path)
    args = parser.parse_args()
    if os.geteuid() != 0:
        raise ValueError("Run packaging as root to preserve SquashFS ownership, modes, xattrs and device nodes")
    images = [args.rootfs] if args.rootfs else sorted(p for p in args.images.glob("*squashfs.pkgtb") if "loader" not in p.name)
    if not images:
        raise ValueError("No compiled ET8PRO image")
    output_dir = args.output_dir or args.images / "et8pro-stock-platform"
    if output_dir.resolve() == args.images.resolve() or output_dir.is_symlink():
        raise ValueError("Output must be a separate directory, not the input image directory")
    # Validate all inputs before processing any; source images are never modified.
    for image in images:
        if image.is_symlink():
            raise ValueError("Symlink input image")
        if args.rootfs:
            if not image.is_file() or image.read_bytes()[:4] != b"hsqs":
                raise ValueError("Expected compiled SquashFS rootfs")
            continue
        tree, total = decode(image.read_bytes())
        if text(tree["props"]["description"]) != "ET8PRO":
            raise ValueError("Only ordinary ET8PRO experimental images may be repackaged")
    prepared = []
    with tempfile.TemporaryDirectory(prefix="et9-platform-") as work:
        work = Path(work)
        package = args.stock_zip or work / "stock.zip"
        if not args.stock_zip:
            subprocess.run(["curl", "--fail", "--silent", "--show-error", "--location", "--max-time", "180", URL, "--output", str(package)], check=True)
        with zipfile.ZipFile(package) as archive:
            members = [m for m in archive.infolist() if m.filename.endswith(".pkgtb")]
            if len(members) != 1:
                raise ValueError("Unexpected stock ZIP layout")
            stock = archive.read(members[0])
        if hashlib.sha256(stock).hexdigest() != IMAGE_SHA256:
            raise ValueError("Public stock ET9 image checksum mismatch")
        stock_tree, stock_total = decode(stock)
        if text(stock_tree["props"]["description"]) != "ET8PRO" or len(child(stock_tree, "images")["children"]) != 2:
            raise ValueError("Unexpected stock platform bundle")
        bootfs, _ = payload(stock, stock_tree, stock_total, "bootfs")
        stock_rootfs, _ = payload(stock, stock_tree, stock_total, "rootfs")
        stock_sq = work / "stock.sqfs"; stock_sq.write_bytes(stock_rootfs)
        stock_root = work / "stock-root"
        subprocess.run(["unsquashfs", "-no-progress", "-d", str(stock_root), str(stock_sq)], check=True)
        compression = struct.unpack_from("<H", stock_rootfs, 20)[0]
        compressor = {1: "gzip", 3: "lzo", 4: "xz", 5: "lz4", 6: "zstd"}.get(compression)
        if not compressor:
            raise ValueError("Unsupported stock squashfs compressor")
        block_size = struct.unpack_from("<I", stock_rootfs, 12)[0]
        for index, image in enumerate(images):
            if args.rootfs:
                rootfs = image.read_bytes()
            else:
                built = image.read_bytes(); built_tree, built_total = decode(built)
                if text(built_tree["props"]["description"]) != "ET8PRO":
                    raise ValueError("Only ordinary ET8PRO test images may be repackaged")
                rootfs, _ = payload(built, built_tree, built_total, "rootfs")
            source_sq = work / ("built-%d.sqfs" % index); source_sq.write_bytes(rootfs)
            root = work / ("root-%d" % index)
            subprocess.run(["unsquashfs", "-no-progress", "-d", str(root), str(source_sq)], check=True)
            for relative in PLATFORM:
                replace_platform(stock_root, root, relative)
            profile = stock_root / "rom/etc/build_profile"
            if not profile.is_symlink() or os.readlink(profile) != "96756GW":
                raise ValueError("Unexpected stock build profile link")
            target_profile = root / "rom/etc/build_profile"
            if os.path.lexists(target_profile):
                if target_profile.is_dir() and not target_profile.is_symlink():
                    raise ValueError("Build profile is a directory")
                target_profile.unlink()
            target_profile.symlink_to("96756GW")
            for name in TOOLS:
                matches = [str(path.relative_to(stock_root)) for folder in PATH_DIRS for path in [stock_root / folder / name] if path.is_file() and not path.is_symlink()]
                if len(matches) != 1:
                    raise ValueError("Missing/ambiguous stock radio tool: " + name)
                for folder in PATH_DIRS:
                    alias = root / folder / name
                    # Parents must be real rootfs directories, never host symlinks.
                    for parent in alias.parents:
                        if parent == root:
                            break
                        if parent.is_symlink():
                            raise ValueError("Symlink tool directory")
                    if str(alias.relative_to(root)) != matches[0] and os.path.lexists(alias):
                        if alias.is_dir() and not alias.is_symlink():
                            raise ValueError("Directory at alternate tool path")
                        alias.unlink()
                replace_platform(stock_root, root, matches[0])
            repacked = work / ("repacked-%d.sqfs" % index)
            subprocess.run(["mksquashfs", str(root), str(repacked), "-noappend", "-no-progress", "-processors", "2", "-comp", compressor, "-b", str(block_size)], check=True)
            new_rootfs = repacked.read_bytes()
            tree = copy.deepcopy(stock_tree)
            _, boot_image = payload(stock, tree, stock_total, "bootfs")
            _, root_image = payload(stock, tree, stock_total, "rootfs")
            for node, body, offset in ((boot_image, bootfs, 0), (root_image, new_rootfs, align(len(bootfs)))):
                node["props"].pop("data-position", None)
                node["props"]["data-offset"] = struct.pack(">I", offset)
                node["props"]["data-size"] = struct.pack(">I", len(body))
                for item in node["children"]:
                    if item["name"].startswith("hash"):
                        item["props"]["value"] = hashlib.sha256(body).digest()
            metadata = encode(tree)
            result = metadata + b"\0" * (-len(metadata) % 4) + bootfs + b"\0" * (-len(bootfs) % 4) + new_rootfs
            verified_tree, verified_total = decode(result)
            if payload(result, verified_tree, verified_total, "bootfs")[0] != bootfs:
                raise ValueError("Stock bootfs preservation failed")
            payload(result, verified_tree, verified_total, "rootfs")
            prepared_image = work / ("complete-%d.pkgtb" % index)
            prepared_image.write_bytes(result)
            output_name = "ET8PRO-experimental_nand_squashfs.pkgtb" if args.rootfs else image.name
            prepared.append((prepared_image, output_name))
            print("ET8PRO test image preserves stock bootfs SHA256", hashlib.sha256(bootfs).hexdigest())
            print("Repacked", image.name, "bytes", len(result), "SHA256", hashlib.sha256(result).hexdigest())
        output_dir.mkdir(parents=True, exist_ok=True)
        for source, name in prepared:
            target = output_dir / name
            temporary_output = output_dir / (name + ".tmp")
            shutil.copyfile(source, temporary_output)
            os.replace(temporary_output, target)
        print("Validated test artifacts written to", output_dir)


if __name__ == "__main__":
    main()
