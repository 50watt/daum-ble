"""Synthetic package tests; no GitHub credentials or physical firmware needed."""
import hashlib
import json
import struct
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from prepare_web_flasher import FILES, prepare, verify

def fake(folder, version, commit, *, offset=0x1f0000):
    folder.mkdir()
    table = b"".join(struct.pack("<HBBII16sI", 0x50AA, kind, sub, start, size, b"test", 0)
                   for kind, sub, start, size in [(1,0,0xe000,0x2000),
                   (0,0x10,0x10000,0x1e0000),(0,0x11,offset,0x1e0000)])
    for name in FILES[:-1]:
        body = table if name == "partitions.bin" else b"firmware-test"
        if name == "build-info.txt":
            body = f'git_commit={commit}\nplatformio_environment=leotro-c3\nconstexpr char kFirmwareVersion[] = "{version}";\n'.encode()
        (folder/name).write_bytes(body)
    (folder/"SHA256SUMS").write_text("".join(f"{hashlib.sha256((folder/name).read_bytes()).hexdigest()}  {name}\n" for name in FILES[:-1]))

with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    current, old, bad = (root/name for name in ("current","old","bad"))
    fake(current,"0.6.41","a"*40)
    fake(old,"0.6.40","b"*40)
    fake(bad,"0.6.39","c"*40, offset=0x200000)
    site=root/"site"
    prepare(current,site,"0.6.41","a"*40,[("0.6.40","b"*40,old,"v0.6.41")])
    catalog=json.loads((site/"versions.json").read_text())
    assert catalog["latest"]=="0.6.41"
    assert catalog["versions"][1]["rollback"]
    assert catalog["versions"][1]["release_tag"]=="v0.6.41"
    assert (site/"versions/0.6.40/rollback.txt").read_text()=="0.6.40\nnvs1-min-spiffs\n"
    assert not (site/"versions/0.6.41/rollback.txt").exists()
    assert (site/"firmware/firmware.bin").read_bytes()==(site/"versions/0.6.41/firmware/firmware.bin").read_bytes()
    try:
        prepare(current,root/"bad-site","0.6.41","a"*40,[("0.6.39","c"*40,bad,"v0.6.39")])
        raise AssertionError("Mismatched layout accepted")
    except ValueError as error:
        assert "Incompatible partition" in str(error)
    (old/"firmware.bin").write_bytes(b"tampered")
    try:
        verify(old,"0.6.40","b"*40)
        raise AssertionError("Tampered firmware accepted")
    except ValueError as error:
        assert "Checksum mismatch" in str(error)
print("Version catalog, layout and hash verification: OK")
