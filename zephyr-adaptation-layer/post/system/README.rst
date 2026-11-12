..
   SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
   SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.

   SPDX-License-Identifier: Apache-2.0

System POST tests
#################

See the `module README <../../README.rst>`_ for common ownership and result
rules. These tests are selected by the core SDK sample. GPIO has its own
`README <../gpio/README.rst>`_.

Startup-register provisioning and verification
**********************************************

Provisioning means explicitly saving a known-good register configuration as
the persistent reference. Save it once during authorized commissioning, then
compare against that same reference on later boots and at matching runtime
checkpoints. For example, save configuration A: subsequent A compares PASS,
while unexpected B compares FAIL. Saving B before comparing would replace A
and hide the change, so neither boot nor a failed comparison may trigger a
save automatically.

``CONFIG_POST_MTB_STL_STARTUP_CFGREG`` registers only
``mtb_stl_run_startup_cfgreg`` at ``POST_KERNEL``, priority 51, with runtime
permission. It compares the vendor-selected registers against a persistent
reference without writing flash. A match reports PASS, a mismatch reports
FAIL, and blank storage or an unavailable operation reports ERROR. None of
these outcomes triggers a save. All three core sample boards enable verification and
the explicit provisioning API/shell command by default; they never save
automatically. The module's Kconfig default for provisioning remains off.

With ``CONFIG_POST_RUNTIME_TESTS=y``, applications can use
``post_run_category(POST_CAT_STARTUP_CFG_REG)`` or ``post_run_test(id)`` at
later checkpoints, or ``post run <test_id_hex>`` from the shell. Obtain the
current ID from ``post list``; there is no startup-specific shell category.
Checks are not scheduled periodically for the application. The integration
requires ``STARTUP_CFG_REGS_MODE=CFG_REGS_TO_FLASH_MODE`` at build time:
vendor CRC mode can write during verification and is not supported here.

Explicit commissioning
======================

Enable ``CONFIG_POST_MTB_STL_SAVE_STARTUP_CFGREG`` only when the application
needs the API declared in ``<mtb_stl/startup.h>``:

.. code-block:: c

   int ret = mtb_stl_startup_provision();

   if (ret == 0) {
       LOG_INF("Startup provisioning PASS");
   } else {
       LOG_ERR("Startup provisioning FAIL (%d)", ret);
   }

Call this only under explicit commissioning authorization, in thread context
after kernel initialization, at a known-good checkpoint. Enabling the option
alone never invokes it. There is no save POST entry or provisioning shell
command in the module: the caller handles the returned status, rather than
looking for a save result in ``post_get_summary()``. The core SDK sample
provides ``stl_startup save`` when both ``CONFIG_SHELL`` and the SAVE option
are enabled. It calls this API and prints PASS, NOT SAVED for nonblank
storage, or FAIL with the error code. It is never invoked by boot POST or
``post run --all``. The command captures the current runtime state, not the
earlier boot checkpoint; all checkpoint and storage restrictions below still
apply.

* ``0``: vendor write succeeded and the saved registers passed readback
  comparison.
* ``-EALREADY``: reference storage is nonblank; no write is attempted.
  This includes a corrupt or partially written reference.
* ``-EIO``: write or readback failed. Treat commissioning as failed.
* ``-EBUSY``: another startup-register operation owns the wrapper lock.
* ``-EWOULDBLOCK``: called from interrupt context.

Blank checking uses the flash controller's devicetree ``erase-value`` and
excludes the trailing checksum bytes preserved by the non-ECT vendor writer.
The controller is resolved from either the flash memory node or a
``zephyr,mapped-partition`` selected by ``zephyr,flash``. This does not
change the selected flash window or the vendor reference-storage addresses.
It is an overwrite guard, not authentication or an atomic power-fail-safe
record. A deliberately erased reference can be provisioned again; the API
provides no erase/reprovision operation. "Once" means establishing the approved
baseline, not forbidding a controlled service update for the device's entire
lifetime. Repeated calls with a nonblank reference return ``-EALREADY`` even
after reset; use verification to check that reference, not saving again.
After an interrupted write, retain the failure and use a controlled service
procedure, not an automatic retry that erases existing data.

Matching checkpoints and storage
================================

There is one baseline, not a different baseline for each initialization
stage. Provision and verify only where the selected register values should
be identical. Later legitimate changes to clocks, routing, watchdog, or GPIO
configuration can therefore cause FAIL. Saving arbitrarily in ``main()``
does not necessarily produce a valid reference for ``POST_KERNEL``.

To commission at the existing boot checkpoint, an application can register
an explicitly authorized, commissioning-only pre-test callback for this
test using ``post_register_test_hooks()``. Register it from a ``POST_KERNEL``
``SYS_INIT`` hook with priority below the POST runner's 99, resolving the
test ID using ``post_get_test_count()`` and ``post_get_test()``. Invoke the
provisioning API in that callback immediately before verification, and
handle any error. Test priority 51 is internal POST ordering, not a
``SYS_INIT`` priority. Do not authorize provisioning merely because the
reference is blank or verification failed. Remove the callback and disable
the SAVE option in normal deployed images; keep the checkpoint configuration
identical and preserve the reference across flashing.

Reserve the flash rows and, on sector-erase devices, the entire affected
sector defined in ``stl/regs/SelfTest_ConfigRegisters.h``. Check against the
image, partitions, other persistent data, and flash-checksum coverage before
calling the API; Kconfig alone does not reserve storage. Prevent register
changes and unrelated flash operations during provisioning/verification.
The wrapper lock serializes only these two wrapper operations. Only the
vendor's selected register list is checked; a passing comparison is not
continuous configuration monitoring.

Watchdog reset
**************

``CONFIG_POST_MTB_STL_WDT`` registers ``mtb_stl_wdt`` at ``APPLICATION``,
priority 50, with the destructive flag, so runtime execution is rejected.
``SelfTest_WDT()`` deliberately resets the system on the first pass through
the test. After reboot it recognizes the watchdog reset cause. Capture the
serial output across the reset; one reboot is expected.

When the vendor call returns, the wrapper clears the WDT interrupt and
disables the WDT on both pass and fail paths to avoid a continuing reset
loop. The application must configure and start its operational watchdog
after POST. Do not assume a preexisting watchdog configuration or reset-cause
history is preserved. This checks the vendor reset sequence, not the
application's complete watchdog servicing policy.

Interrupt handling
******************

``CONFIG_POST_MTB_STL_INTERRUPT`` registers ``mtb_stl_interrupt`` at
``POST_KERNEL``, priority 50, without runtime permission. The
``interrupt_test`` node selects a dedicated TCPWM through ``tcpwm`` and
provides period, compare, and interrupt-source settings.

The wrapper installs the vendor timer ISR, enables its IRQ, and programs the
counter. The vendor measures interrupt occurrences during its fixed test
interval and requests a stop afterward. Zero maps to PASS. This checks that
selected timer/IRQ path, not all vectors, priorities, or interrupt latency.

The previous timer configuration and interrupt handler are not restored.
Keep the timer and IRQ reserved, or explicitly restore both before handing
them to another client. A stopped counter alone is not a driver handover.

Clock frequency
***************

``CONFIG_POST_MTB_STL_CLOCK`` registers ``mtb_stl_clock`` at ``POST_KERNEL``,
priority 50, with runtime permission. The ``clock_test`` node supplies a
dedicated TCPWM, timing parameters, interrupt sources, and WDT ignore bits.
The vendor cross-checks the main-clock timer against WDT/ILO timing.

The wrapper installs the timer ISR, changes WDT configuration, and enables
the timer and WDT. It polls to vendor completion; a timeout or out-of-range
result produces FAIL. On normal completion or wrapper timeout it requests
the counter to stop, clears the WDT interrupt, and disables the WDT.

It does not restore the previous timer/IRQ or WDT configuration. Runtime
permission is not permission to take over a live application watchdog:
reserve these resources, serialize access, and restore/rearm the operational
watchdog afterward. The test depends on the reference oscillator and vendor
tolerance; it is not an independent precision clock calibration.

DMA transfers
*************

``CONFIG_POST_MTB_STL_DMA`` selects one implementation at ``APPLICATION``,
priority 50, without runtime permission:

* ``mtb_stl_dmac`` for ``CY_IP_M0S8CPUSSV3_DMAC`` uses the ``dma_test``
  channel, ping/pong descriptors, and software triggering.
* ``mtb_stl_dma_dw`` for ``CY_IP_MXDW`` uses DW0, the selected channel, and
  two descriptors for vendor buffer transfers.

The routines initialize test descriptors/buffers, trigger transfers, and
compare received data. Zero/``OK_STATUS`` maps to PASS. Vendor-local guards,
not ``CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS``, bound their completion polling.
An unsupported DMA IP emits a build warning and registers no DMA test;
absence from ``post list`` is not a passing DMA result.

Reserve the selected channel and trigger path; prevent concurrent use of
the test buffers or conflicting controller configuration. The wrappers do
not restore prior descriptors, channel state, interrupt status, or global
DMA enable state. Stop/quiesce the channel and reestablish the application
configuration before reuse, including after a timeout. A passing transfer
does not qualify every DMA channel or descriptor mode.
