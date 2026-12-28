"""Archive pinned CI firmware in GitHub Releases and rebuild versioned Pages.

Release assets never get overwritten. Historical binaries from before releases
were introduced can be bundled in a new release without creating a historic tag.
"""
import json
import os
from pathlib import Path
import re
import shutil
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

def release_info(tag):
    data = gh("api", f"repos/{REPO}/releases/tags/{tag}", missing=True)
    if data is None:
        return None
    info = json.loads(data)
    if info["draft"] or info["prerelease"]:
        raise ValueError(f"Release {tag} is not published as stable")
    return info

def verified_tag(tag, commit):
    if gh("api", f"repos/{REPO}/commits/{tag}", "--jq", ".sha").strip() != commit:
        raise ValueError(f"Wrong release tag commit: {tag}")

def download(tag, dest, prefix=""):
    dest.mkdir()
    names = [prefix + name for name in FILES]
    gh("release", "download", tag, "-R", REPO, "-D", str(dest),
       *[arg for name in names for arg in ("--pattern", name)])
    if prefix:
        for name in FILES:
            (dest / (prefix + name)).rename(dest / name)

def main():
    source, site, cache = map(Path, sys.argv[1:])
    cache.mkdir()
    version = firmware_version()
    commit = os.environ["GITHUB_SHA"]
    if not VERSION.fullmatch(version) or not re.fullmatch("[0-9a-f]{40}", commit):
        raise ValueError("Invalid pinned release")
    current_layout = verify(source, version, commit)
    tag = "v" + version
    current_release = release_info(tag)
    approved = []
    bundle = cache / "bundle"
    bundle.mkdir()
    for entry in json.loads((ROOT / "scripts/rollback_releases.json").read_text()):
        if entry["compatibility"] != COMPATIBILITY:
            continue
        old, old_commit = entry["version"], entry["commit"]
        if (not VERSION.fullmatch(old) or not re.fullmatch("[0-9a-f]{40}", old_commit)
                or tuple(map(int, old.split("."))) >= tuple(map(int, version.split(".")))):
            raise ValueError("Invalid rollback release")
        archive_tag = entry.get("archive_tag", "v" + old)
        if not archive_tag.startswith("v") or not VERSION.fullmatch(archive_tag[1:]):
            raise ValueError("Invalid archive tag")
        prefix = "" if archive_tag == "v" + old else "rollback-" + old + "-"
        folder = cache / old
        # First publication: recover original, pinned historical CI artifact.
        # Subsequent deployments use the durable release assets exclusively.
        if archive_tag == tag and current_release is None:
            seed_run = entry.get("seed_run")
            if not seed_run:
                raise ValueError(f"Missing approved seed {old}")
            folder.mkdir()
            gh("run", "download", str(seed_run), "-R", REPO,
               "-n", f"daum-ble-leotro-c3-{old_commit}", "-D", str(folder))
            if verify(folder, old, old_commit) != current_layout:
                raise ValueError("Incompatible historical firmware")
            for name in FILES:
                shutil.copyfile(folder / name, bundle / (prefix + name))
        else:
            if release_info(archive_tag) is None:
                raise ValueError(f"Missing durable release {archive_tag}")
            if not prefix:
                verified_tag(archive_tag, old_commit)
            download(archive_tag, folder, prefix)
            if verify(folder, old, old_commit) != current_layout:
                raise ValueError("Incompatible historical firmware")
        approved.append((old, old_commit, folder, archive_tag))
    if current_release is None:
        existing_tag = gh("api", f"repos/{REPO}/git/ref/tags/{tag}", missing=True)
        args = ["--verify-tag"] if existing_tag is not None else ["--target", commit]
        if existing_tag is not None:
            verified_tag(tag, commit)
        if gh("api", f"repos/{REPO}/commits/main", "--jq", ".sha").strip() != commit:
            raise ValueError("Main advanced during build; refusing to publish stale release")
        gh("release", "create", tag, "-R", REPO, *args,
           "--title", f"Daum Connect {version}",
           "--notes", "Verified LEOTRO ESP32-C3 CI binaries. SHA256SUMS and build-info.txt identify the firmware. Assets prefixed rollback- are archived original older builds, not the current firmware.",
           "--latest", *(str(source / name) for name in FILES),
           *(str(p) for p in sorted(bundle.iterdir())))
    verified_tag(tag, commit)
    # Verify uploaded historical assets too, not just the input CI archive.
    if current_release is None:
        checked = []
        for old, old_commit, folder, archive_tag in approved:
            if archive_tag == tag:
                folder = cache / ("verified-" + old)
                download(tag, folder, "rollback-" + old + "-")
                if verify(folder, old, old_commit) != current_layout:
                    raise ValueError("Archived historical release failed verification")
            checked.append((old, old_commit, folder, archive_tag))
        approved = checked
    current = cache / version
    download(tag, current)
    verify(current, version, commit)
    prepare(current, site, version, commit, approved)

if __name__ == "__main__":
    main()
