#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
# SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
#
# SPDX-License-Identifier: Apache-2.0

import argparse
from pathlib import Path
import re
import subprocess
import sys
import tempfile


MTB_STL_VERSION = "3.6.0"
MTB_STL_REVISION = "13e04f7748c481677f048bd836e4be9885ac8243"
MTB_STL_URL = "https://github.com/Infineon/mtb-stl.git"
ROOT = Path(__file__).resolve().parent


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


def checkout_revision(asset):
    if asset.is_symlink():
        raise UpdateError("Refusing a symlink at mtb-stl.")
    if not (asset / ".git").exists():
        if asset.exists() and (not asset.is_dir() or any(asset.iterdir())):
            raise UpdateError("Refusing to replace the nonempty mtb-stl path.")
        return None
    if Path(git(asset, "rev-parse", "--show-toplevel")).resolve() != asset:
        raise UpdateError("mtb-stl is not a separate Git checkout.")
    if git(asset, "rev-parse", "--show-superproject-working-tree"):
        raise UpdateError("mtb-stl must be an independent checkout, not a Git submodule.")
    if git(asset, "remote", "get-url", "origin") != MTB_STL_URL:
        raise UpdateError("mtb-stl has an unexpected origin URL.")
    if git(asset, "status", "--porcelain", "--untracked-files=all"):
        raise UpdateError("mtb-stl has local changes or untracked files; preserve them first.")
    return git(asset, "rev-parse", "HEAD")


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
            "the vendor checkout was not changed."
        )


def clone_release(root, asset, tag):
    # Publish only a verified checkout; failed clones leave the destination untouched.
    with tempfile.TemporaryDirectory(prefix=".mtb-stl-fetch-", dir=root) as temporary:
        checkout = Path(temporary) / "checkout"
        git(root, "clone", "--no-checkout", "--single-branch", "--branch", tag,
            "--", MTB_STL_URL, str(checkout))
        require_revision(git(checkout, "rev-parse", "HEAD^{commit}"), tag)
        git(checkout, "checkout", "--detach", "--no-overwrite-ignore", MTB_STL_REVISION)
        if checkout_revision(checkout) != MTB_STL_REVISION:
            raise UpdateError("The cloned vendor checkout did not reach the requested revision.")
        if checkout_revision(asset) is not None:
            raise UpdateError("The vendor checkout appeared during cloning; retry after review.")
        if asset.exists():
            asset.rmdir()
        checkout.rename(asset)


def update(root):
    if not re.fullmatch(r"\d+\.\d+\.\d+", MTB_STL_VERSION):
        raise UpdateError("MTB_STL_VERSION must use major.minor.patch notation.")
    if not re.fullmatch(r"[0-9a-f]{40}", MTB_STL_REVISION):
        raise UpdateError("MTB_STL_REVISION must be a full, verified upstream commit SHA.")
    root = root.resolve()
    if Path(git(root, "rev-parse", "--show-toplevel")).resolve() != root:
        raise UpdateError("The script must reside in its own ifx-zephyr-stl repository.")
    asset = root / "mtb-stl"
    current = checkout_revision(asset)
    tag = f"release-v{MTB_STL_VERSION}"
    print(f"Verifying {MTB_STL_URL} at {tag}...", flush=True)
    releases = upstream_releases(root)
    if f"refs/tags/{tag}" not in releases:
        raise UpdateError(f"The upstream release tag {tag} does not exist.")
    require_revision(releases[f"refs/tags/{tag}"], tag)
    if current is not None and current not in releases.values():
        raise UpdateError(
            "mtb-stl is not at a published upstream release; preserve the checkout before updating."
        )
    if checkout_revision(asset) != current:
        raise UpdateError("The vendor checkout changed during verification; retry after review.")

    if current is None:
        print(f"Cloning MTB-STL {MTB_STL_VERSION} into {asset}...", flush=True)
        clone_release(root, asset, tag)
    elif current != MTB_STL_REVISION:
        print(f"Updating MTB-STL to {MTB_STL_VERSION}...", flush=True)
        git(asset, "fetch", "--no-tags", MTB_STL_URL, f"refs/tags/{tag}")
        require_revision(git(asset, "rev-parse", "FETCH_HEAD^{commit}"), tag)
        if checkout_revision(asset) != current:
            raise UpdateError("The vendor checkout changed during fetching; retry after review.")
        git(asset, "checkout", "--detach", "--no-overwrite-ignore", MTB_STL_REVISION)

    if checkout_revision(asset) != MTB_STL_REVISION:
        raise UpdateError("The vendor checkout did not reach the requested revision.")
    print(f"MTB-STL {MTB_STL_VERSION} ready at {MTB_STL_REVISION}.")
    print("No adaptation or SDK files were modified. Nothing was staged, committed or pushed.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.parse_args()
    try:
        update(ROOT)
    except subprocess.CalledProcessError as error:
        detail = error.stderr.strip() or error.stdout.strip() or str(error)
        print(f"Asset update failed: {detail}", file=sys.stderr)
        return 1
    except (OSError, UpdateError) as error:
        print(f"Asset update failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
