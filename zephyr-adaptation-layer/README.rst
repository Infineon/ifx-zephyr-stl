Zephyr POST adaptation
######################

The wrappers in ``post/`` register selected upstream tests with the POST
framework provided by this module's ``../subsys/post/`` directory. Public
framework headers are in ``../include/zephyr/post/`` and the devicetree binding
is in ``../dts/bindings/``.
Enable ``CONFIG_POST``, ``CONFIG_POST_VENDOR_MTB_STL``, individual options in
``Kconfig``, and the required drivers and devicetree nodes. Test options alone
do not supply wiring, reserve hardware or provide recovery.

Vendor sources are compiled from the sibling ``../mtb-stl/`` directory,
included unchanged in this repository and fetched with it by west.
Compatibility headers, public APIs, linker scripts and wrappers are compiled
from this directory. Upstream sources are not overwritten or patched.

The `SDK samples <../../../../ifx-zephyr-sdk/samples/post>`_ provide board
configurations for ``cy8cproto_041tp``, ``kit_psc3m5_evk``, and
``kit_psc3m6_eval``. The comparator, DAC and CAN FD samples target PSC3M5
and PSC3M6; the other six samples provide configurations for all three boards.
Links assume the standard west workspace
layout.
These examples do not establish qualification on other devices.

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
The framework does not compile vendor sources when
``CONFIG_POST_VENDOR_MTB_STL`` is disabled. Enable that option to use the
bundled Infineon test wrappers and vendor sources. With ``CONFIG_POST=n``, neither
the framework nor the wrappers are compiled.

Use exactly one provider of the POST framework, public headers, linker section
and ``infineon,mtb-stl`` binding. Zephyr supplies the board, SoC, HAL and
peripheral-driver support required by the Infineon tests.
I2C, CAN FD and classic SAR tests require ``zephyr,deferred-init`` on their devices.
Their normal Zephyr drivers start only after the vendor test and cleanup
succeed. See the resource contracts below before enabling dependent devices.

SysInt build selection
**********************

Enabling ``CONFIG_POST_VENDOR_MTB_STL`` replaces the PSoC4/CAT2 PDL
``cy_sysint.c`` or PSC3M6 PDL ``cy_sysint_v2.c`` with this module's
``cy_sysint_zephyr.c``. The module removes the exact PDL source from the
HAL target after all modules are configured;
neither Zephyr's HAL build files nor vendor sources need POST-specific edits.
An unexpected HAL target/source layout causes a configuration error.

This is build-time selection for the whole firmware, not a runtime switch
around each self-test. Without MTB-STL enabled, including builds using only
``CONFIG_POST``, the normal PDL source is used. This exclusion applies only
to PSoC4/CAT2 and PSC3M6.

The replacement provides only ``Cy_SysInt_Init()``, with an ISR table sized
to ``CONFIG_NUM_IRQS``. It does not provide other PDL SysInt APIs, including
``Cy_SysInt_SetVector()`` used by the PSC3M6 PDL SysTick implementation.
Firmware that calls these missing APIs will require an implementation to link.

Test documentation
******************

* `CPU <post/cpu/README.rst>`_: registers, APSR, CONTROL, PRIMASK, program
  counter, program flow, FPU.
* `Memory <post/memory/README.rst>`_: RAM March, stack tests, flash checksum.
* `System <post/system/README.rst>`_: startup reference, WDT, interrupt, clock, DMA.
* `GPIO <post/gpio/README.rst>`_: selected-pin pull-up/pull-down checks.
* `TCPWM <post/tcpwm/README.rst>`_: counter, PWM duty cycle, software gate/kill.
* `SCB <post/scb/README.rst>`_: I2C, SPI, UART loopback and communication.
* `CAN FD <post/canfd/README.rst>`_: boot-only internal loopback and driver handoff.
* `Analog <post/analog/README.rst>`_: ADC, comparator and DAC.

Execution and results
*********************

Tests execute at their registered boot levels. ``post_get_summary()`` reads
stored results; it does not rerun tests or recover hardware. PASS covers the
implemented check, not every possible fault or readiness for application use.
FAIL and ERROR both increase the failed count; SKIP is not a pass. Reaching
``main()`` is not proof of success.

Use ``post list`` and ``post status`` to inspect the current build. Test IDs
are assigned at link time and displayed in hexadecimal; do not reuse IDs from
another build. Runtime commands require ``CONFIG_POST_RUNTIME_TESTS``.
Only FPU, stack-pattern, flash-checksum, startup-register verification and
clock wrappers currently permit runtime execution. The other tests remain
boot-only. Runtime permission does not remove resource restrictions.

``CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS`` defaults to 1000 ms, with a range of
1 through 60000 ms. It bounds wrapper polling where used, not every vendor
call. It cannot interrupt a vendor function that does not return. DMA, PWM
and counter routines have their own timing behavior.

Resource ownership and recovery
*******************************

Reserve peripherals, pins, interrupts, clocks, trigger routes and memory
before POST. Prevent concurrent access from other threads, DMA, bus peers
and driver clients. Boot execution alone does not guarantee exclusivity.

Most peripheral tests directly program hardware or install test interrupt
handlers. Unless the domain README states otherwise, they do not restore
the application's prior configuration. Stopping a counter is not equivalent
to restoring its driver. After PASS, FAIL, ERROR or timeout, keep affected
resources unavailable until the application/platform restores hardware,
driver context, interrupts, routing and pending status.

I2C, CAN FD and classic SAR use ``zephyr,deferred-init`` on the tested devices.
Their clock devices initialize at boot; deferring a controller does not defer
its clocks. Configure the peripheral dividers for the test in devicetree.
The adaptation prepares the test resources before the normal drivers start.
After a vendor PASS and successful cleanup it restores interrupt handling and
calls ``device_init()``. A test failure or unsafe shutdown leaves the drivers
uninitialized. Driver-initialization errors are POST ERROR, not PASS.
Applications must check the overall POST result and device readiness before
using them. Defer dependent devices too, then initialize those clients after
the controller handoff; POST does not initialize them automatically.

The I2C and PSoC4 SAR sample applications report the stored POST results.
The handoff is first-time boot initialization, not reinitialization of an
active driver or a runtime
takeover service. The HPPASS ADC path and other peripheral wrappers have
their separate recovery requirements. See the SCB and analog documentation.
Do not resume normal use if safe recovery cannot be established.

Startup provisioning
********************

Normal boot verifies the saved reference; it never saves one automatically.
Blank storage reports ERROR. The optional ``mtb_stl_startup_provision()`` API
explicitly writes blank reference storage, refuses overwrite and verifies
the write. Reserve and preserve that storage and provision at the same
register-state checkpoint used by verification. See the
`system contract <post/system/README.rst>`_ before commissioning.
