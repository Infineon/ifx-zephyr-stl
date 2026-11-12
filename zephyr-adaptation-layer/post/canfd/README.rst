..
   SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
   SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.

   SPDX-License-Identifier: Apache-2.0

CAN FD POST test
###############

``CONFIG_POST_MTB_STL_CANFD`` registers ``mtb_stl_canfd`` at ``POST_KERNEL``,
POST priority 45, as boot-only. It runs the unchanged ``SelfTest_CANFD()``
on one deferred channel in internal loopback, using 64-byte FD frames with
bit-rate switching. No external wiring is required. This does not test the
transceiver, bus wiring or another node.

Configuration and ownership
***************************

The ``canfd_test`` child of ``infineon,mtb-stl`` selects an ``infineon,can``
channel through ``canfd`` and supplies ``canfd-nominal-bitrate`` and
``canfd-data-bitrate``. Both arrays contain four raw PDL register values:
prescaler, timeSegment1, timeSegment2 and syncJumpWidth. These are encoded
values, not bit rates in Hz or Zephyr timing values.

The channel requires ``zephyr,deferred-init``. Its parent controller and clock
device must already be ready. Only the channel is deferred, not the parent
controller that powers Message RAM. The wrapper uses the channel's existing
pins, clock, IRQs and Message RAM offset. It does not modify the parent
controller or the shared Zephyr M_CAN driver.

The fixed PDL layout uses 588 bytes: one standard filter, two three-element
64-byte receive FIFOs, ten reserved Tx event elements and one 64-byte transmit
element. Initialization and cleanup clear only those 588 bytes. Build checks
reject an out-of-range or unaligned RAM window, invalid channel/IRQ addresses,
missing deferred initialization, and invalid timing values. Reserve the
window without overlap with any other channel; devicetree does not prevent
other code from accessing it.

When ``CONFIG_POST_MTB_STL_CANFD`` is enabled, the STL module compiles
``mtb-pdl-cat1/drivers/source/cy_canfd.c`` for PSC3M5 or
``mtb-dsl-psc3m6/pdl/drivers/source/cy_canfd.c`` for PSC3M6 from the existing
Infineon HAL checkout. Selection is automatic from the target SoC; there is
no additional download or PDL selector to enable. With the test disabled,
STL does not add either source. Other families are not enabled. No Zephyr
build-glue changes, vendor source changes or new MTB-STL release are required.

Handoff and failure
*******************

The wrapper requires both channel IRQs disabled and the Zephyr device not
ready. A private vector-table copy routes interrupt line 0 to the PDL context,
leaving Zephyr's original vectors untouched. VTOR, a single CPU, direct NVIC
interrupts and disabled data caching are required.

After the test, the wrapper disables the test IRQ, restores VTOR and its
priority, masks peripheral interrupts, deinitializes the channel and clears
peripheral/NVIC pending status. It also attempts shutdown after a partial
PDL initialization failure. Only vendor PASS and successful shutdown permit
``device_init()``. Failure leaves the Zephyr driver unavailable; a driver
initialization error is POST ERROR, not PASS. A shutdown error does not prove
the peripheral stopped: keep the channel unavailable and use platform recovery.

Check the overall POST result and device readiness before using CAN, and defer
dependent clients until after handoff. This test is not marked critical:
``CONFIG_POST_HALT_ON_FAILURE`` alone does not halt boot for its failure.
Runtime POST calls cannot repeat it.

Timing and startup reference
****************************

The vendor routine contains two ``Cy_SysLib_Delay(1000)`` calls, so boot is
blocked for approximately two seconds with correctly calibrated PDL delays.
The wrapper timeout setting does not shorten or interrupt these calls.
PSC3M6 SoC startup must refresh PDL delay calibration with
``SystemCoreClockUpdate()`` after initializing the clocks.

The CAN test applies pins and assigns the clock before the startup register
check (POST priority 51). These are POST ordering priorities, not Zephyr device
initialization priorities; the POST_KERNEL runner itself executes at 99.
Save a startup reference only from the same image and intended initialization
state. Later wrappers that change covered registers can still invalidate a
runtime-saved reference; this CAN ordering does not fix those wrappers.

The submitted prototype was reported to pass on one KIT_PSC3M5_EVK, channel 1.
PSC3M6 and the adapted implementation require on-board validation. Builds are
not evidence of a hardware PASS or safety qualification. See the
`module README <../../README.rst>`_ for common result and recovery rules.
