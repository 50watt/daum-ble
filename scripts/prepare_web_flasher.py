"""Verify and package pinned LEOTRO releases for the USB installer and OTA."""
import hashlib
import json
import os
import re
import shutil
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PARTS = [("bootloader.bin", 0x0), ("partitions.bin", 0x8000),
         ("boot_app0.bin", 0xe000), ("firmware.bin", 0x10000)]
FILES = [name for name, _ in PARTS] + ["build-info.txt", "SHA256SUMS"]
VERSION = re.compile(r"(?:0|[1-9][0-9]{0,4})\.(?:0|[1-9][0-9]{0,4})\.(?:0|[1-9][0-9]{0,4})")
# Increment when persistent settings become incompatible with older firmware.
COMPATIBILITY = "nvs1-min-spiffs"

def firmware_version():
    return re.search(r'kFirmwareVersion\[\] = "([0-9.]+)"',
                     (ROOT / "include/firmware_version.h").read_text()).group(1)

def verify(source, expected_version, expected_commit):
    source = Path(source)
    if not VERSION.fullmatch(expected_version):
        raise ValueError("Invalid version")
    info = (source / "build-info.txt").read_text()
    if not re.search(r"^platformio_environment=leotro-c3$", info, re.M):
        raise ValueError("Wrong firmware environment")
    if not re.search(rf"^git_commit={re.escape(expected_commit)}$", info, re.M):
        raise ValueError("Commit mismatch")
    if not re.search(rf'kFirmwareVersion\[\] = "{re.escape(expected_version)}"', info):
        raise ValueError("Version mismatch")
    sums = {}
    for line in (source / "SHA256SUMS").read_text().splitlines():
        match = re.fullmatch(r"([0-9a-f]{64})  ([a-z0-9_.-]+)", line)
        if not match or match[2] in sums:
            raise ValueError("Invalid checksum list")
        sums[match[2]] = match[1]
    if set(sums) != set(FILES) - {"SHA256SUMS"}:
        raise ValueError("Incomplete checksum list")
    for name, digest in sums.items():
        if hashlib.sha256((source / name).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Checksum mismatch: {name}")
    table = (source / "partitions.bin").read_bytes()
    slots = {}
    ota_data_size = None
    for i in range(0, len(table) - 31, 32):
        magic, ptype, subtype, offset, size, _, _ = struct.unpack_from("<HBBII16sI", table, i)
        if magic != 0x50AA:
            break
        if ptype == 0 and subtype in (0x10, 0x11):
            slots[subtype] = (offset, size)
        if ptype == 1 and subtype == 0 and offset == 0xe000:
            ota_data_size = size
    if set(slots) != {0x10, 0x11} or slots[0x10][0] != 0x10000 or not ota_data_size:
        raise ValueError("Unexpected partition layout")
    limits = [0x8000, 0x1000, ota_data_size, min(x[1] for x in slots.values())]
    for (name, _), limit in zip(PARTS, limits):
        if not 0 < (source / name).stat().st_size <= limit:
            raise ValueError(f"Invalid image size: {name}")
    return hashlib.sha256(table).hexdigest()

def package(source, dest, version, commit):
    firmware = dest / "firmware"
    firmware.mkdir(parents=True)
    for name in FILES:
        shutil.copyfile(source / name, firmware / name)
    manifest = {
        "name": "DAUM Connect", "version": version,
        "new_install_prompt_erase": True, "new_install_improv_wait_time": 0,
        "builds": [{"chipFamily": "ESP32-C3", "improv": False,
                    "parts": [{"path": f"firmware/{name}", "offset": offset}
                              for name, offset in PARTS]}],
    }
    (dest / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    (dest / "build.json").write_text(json.dumps({"version": version, "commit": commit}) + "\n")

def prepare(source, site, version, commit, approved):
    layout = verify(source, version, commit)
    shutil.copytree(ROOT / "web-flasher", site)
    package(source, site, version, commit)
    # Keep root paths compatible with firmware predating the version selector.
    entries = [{"version": version, "commit": commit, "rollback": False, "release_tag": "v"+version}]
    package(source, site / "versions" / version, version, commit)
    for old, old_commit, folder, release_tag in approved:
        if not VERSION.fullmatch(old) or tuple(map(int, old.split("."))) >= tuple(map(int, version.split("."))):
            raise ValueError("Invalid rollback version")
        if verify(folder, old, old_commit) != layout:
            raise ValueError(f"Incompatible partition table: {old}")
        dest = site / "versions" / old
        package(folder, dest, old, old_commit)
        (dest / "rollback.txt").write_text(f"{old}\n{COMPATIBILITY}\n")
        entries.append({"version": old, "commit": old_commit, "rollback": True, "release_tag": release_tag})
    entries.sort(key=lambda e: tuple(map(int, e["version"].split("."))), reverse=True)
    (site / "versions.json").write_text(json.dumps({"latest": version, "versions": entries}) + "\n")
    print(f"Prepared DAUM Connect {version} ({commit}), {len(entries)-1} approved rollback versions")

if __name__ == "__main__":
    source, site = map(Path, sys.argv[1:3])
    commit = os.environ["GITHUB_SHA"]
    approved = json.loads(Path(sys.argv[3]).read_text()) if len(sys.argv) > 3 else []
    prepare(source, site, firmware_version(), commit,
            [(e["version"], e["commit"], Path(e["path"]), e.get("release_tag", "v"+e["version"])) for e in approved])
