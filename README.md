# Infineon Zephyr STL integration

This repository provides the Power-On Self Test (POST) framework and the
Infineon Zephyr adaptation for the unmodified upstream ModusToolbox Safety
Test Library (MTB-STL).

## MTB-STL version

- Full version: **3.6.0.6265** (from [mtb-stl/props.json](mtb-stl/props.json))
- Upstream: [Infineon/mtb-stl](https://github.com/Infineon/mtb-stl)
- Release tag: `release-v3.6.0`
- Commit: `13e04f7748c481677f048bd836e4be9885ac8243`

The unchanged vendor release is included in this repository as ordinary files.
It is not a nested Git repository, a submodule, or a separate west project.
Updating the SDK workspace brings in both the integration and vendor assets;
developers do not run an additional download script. The maintainer import
version and commit are pinned in
[scripts/update_assets.py](scripts/update_assets.py).

## Layout

- [mtb-stl/](mtb-stl/): unchanged upstream vendor sources, documentation and license.
- [zephyr-adaptation-layer/](zephyr-adaptation-layer/): POST test wrappers,
  public adaptation APIs, compatibility headers, linker scripts and checksum
  tooling. These files are not copied into vendor code.
- [subsys/post/](subsys/post/): generic POST framework, shell commands,
  userspace support and test-registration linker section.
- [include/zephyr/post/](include/zephyr/post/): public framework and
  vendor-registration APIs.
- [dts/bindings/](dts/bindings/): the `infineon,mtb-stl` devicetree binding.
- [zephyr/module.yml](zephyr/module.yml): registers the framework, adaptation
  and binding as the `mtb-stl` Zephyr module.
- [scripts/](scripts/): vendor asset updater and maintainer instructions.

## Documentation

- [SDK setup and builds](../../../ifx-zephyr-sdk/README.md#mtb-stl-post-tests)
  (link assumes the standard west workspace layout).
- [Maintaining MTB-STL assets](scripts/README.md).
- [Adaptation and test contracts](zephyr-adaptation-layer/README.rst):
  framework integration, test coverage, startup provisioning and peripheral
  ownership.

Upstream license and release information are in [mtb-stl/LICENSE](mtb-stl/LICENSE)
and [mtb-stl/RELEASE.md](mtb-stl/RELEASE.md). Vendor component certification
does not establish certification of this adaptation or an application using it.
