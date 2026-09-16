..
   SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
   SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.

   SPDX-License-Identifier: Apache-2.0

GPIO POST test
##############

See the `module README <../../README.rst>`_ for common setup and result rules.

``CONFIG_POST_MTB_STL_GPIO`` registers ``mtb_stl_gpio`` at ``POST_KERNEL``,
priority 50, boot-only. The ``gpio_test`` devicetree node must contain
``gpio-port-masks``: each byte selects pins in the corresponding port.
At least one pin must be selected, and the list must fit the vendor port
table. The current core sample uses ``[00 00 00 03]``, selecting P3.0 and P3.1.
Recheck the overlay whenever adapting the board.

Preparation and coverage
************************

Select only pins that can safely undergo resistive pull-up and pull-down
testing. Disconnect external drivers/loads that would conflict with those
levels; exclude console, debug, power-control, and shared-peripheral pins
unless their use is explicitly accounted for. The wrapper does not provide
pin arbitration or reroute an arbitrary peripheral pin to GPIO.

``SelfTest_IO()`` reads each selected pin under pull-up and pull-down to
detect a low or high level inconsistent with the applied pull. Zero maps to
PASS; a detected short maps to FAIL. This is not a comprehensive continuity,
drive-strength, or pin-to-pin short test, and external loading can change
the result.

State after the test
********************

The vendor routine saves and restores the touched port output and drive
configuration, and on applicable secure builds the pin security mask.
It disables maskable interrupts while testing and enables them on return.
The Zephyr wrapper restricts execution to boot; do not call the vendor
routine as a general service from an arbitrary interrupt-locked context.

Unlike the SCB tests, this wrapper does not leave a driver bypass enabled.
It still cannot undo physical effects caused by temporarily changing a pin
or make a failed pin safe to use. Apply the application's failure policy
before using a pin that failed.
