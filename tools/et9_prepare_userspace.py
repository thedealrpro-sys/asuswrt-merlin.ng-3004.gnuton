#!/usr/bin/env python3
"""Install an allowlisted, checksum-pinned public ASUS ET8PRO donor set.

Run only for the experimental ET8PRO target. No credentials are used and no
files outside the explicitly named model prebuild paths are imported.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import subprocess
import tarfile
import tempfile
import zipfile

URL = "https://dlcdnets.asus.com/pub/ASUS/wireless/RT-AXE7800/GPL_RT_AXE7800_300438825206.zip"
SHA256 = "b5783710c0b6500f258e0ede33c38dd165caf83ce60480bb3adc8a8899c2d4c6"


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", required=True, type=Path)
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--check-only", action="store_true")
    args = parser.parse_args()
    repo = args.repo.resolve()
    mapping = json.loads((repo / "tools/et9-donor-map.json").read_text())
    wanted = {}
    destinations = set()
    for destination, source in mapping:
        dest, src = PurePosixPath(destination), PurePosixPath(source)
        if dest.is_absolute() or src.is_absolute() or ".." in dest.parts or ".." in src.parts:
            raise ValueError("Unsafe donor path")
        if not destination.startswith("release/src/router/") or "/prebuild/ET8PRO/" not in destination:
            raise ValueError("Destination outside the model allowlist")
        if destination in destinations:
            raise ValueError("Duplicate donor mapping")
        destinations.add(destination)
        wanted.setdefault(source, []).append(destination)
    stamp = repo / "release/src/router/shared/prebuild/ET8PRO/.et9-donor.json"
    if args.check_only:
        record = json.loads(stamp.read_text())
        if record.get("archive_sha256") != SHA256 or set(record.get("files", {})) != destinations:
            raise ValueError("ET8PRO donor preparation missing or stale; run tools/et9_prepare_userspace.py --repo <repo>")
        for destination, expected in record["files"].items():
            path = repo / destination
            if path.is_symlink() or digest(path) != expected:
                raise ValueError("ET8PRO donor content changed: " + destination)
        print("Verified", len(destinations), "prepared ET8PRO donor paths")
        return
    with tempfile.TemporaryDirectory(prefix="et9-public-gpl-") as temporary:
        archive = args.archive or Path(temporary) / "asus-gpl.zip"
        if not args.archive:
            subprocess.run(["curl", "--fail", "--silent", "--show-error", "--location", "--max-time", "300", URL, "--output", str(archive)], check=True)
        if digest(archive) != SHA256:
            raise ValueError("ASUS GPL checksum mismatch")
        installed = {}
        total = 0
        with zipfile.ZipFile(archive) as package:
            members = package.infolist()
            if len(members) != 1 or not members[0].filename.endswith(".tgz"):
                raise ValueError("Unexpected ASUS archive layout")
            with package.open(members[0]) as stream:
                with tarfile.open(fileobj=stream, mode="r|gz") as source:
                    for member in source:
                        if member.name not in wanted:
                            continue
                        if not member.isfile() or member.name in installed or member.size > 32 * 1024 * 1024:
                            raise ValueError("Unexpected donor entry")
                        total += member.size
                        if total > 512 * 1024 * 1024:
                            raise ValueError("Donor extraction exceeds bound")
                        data = source.extractfile(member).read()
                        if len(data) != member.size:
                            raise ValueError("Truncated donor entry")
                        for destination in wanted[member.name]:
                            dest = repo / destination
                            for parent in dest.parents:
                                if parent == repo:
                                    break
                                if parent.is_symlink():
                                    raise ValueError("Symlink in model destination")
                            if dest.is_symlink():
                                raise ValueError("Symlink model destination")
                            dest.parent.mkdir(parents=True, exist_ok=True)
                            dest.write_bytes(data)
                            os.chmod(dest, member.mode & 0o777)
                        installed[member.name] = hashlib.sha256(data).hexdigest()
        missing = set(wanted) - set(installed)
        if missing:
            raise ValueError("Missing public donor paths: " + ", ".join(sorted(missing)))
        stamp.parent.mkdir(parents=True, exist_ok=True)
        stamp.write_text(json.dumps({"archive_sha256": SHA256, "files": {
            destination: installed[source] for source, paths in wanted.items() for destination in paths
        }}, indent=2) + "\n")
        print("Installed", len(installed), "public ASUS source entries across", len(destinations), "allowlisted model paths; archive SHA256", SHA256)


if __name__ == "__main__":
    main()
