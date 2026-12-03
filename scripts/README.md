# Maintaining MTB-STL assets

[update_assets.py](update_assets.py) verifies the configured public MTB-STL
release and imports its unchanged files into this repository's `mtb-stl/`
directory. Maintainers commit those files together with the release metadata.
The SDK manifest pins this integration repository, including the vendor assets.
Developers receive both through `west update`; they do not run this script.

For west workspace setup and sample builds, see the
[SDK README](../../../../ifx-zephyr-sdk/README.md#mtb-stl-post-tests).
That link assumes the standard west workspace layout.

## Running the updater

The updater requires Python 3, the Git CLI and network access to GitHub. It
uses only Python's standard library; PyYAML, wget and GitPython are not needed.
A west workspace is not required.

From the integration repository root, run:

```sh
python scripts/update_assets.py
```

Alternatively, invoke the script by its path from any working directory.
The vendor destination is always `mtb-stl/` at the integration repository
root, not inside `scripts/` or the current working directory. It contains
ordinary files, with no nested `.git` directory.

The vendor directory must be clean before an import. If migrating an old
independent vendor checkout, preserve it outside this repository first.
The importer refuses to overwrite a nested checkout or local asset changes.

Inspect imported changes from the integration repository root:

```sh
git status --short -- mtb-stl
git diff -- mtb-stl
```

## Updating the vendor release

1. Verify the public release tag and set both `MTB_STL_VERSION` and
   `MTB_STL_REVISION` in [update_assets.py](update_assets.py). Use the full
   version from upstream `props.json` (currently `3.7.0.7205`) and the full
   verified upstream commit SHA. The corresponding tag omits the build
   number: `release-v3.7.0`.
2. Preserve any local vendor changes and ensure the asset directory is clean. Run
   `python scripts/update_assets.py` from the integration repository root.
   The script verifies the public tag's exact commit and the full version in
   `props.json`, then replaces the asset directory with an export of that
   release. Files removed upstream are also removed locally. Upgrades and
   downgrades both follow the script's pin.
3. Review the vendor diff and validate the adaptation on the supported
   boards, using the SDK samples. Update the release information in the
   [top-level README](../README.md). Successful asset verification does not
   replace build and hardware validation.
4. Review and commit `mtb-stl/`, the script and release documentation together.
   Include the vendor license and notices unchanged. Review new files with
   `git status` as well as `git diff`; untracked files do not appear in a
   normal diff. Commit or preserve the imported changes before rerunning.
   Publish the integration revision before updating the SDK manifest to it.

## Verification and failure handling

Each maintainer run uses GitHub to verify and download the pinned release.
The script exports Git blobs without checkout newline conversion or local
Git metadata. Source bytes and executable permissions are preserved; no
vendor code is patched.

Imports are prepared in a temporary directory before replacing the assets.
The script refuses nested repositories, submodules, symlinks, local asset
changes (including staged, untracked and ignored files), mismatched release
tags and incorrect version metadata. Unsupported archive entries also stop
the import. Failures before replacement leave the existing assets unchanged.

During replacement the previous directory is saved as `.mtb-stl-backup` and
restored if installing the new directory fails. If recovery cannot finish,
the backup is retained for manual recovery; preserve or restore it before
rerunning. Errors return a nonzero exit status. The script never stages,
commits or pushes, and does not change adaptation or SDK files.

Normal builds and developer setup do not run the importer. Do not publish a
version change until source comparison, build and hardware validation pass.

The [flash checksum script](../zephyr-adaptation-layer/scripts/patch_flash_checksum.py)
has a different purpose: it embeds the firmware's flash-test reference during
the build. It is not an asset updater and remains wired into the build.
