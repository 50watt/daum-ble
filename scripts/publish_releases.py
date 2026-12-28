"""Archive CI firmware in immutable versioned GitHub Releases, then rebuild Pages.

The rollback policy is an explicit reviewed allowlist. Release artifacts are never
overwritten, even on a CI rerun. Missing historical seeds fail publication.
"""
import json
import os
import re
from pathlib import Path
import subprocess
import sys
from prepare_web_flasher import (FILES, ROOT, VERSION, COMPATIBILITY,
                                 firmware_version, prepare, verify)

REPO = os.environ.get("GITHUB_REPOSITORY", "")
def gh(*args, missing=False):
    p = subprocess.run(["gh", *args], text=True, capture_output=True)
    if p.returncode:
        if missing and "HTTP 404" in p.stderr:
            return None
        raise RuntimeError(f"gh {args[0]} failed: {p.stderr}")
    return p.stdout

def archive(version, commit, cache, source=None, seed_run=None, latest=False):
    if not VERSION.fullmatch(version) or not re.fullmatch("[0-9a-f]{40}", commit):
        raise ValueError("Invalid pinned release")
    tag = "v" + version
    release = gh("api", f"repos/{REPO}/releases/tags/{tag}", missing=True)
    if release is None:
        existing_tag = gh("api", f"repos/{REPO}/git/ref/tags/{tag}", missing=True)
        if existing_tag is not None and gh("api", f"repos/{REPO}/commits/{tag}", "--jq", ".sha").strip() != commit:
            raise ValueError(f"Tag {tag} points to a different commit")
        if source is None:
            if not seed_run:
                raise ValueError(f"Missing approved release {tag}")
            source = cache / ("seed-" + version)
            source.mkdir()
            gh("run", "download", str(seed_run), "-R", REPO,
               "-n", f"daum-ble-leotro-c3-{commit}", "-D", str(source))
        verify(source, version, commit)
        gh("release", "create", tag, "-R", REPO, "--target", commit,
           "--title", f"Daum Connect {version}",
           "--notes", "Verified LEOTRO ESP32-C3 CI binaries. See SHA256SUMS and build-info.txt. Hardware validation is tracked separately.",
           "--latest=" + str(latest).lower(), *(str(source / name) for name in FILES))
    else:
        metadata = json.loads(release)
        if metadata["draft"] or metadata["prerelease"]:
            raise ValueError(f"Release {tag} is not published as stable")
    if gh("api", f"repos/{REPO}/commits/{tag}", "--jq", ".sha").strip() != commit:
        raise ValueError(f"Wrong release tag commit: {tag}")
    dest = cache / version
    dest.mkdir()
    gh("release", "download", tag, "-R", REPO, "-D", str(dest),
       *[arg for name in FILES for arg in ("--pattern", name)])
    verify(dest, version, commit)
    return dest

def main():
    source, site, cache = map(Path, sys.argv[1:])
    cache.mkdir()
    version = firmware_version()
    commit = os.environ["GITHUB_SHA"]
    # Validate today's artifact before publishing any historical release.
    verify(source, version, commit)
    approved = []
    for entry in json.loads((ROOT / "scripts/rollback_releases.json").read_text()):
        if entry["compatibility"] != COMPATIBILITY:
            continue
        old, old_commit = entry["version"], entry["commit"]
        if tuple(map(int, old.split("."))) >= tuple(map(int, version.split("."))):
            raise ValueError("Rollback release must be older than current")
        folder = archive(old, old_commit, cache, seed_run=entry.get("seed_run"))
        approved.append((old, old_commit, folder))
    current = archive(version, commit, cache, source=source, latest=True)
    prepare(current, site, version, commit, approved)

if __name__ == "__main__":
    main()
