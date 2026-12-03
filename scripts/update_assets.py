#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
# SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
#
# SPDX-License-Identifier: Apache-2.0

import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile


MTB_STL_VERSION = "3.7.0.7205"
MTB_STL_REVISION = "10f973ab4b3f443aab09b994c37cb16387d996c2"
MTB_STL_URL = "https://github.com/Infineon/mtb-stl.git"
ROOT = Path(__file__).resolve().parents[1]


class UpdateError(RuntimeError):
    """An unsafe or inconsistent asset update."""


def git(directory, *arguments):
    result = subprocess.run(
        ["git", *arguments],
        cwd=directory,
        check=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )
    return result.stdout.strip()


def check_assets(root):
    asset = root / "mtb-stl"
    if asset.is_symlink():
        raise UpdateError("Refusing a symlink at mtb-stl.")
    if asset.exists() and not asset.is_dir():
        raise UpdateError("mtb-stl must be a directory.")
    if (asset / ".git").exists() or (asset / ".git").is_symlink():
        raise UpdateError("Preserve and move the nested mtb-stl Git checkout before importing.")
    entries = git(root, "ls-files", "--stage", "--", "mtb-stl")
    if any(line.startswith("160000 ") for line in entries.splitlines()):
        raise UpdateError("mtb-stl assets must be ordinary files, not Git submodules.")
    if git(root, "status", "--porcelain", "--untracked-files=all", "--ignored",
           "--", "mtb-stl"):
        raise UpdateError(
            "mtb-stl has staged, modified, untracked or ignored files; preserve them first."
        )
    return entries


def upstream_releases(root):
    refs = git(root, "ls-remote", "--exit-code", "--tags", MTB_STL_URL, "refs/tags/release-v*")
    revisions = {ref: sha for sha, ref in (line.split() for line in refs.splitlines())}
    return {
        ref: revisions.get(f"{ref}^{{}}", sha)
        for ref, sha in revisions.items() if not ref.endswith("^{}")
    }


def require_revision(actual, tag):
    if actual != MTB_STL_REVISION:
        raise UpdateError(
            f"{tag} resolves to {actual}, not the configured {MTB_STL_REVISION}; "
            "the vendor assets were not changed."
        )


def export_release(checkout, destination, archive):
    git(checkout, f"--git-dir={checkout}", "archive", "--format=tar",
        f"--output={archive}", MTB_STL_REVISION)
    destination.mkdir()
    with tarfile.open(archive) as release:
        for member in release.getmembers():
            path = PurePosixPath(member.name)
            if (path.is_absolute() or ".." in path.parts or ".git" in path.parts
                    or "\\" in member.name or ":" in member.name
                    or not (member.isdir() or member.isfile())):
                raise UpdateError(f"Unsupported vendor archive entry: {member.name}")
            target = destination.joinpath(*path.parts)
            if member.isdir():
                target.mkdir(parents=True, exist_ok=True)
            else:
                target.parent.mkdir(parents=True, exist_ok=True)
                with release.extractfile(member) as source, target.open("wb") as output:
                    shutil.copyfileobj(source, output)
                target.chmod(0o755 if member.mode & 0o111 else 0o644)

    expected = set()
    entries = git(checkout, f"--git-dir={checkout}", "ls-tree", "-r", "-z", MTB_STL_REVISION)
    for entry in entries.split("\0"):
        if not entry:
            continue
        info, name = entry.split("\t", 1)
        mode, kind, revision = info.split()
        if kind != "blob" or mode not in ("100644", "100755"):
            raise UpdateError(f"Unsupported vendor file type: {name}")
        path = destination / name
        if not path.is_file():
            raise UpdateError(f"Vendor archive is missing {name}.")
        content = path.read_bytes()
        header = f"blob {len(content)}\0".encode()
        if hashlib.sha1(header + content).hexdigest() != revision:
            raise UpdateError(f"Vendor archive changed the contents of {name}.")
        expected.add(name)
    actual = {path.relative_to(destination).as_posix()
              for path in destination.rglob("*") if path.is_file()}
    if actual != expected:
        raise UpdateError("The exported file list does not match the pinned vendor release.")

    metadata = json.loads((destination / "props.json").read_text(encoding="utf-8"))
    if (not isinstance(metadata, dict) or not isinstance(metadata.get("core"), dict)
            or metadata["core"].get("version") != MTB_STL_VERSION):
        raise UpdateError(f"Vendor props.json does not identify MTB-STL {MTB_STL_VERSION}.")
    if not (destination / "LICENSE").is_file():
        raise UpdateError("The vendor release is missing its LICENSE.")
    if not (destination / "stl/cpu/SelfTest_CPU.c").is_file():
        raise UpdateError("The vendor release is missing its CPU self-test source.")


def update(root):
    if not re.fullmatch(r"\d+\.\d+\.\d+\.\d+", MTB_STL_VERSION):
        raise UpdateError("MTB_STL_VERSION must use major.minor.patch.build notation.")
    if not re.fullmatch(r"[0-9a-f]{40}", MTB_STL_REVISION):
        raise UpdateError("MTB_STL_REVISION must be a full, verified upstream commit SHA.")
    root = root.resolve()
    if Path(git(root, "rev-parse", "--show-toplevel")).resolve() != root:
        raise UpdateError("The script must reside in its own ifx-zephyr-stl repository.")
    asset = root / "mtb-stl"
    backup = root / ".mtb-stl-backup"
    if backup.exists() or backup.is_symlink():
        raise UpdateError("Preserve or restore .mtb-stl-backup before importing another release.")
    current = check_assets(root)
    tag = f"release-v{MTB_STL_VERSION.rsplit('.', 1)[0]}"
    print(f"Verifying {MTB_STL_URL} at {tag}...", flush=True)
    releases = upstream_releases(root)
    if f"refs/tags/{tag}" not in releases:
        raise UpdateError(f"The upstream release tag {tag} does not exist.")
    require_revision(releases[f"refs/tags/{tag}"], tag)

    with tempfile.TemporaryDirectory(prefix=".mtb-stl-import-", dir=root) as temporary:
        temporary = Path(temporary)
        checkout = temporary / "release.git"
        exported = temporary / "assets"
        git(root, "clone", "--bare", "--single-branch", "--branch", tag,
            "--", MTB_STL_URL, str(checkout))
        require_revision(
            git(checkout, f"--git-dir={checkout}", "rev-parse", f"refs/tags/{tag}^{{commit}}"), tag
        )
        export_release(checkout, exported, temporary / "release.tar")
        if check_assets(root) != current:
            raise UpdateError("The tracked vendor assets changed during import; retry after review.")
        if backup.exists() or backup.is_symlink():
            raise UpdateError(".mtb-stl-backup appeared during import; retry after review.")
        if asset.exists():
            asset.rename(backup)
        try:
            exported.rename(asset)
        except OSError:
            # Keep the backup outside the temporary directory if restoration also fails.
            if backup.exists():
                backup.rename(asset)
            raise
        if backup.exists():
            shutil.rmtree(backup)

    print(f"Imported MTB-STL {MTB_STL_VERSION} at {MTB_STL_REVISION}.")
    print("Review git diff -- mtb-stl, then commit the assets with the release metadata.")
    print("No adaptation or SDK files were modified. Nothing was staged, committed or pushed.")


def main():
    parser = argparse.ArgumentParser(description="Import the pinned MTB-STL release for maintainers.")
    parser.parse_args()
    try:
        update(ROOT)
    except subprocess.CalledProcessError as error:
        detail = error.stderr.strip() or error.stdout.strip() or str(error)
        print(f"Asset update failed: {detail}", file=sys.stderr)
        return 1
    except (OSError, UpdateError, json.JSONDecodeError, tarfile.TarError) as error:
        print(f"Asset update failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
