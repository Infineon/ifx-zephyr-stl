Infineon Zephyr STL integration
##############################

This repository combines unchanged upstream ModusToolbox Safety Test Library
3.6.0 with the POST framework and the Infineon Zephyr adaptation. Only this
repository needs to be hosted internally. The vendor repository is fetched
directly from GitHub.

Layout
******

* ``mtb-stl/``: independent Git checkout from https://github.com/Infineon/mtb-stl.git,
  fetched by the Python updater and pinned in that script to ``release-v3.6.0``, commit
  ``13e04f7748c481677f048bd836e4be9885ac8243``.
  This checkout is ignored by the integration repository, not tracked as a submodule.
* ``zephyr-adaptation-layer/``: normal tracked directory containing POST
  wrappers, public APIs, compatibility headers, linker scripts and checksum
  tooling. It is not a separate repository and is not copied into vendor code.
* ``subsys/post/``: generic POST framework, shell commands, userspace support
  and the linker section that collects and orders registered tests.
* ``include/zephyr/post/``: public POST framework and vendor-registration APIs.
* ``dts/bindings/``: the ``infineon,mtb-stl`` devicetree binding.
* ``zephyr/module.yml``: registers the framework, adaptation and binding as the
  ``mtb-stl`` Zephyr module, preserving existing Kconfig options and public
  include paths.
* ``update_assets.py``: developer setup and release-maintenance tool for verifying
  the configured upstream release and cloning or updating the vendor checkout.

Getting the integration
***********************

The SDK manifest lists only ``ifx-zephyr-stl`` for this integration. Vendor
sources are fetched separately by the script, not by west. From the west
workspace, with its Python environment activated, run:

.. code-block:: shell

   west update ifx-zephyr-stl
   python modules/lib/ifx-zephyr-stl/update_assets.py
   west build -b kit_psc3m6_eval -d build-post-core \
     ifx-zephyr-sdk/samples/post/post-mtb-stl

The example above targets PSC3M6. Sample configurations for PSoC4 and PSC3M5
are also available.

West checks out only the internal integration repository. Neither a full
``west update`` nor ``west update ifx-zephyr-stl`` fetches the vendor sources
or executes the script. ``mtb-stl`` is not a west project, so
``west update mtb-stl`` is not available.

A plain Git clone contains the POST framework, adaptation and integration tooling.
Run ``python update_assets.py`` inside that clone to fetch the vendor sources;
the updater itself does not require a west workspace. It uses only Python 3's
standard library and the Git CLI, with network access to GitHub. No PyYAML,
wget or GitPython package is needed.

Run the updater again after updating the integration, since the configured
vendor revision may have changed. Normal builds do not fetch or update assets.
To inspect vendor changes, use ``git -C mtb-stl status`` or ``git -C mtb-stl diff``
inside the integration repository; the parent repository ignores that checkout.

The old ``modules/lib/mtb-stl`` fork is no longer a west project. Preserve any
local work there; the SDK does not delete it. Do not explicitly include both
the old fork and this integration in ``ZEPHYR_MODULES`` or ``EXTRA_ZEPHYR_MODULES``,
because both provide the same Zephyr module.

POST framework integration
**************************

This module supplies ``CONFIG_POST``, the ``<zephyr/post/post.h>`` and
``<zephyr/post/post_vendor.h>`` headers, boot initialization, runtime APIs,
shell commands and userspace syscall generation. It also registers the
``infineon,mtb-stl`` binding through its devicetree root. Applications do not
need additional include paths, linker scripts or binding paths.

Initialization-level execution is internal to the framework's boot hooks,
not exposed as an application API for repeating boot tests.

Enable ``CONFIG_POST=y`` to use the framework with application-defined tests.
The framework does not require the vendor checkout when
``CONFIG_POST_VENDOR_MTB_STL`` is disabled. Enable that option and fetch the
vendor assets to use the Infineon test wrappers. With ``CONFIG_POST=n``, neither
the framework nor the wrappers are compiled.

Do not combine this module with a Zephyr tree that still defines the same POST
framework, public headers, linker section or ``infineon,mtb-stl`` binding.
Those definitions have moved here and must have only one provider. This move
does not replace the separate Zephyr board, SoC, HAL or peripheral-driver
changes required by the Infineon tests, including the I2C and SAR ownership APIs.

Updating the vendor release
***************************

The script is the source of the vendor version and defaults to ``3.6.0`` and
its verified upstream commit. The SDK manifest has no vendor revision to update.
For a new release, maintainers must:

1. Verify the public release tag and set both ``MTB_STL_VERSION`` and
   ``MTB_STL_REVISION`` in ``update_assets.py``.
2. Ensure the vendor checkout has no local changes. Run ``python update_assets.py``
   using the script's path from any working directory. It verifies the public
   tag's exact commit and clones missing assets or switches an existing clean
   release checkout to that commit in detached-HEAD mode. Both upgrades and
   downgrades follow the script's pin. An already matching checkout is verified
   without cloning or fetching again.
3. Review the vendor diff and validate the adaptation on the supported boards.
   Update the release information in this README.
4. Review and commit ``update_assets.py`` and the release documentation in this
   repository. Do not stage the vendor checkout. If the SDK pins the integration
   to a tag or commit, update that integration revision as well.

The script refuses dirty vendor checkouts, unexpected URLs, mismatched release
tags and existing commits that do not match a published upstream release.
It does not replace nonempty directories lacking a Git checkout or overwrite
ignored files when switching revisions. Local adaptation and SDK edits remain
untouched. It never stages files, creates commits or pushes.
Every run verifies the configured release against GitHub before cloning or updating,
so network access is required even when the local checkout already matches.

Fresh clones are prepared in a temporary directory and moved into place only
after verification. Failed cloning or release verification leaves the destination
unchanged. Existing checkouts are switched only after the fetched release has
been verified. Errors return a nonzero exit status; fix the reported problem
before rerunning. Do not publish a version change until validation passes.

``zephyr-adaptation-layer/scripts/patch_flash_checksum.py`` has a different
purpose: it embeds the firmware's flash-test reference during the build.
It is not an asset updater and remains wired into the build.

Validation
**********

Verify the configured release and clone or update the local vendor checkout:

.. code-block:: shell

   python update_assets.py

Successful asset verification does not replace build and hardware validation.

Build and validate the SDK STL samples on the supported boards.

See the `adaptation contract <zephyr-adaptation-layer/README.rst>`_ for test
coverage, startup provisioning and application-owned peripheral recovery.
Upstream license and release information remain in
`mtb-stl/LICENSE <mtb-stl/LICENSE>`_ and `mtb-stl/RELEASE.md <mtb-stl/RELEASE.md>`_.
Vendor component certification does not establish certification of this
adaptation or an application using it.
