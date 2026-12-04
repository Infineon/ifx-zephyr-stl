..
   SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
   SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.

   SPDX-License-Identifier: Apache-2.0

CPU POST tests
##############

See the `module README <../../README.rst>`_ for common setup, result meanings,
and runtime restrictions. The core SDK sample enables the applicable CPU
tests; none requires external wiring.

CPU register checkerboard
*************************

``CONFIG_POST_MTB_STL_CPU_REGS`` registers ``mtb_stl_cpu_regs`` at
``POST_KERNEL``, priority 50, boot-only. ``SelfTest_CPU_Registers()`` runs the
vendor assembly checkerboard test; zero maps to PASS and nonzero to FAIL.
The vendor wrapper disables maskable interrupts for the register test and
enables them before returning. It is not an application callable service for
arbitrary interrupt-locked contexts, nor an exhaustive CPU instruction test.
No peripheral recovery is required.

APSR, CONTROL and PRIMASK
*************************

These tests require MTB-STL 3.7 or later and support Cortex-M0+ (PSoC4) and
Cortex-M33 (PSC3M5/PSC3M6). Architecture support does not establish
device-specific safety qualification.

All run boot-only at ``POST_KERNEL``, priority 50, in privileged Thread mode.
Zero maps to PASS. Any returned nonzero status, including incorrect usage,
maps to FAIL. No wiring or devicetree resources are needed.

* ``CONFIG_POST_MTB_STL_APSR`` registers ``mtb_stl_apsr``. Complementary
  patterns and branches check N/Z/C/V, plus Q on Thumb-2 and GE with DSP.
  Q/GE are preserved. N/Z/C/V need not survive a function call.
* ``CONFIG_POST_MTB_STL_CONTROL`` registers ``mtb_stl_control``. It checks
  MSP/PSP selection and a private-stack push, plus FPCA in FPU builds and
  SFPA in Secure FPU builds. nPRIV is excluded. It restores PRIMASK and
  verifies stack/control restoration, including PSPLIM on Cortex-M33.
  The shared test stack requires single-core execution.
* ``CONFIG_POST_MTB_STL_PRIMASK`` registers ``mtb_stl_primask``. It checks
  zero/one readback and restoration of the original mask. It temporarily
  unmasks interrupts, so do not call it from an interrupt-locked section.
  It does not test interrupt delivery or change BASEPRI.

.. warning::

   If CONTROL cannot verify stack/control restoration, it loops with
   interrupts disabled. Software timeouts cannot recover this. Automatic
   recovery needs a watchdog that is already running when ``POST_KERNEL``
   tests execute; POST does not start one for this test. Otherwise, manual
   reset is required.

   FP-bit testing remains enabled. While CONTROL clears FPCA, an NMI/HardFault
   handler using the FPU can corrupt a live FP context. Avoid FPU use in these
   handlers during the test.

Program counter
***************

``CONFIG_POST_MTB_STL_CPU_PC`` registers ``mtb_stl_cpu_pc`` at
``POST_KERNEL``, priority 50, boot-only. ``SelfTest_PC()`` calls two helpers
at the addresses selected by ``cpu_pc_test`` properties ``pc5555-address``
and ``pcaaaa-address`` and checks their distinct results.

This requires Cortex-M, XIP, and no ROM-start relocation.
``cpu_test_sections.ld`` reserves the flash gaps needed to place these
helpers; ordinary code follows the second helper. Use the board overlay and
inspect the linked layout before changing addresses. PASS covers these
execution paths, not every instruction address. There is no peripheral state
to restore.

Program flow
************

``CONFIG_POST_MTB_STL_PROGRAM_FLOW`` registers ``mtb_stl_program_flow`` at
``POST_KERNEL``, priority 50, boot-only. ``SelfTest_PROGRAM_FLOW()`` updates
complementary counters along its own instrumented control path and checks
their consistency. It does not instrument or continuously monitor application
control flow. Zero maps to PASS; no peripheral recovery is required.

FPU registers
*************

``CONFIG_POST_MTB_STL_FPU`` together with ``CONFIG_FPU`` registers
``mtb_stl_fpu`` at ``POST_KERNEL``, priority 50. The SoC must have an FPU;
the PSoC4 sample does not enable this test. The vendor assembly routine checks
the floating-point registers and returns zero for PASS.

This is the CPU-domain test marked ``POST_FLAG_RUNTIME_OK``. Run it from the
supported POST thread context, not an ISR or an externally interrupt-locked
section: the vendor wrapper disables and then enables maskable interrupts.
It checks registers, not floating-point arithmetic accuracy or the complete
application's floating-point context handling.
