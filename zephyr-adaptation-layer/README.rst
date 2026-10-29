Zephyr POST adaptation
#####################

The wrappers in ``post/`` register selected upstream tests with the POST
framework provided by this module's ``../subsys/post/`` directory. Public
framework headers are in ``../include/zephyr/post/`` and the devicetree binding
is in ``../dts/bindings/``; these are not supplied by Zephyr core.
Enable ``CONFIG_POST``, ``CONFIG_POST_VENDOR_MTB_STL``, individual options in
``Kconfig``, and the required drivers and devicetree nodes. Test options alone
do not supply wiring, reserve hardware or provide recovery.

Vendor sources are compiled from the sibling ``../mtb-stl/`` Git checkout,
fetched explicitly by ``../update_assets.py`` rather than by west.
Compatibility headers, public APIs, linker scripts and wrappers are compiled
from this directory. Upstream sources are not overwritten or patched.

The `SDK samples <../../../../ifx-zephyr-sdk/samples/post>`_ provide board
configurations for ``cy8cproto_041tp``, ``kit_psc3m5_evk`` and ``kit_psc3m6_eval``.
PSC3M6 configurations cover core, TCPWM, UART, SPI and I2C tests; comparator
and DAC samples target PSC3M5. Links assume the standard west workspace layout.
These examples do not establish qualification on other devices.

Test documentation
******************

* `CPU <post/cpu/README.rst>`_: registers, program counter, program flow, FPU.
* `Memory <post/memory/README.rst>`_: RAM March, stack tests, flash checksum.
* `System <post/system/README.rst>`_: startup reference, WDT, interrupt, clock, DMA.
* `GPIO <post/gpio/README.rst>`_: selected-pin pull-up/pull-down checks.
* `TCPWM <post/tcpwm/README.rst>`_: counter, PWM duty cycle, software gate/kill.
* `SCB <post/scb/README.rst>`_: I2C, SPI, UART loopback and communication.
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

I2C and PSoC4 SAR ADC retain bypass while recovery is pending. Their
``CONFIG_POST``-gated guards reject controller transfers or ADC reads/channel
setup. Public APIs are declared in ``<zephyr/drivers/i2c/infineon.h>`` and
``<zephyr/drivers/adc/infineon_sar.h>``. Clearing bypass is not reinitialization.
Other I2C configuration, target, recovery and PM operations still require
application serialization. See the SCB and analog documentation.

The samples report results but do not implement complete recovery. Do not
resume normal use if safe recovery cannot be established.

Startup provisioning
********************

Normal boot verifies the saved reference; it never saves one automatically.
Blank storage reports ERROR. The optional ``mtb_stl_startup_provision()`` API
explicitly writes blank reference storage, refuses overwrite and verifies
the write. Reserve and preserve that storage and provision at the same
register-state checkpoint used by verification. See the
`system contract <post/system/README.rst>`_ before commissioning.
