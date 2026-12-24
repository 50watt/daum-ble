"""Package only verified LEOTRO CI artifacts for the USB installer."""
import json
import os
import re
import shutil
import struct
import sys
from pathlib import Path

source, site = map(Path, sys.argv[1:])
root = Path(__file__).resolve().parents[1]
info = (source / "build-info.txt").read_text()
if not re.search(r"^platformio_environment=leotro-c3$", info, re.M):
    raise SystemExit("Wrong firmware environment")
commit = re.search(r"^git_commit=([0-9a-f]{40})$", info, re.M).group(1)
if os.environ.get("GITHUB_SHA") and commit != os.environ["GITHUB_SHA"]:
    raise SystemExit("Commit mismatch")
version = re.search(r'kFirmwareVersion\[\] = "([0-9.]+)"', info).group(1)
expected = re.search(r'kFirmwareVersion\[\] = "([0-9.]+)"',
                     (root / "include/firmware_version.h").read_text()).group(1)
if version != expected:
    raise SystemExit("Version mismatch")

parts = [("bootloader.bin", 0x0), ("partitions.bin", 0x8000),
         ("boot_app0.bin", 0xe000), ("firmware.bin", 0x10000)]
# Check the actual partition table and image bounds, not only file presence.
table = (source / "partitions.bin").read_bytes()
app_size = None
ota_data_size = None
for i in range(0, len(table) - 31, 32):
    magic, ptype, subtype, offset, size, _, _ = struct.unpack_from("<HBBII16sI", table, i)
    if magic != 0x50AA:
        break
    if ptype == 0 and offset == 0x10000:
        app_size = size
    if ptype == 1 and subtype == 0 and offset == 0xe000:
        ota_data_size = size
if not app_size or not ota_data_size:
    raise SystemExit("Unexpected partition layout")
limits = [0x8000, 0x1000, ota_data_size, app_size]
for (name, _), limit in zip(parts, limits):
    if not 0 < (source / name).stat().st_size <= limit:
        raise SystemExit(f"Invalid image size: {name}")

shutil.copytree(root / "web-flasher", site)
firmware = site / "firmware"
firmware.mkdir()
for name, _ in parts:
    shutil.copyfile(source / name, firmware / name)
for name in ("SHA256SUMS", "build-info.txt"):
    shutil.copyfile(source / name, firmware / name)
manifest = {
    "name": "DAUM Connect",
    "version": version,
    "new_install_prompt_erase": True,
    "new_install_improv_wait_time": 0,
    "builds": [{"chipFamily": "ESP32-C3", "improv": False,
                "parts": [{"path": f"firmware/{name}", "offset": offset}
                          for name, offset in parts]}],
}
(site / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
(site / "build.json").write_text(json.dumps({"version": version, "commit": commit}) + "\n")
print(f"Prepared DAUM Connect {version} ({commit})")
