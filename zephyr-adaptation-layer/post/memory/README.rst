..
   SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
   SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.

   SPDX-License-Identifier: Apache-2.0

Memory POST tests
#################

See the `module README <../../README.rst>`_ for common execution and result
rules. Memory layout is part of the test contract: use the core sample's
board overlay and inspect the linker map when adapting it.

Application RAM March
*********************

``CONFIG_POST_MTB_STL_RAM_MARCH`` registers ``mtb_stl_ram_march`` at
``PRE_KERNEL_1``, priority 50, boot-only and destructive. The ``ram_test``
node must reference nonoverlapping ``mmio-sram`` nodes using ``ram-region``
and ``ram-save-region``. The tested region is inside ``zephyr,sram``; the
exclusive save buffer is outside it. If the save buffer is smaller, the
tested size must be divisible by its size.

``ram_test_regions.ld`` places ordinary data/BSS in the tested region and
keeps the protected prefix, including boot stacks, noinit storage, and RAM
functions, before it. Leave sufficient prefix space. The wrapper invokes
``SelfTest_SRAM()`` with store/restore storage, preserving the previous
maskable-interrupt state around the call. Zero maps to PASS.

The supported layout requires single-core Cortex-M XIP, no userspace or
code/data relocation, and uncached, uninstrumented memory access. Build
assertions also reject stack canaries and coverage instrumentation. No DMA
or other agent may access either memory region during testing.
PASS does not cover the protected prefix or save buffer. Treat a failed
destructive memory test as a fault requiring the application's failure policy,
not as evidence that normal execution can safely continue.

Active main-stack March
***********************

``CONFIG_POST_MTB_STL_STACK_MARCH`` registers ``mtb_stl_stack_march`` at
``POST_KERNEL``, priority 50, boot-only and destructive. It is optional and
is not enabled by the current core sample board configurations.

The test uses the active main thread stack and reserves alternate storage
twice the usable main-stack size. Runtime checks require a valid active PSP,
a separate interrupt stack and backup, and proper alignment. Invalid context
returns ERROR. The test preserves live frames but destroys unused stack
contents; it restores the interrupt mask and, where applicable, PSPLIM.
It requires uncached SRAM, no SMP, and disabled stack sentinels.

Interrupt stacks and hardware guard regions are not tested. When stack
patterns are enabled, their guard blocks and reserved main-stack headroom
are excluded too. Prevent DMA or concurrent access to both the stack and
backup. A successful March result does not validate every system stack.

Main-stack guard patterns
**************************

``CONFIG_POST_MTB_STL_STACK`` registers ``mtb_stl_stack`` at ``POST_KERNEL``,
priority 50, with runtime permission. A link-time wrapper around
``arch_switch_to_main_thread`` initializes guard patterns once, before the
main thread starts, and reserves an eight-byte block at each monitored
boundary. Subsequent tests only inspect the patterns; they do not repair or
reinitialize them after failure.

The configuration requires Cortex-M multithreading and the custom
switch-to-main hook, with no SMP, userspace, LTO, stack sentinel, or
``CONFIG_THREAD_RUNTIME_STACK_SAFETY``. It selects thread stack information.
Invalid initialization can panic; missing initialized state returns ERROR;
corrupted overflow/underflow patterns produce FAIL.

Only the main stack is monitored. Schedule runtime checks in the application
if ongoing detection is required; POST does not install periodic checks.
Unused-space/high-water scanning of this stack is no longer meaningful after
pattern initialization.

Flash checksum
**************

``CONFIG_POST_MTB_STL_FLASH`` registers ``mtb_stl_flash`` at ``APPLICATION``,
priority 50, with runtime permission. The build links ``.flash_checksum``
and ``scripts/patch_flash_checksum.py`` embeds its Fletcher-64 reference
before output images are generated. Use the resulting build artifacts;
modifying covered bytes afterward invalidates the reference.

The checked interval is from the ``zephyr,flash`` base up to, but excluding,
the checksum word. The checksum itself and all later bytes are outside the
check. This is not a whole-device flash test or cryptographic authentication.
Use the logged checksum range and map file to establish coverage; do not
assume the word is at the physical end of flash.

Only standalone images at the flash base are supported. MCUboot, TF-M,
non-secure builds, code partitions, nonzero flash load offsets, and nonzero
ROM start offsets are rejected while this test is enabled.

The wrapper polls until vendor completion or
``CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS`` expires. A mismatch, invalid range,
or polling timeout produces FAIL. Runtime verification is read-only; it does
not regenerate the reference or repair flash. Serialize tests and prevent
flash erase/program operations during verification, including startup
provisioning if its storage overlaps the checked range.
