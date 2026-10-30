..
   SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
   SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.

   SPDX-License-Identifier: Apache-2.0

SCB POST tests
##############

See the `module README <../../README.rst>`_ for common result and recovery
rules. I2C, SPI, UART loopback, and UART communication all run at
``APPLICATION``, priority 50, without runtime permission. Their sample
READMEs specify the board jumpers. Use dedicated SCBs and keep the console
on a different instance.

Reserve the SCBs, pins, clocks, IRQs, and any test timer before POST. Do not
start application transfers while the wrappers or their ISRs own these
resources. Only I2C implements the deferred-driver handoff described below.
SPI and UART require application/platform recovery before normal use.

I2C master/slave
*****************

``CONFIG_POST_MTB_STL_I2C`` registers ``mtb_stl_i2c``. The ``i2c_test`` node
selects master ``scb`` and slave ``scb-slave`` instances, slave addressing,
FIFO options, and master timing. Connect SCL to SCL and SDA to SDA with
appropriate pull-ups; do not connect another active bus master.

Both SCBs must use the Infineon PDL I2C driver, have distinct NVIC IRQs, and
set ``zephyr,deferred-init`` and use separate clock dividers. The clock devices
initialize at boot independently of the deferred I2C devices. Configure their
dividers with a valid SCB frequency; the wrapper does not calculate divider
values. The samples provide 2 MHz internal SCB clocks, distinct from the SCL
bus frequency. The wrapper applies the driver's public pinctrl configuration
and assigns each clock divider, then
initializes separate STL contexts and buffers. Device/clock readiness, pin,
clock, or PDL initialization errors are reported as POST ERROR.

Deferred initialization does not remove a driver's static ISR registration.
To keep that ISR out of the vendor's interrupt-driven transfers, the wrapper
copies the current Cortex-M hardware vector table into an aligned private RAM
buffer and substitutes only the two test vectors. Zephyr direct ISRs service
the vendor calls. All other vectors are preserved, and neither Zephyr's
software ISR table nor its protected original hardware table is modified.
The MPU remains enabled. This requires VTOR, a single CPU, direct NVIC
interrupts, and disabled data caching. The buffer holds
``4 * (16 + CONFIG_NUM_IRQS)`` bytes, plus alignment padding.

The wrapper polls the vendor ``SelfTest_I2C_SCB()`` algorithm.
``PASS_COMPLETE_STATUS`` is necessary for PASS; other terminal results or
polling timeout are FAIL. Before returning, it waits a bounded time for the
test bus to become idle, disables/deinitializes both SCBs, clears pending
interrupts, and restores the original vector base and priorities. Shutdown
timeout is ERROR; it stops driving the isolated test bus and leaves both
normal drivers uninitialized.

Polling uses Zephyr busy waits and short ``WAIT_FOR()`` intervals under an
overall uptime deadline, preserving the configured timeout up to 60 seconds
without overflowing the 32-bit cycle counter on PSC3M5.

Only a vendor PASS and successful cleanup allow ``device_init()`` for the
normal drivers. Their first initialization establishes fresh driver contexts,
callbacks, pins, clocks, and interrupt state. A test FAIL/ERROR does not start
either driver. If driver initialization itself fails, POST reports ERROR;
an earlier successfully initialized SCB remains under its normal driver.
The two initializations are not an atomic transaction.

.. warning::

   Check the overall POST result and both devices' readiness before normal
   transfers, target registration, recovery, or PM operations. Driver APIs
   do not enforce the POST result. Do not access an uninitialized device or
   initialize it manually after failed POST. Defer I2C client
   devices too and initialize them explicitly after successful handoff.
   The test requires an isolated bus and exclusive pins/dividers/IRQs.

If a selected device is already ready or its IRQ is enabled on entry, the
wrapper reports ERROR without taking it over. It cannot reinitialize an
already-running driver and has no runtime permission. Reset after correcting
a failure; do not rerun the vendor routine on an active driver.

SPI loopback
************

``CONFIG_POST_MTB_STL_SPI_LOOPBACK`` registers ``mtb_stl_spi``.
``spi_loopback_test`` selects the SCB and transfer format. Connect MOSI to
MISO and disconnect other devices driving MISO; this is physical loopback,
not a validation of an external SPI device.

The wrapper installs its ISR/context, initializes and enables the SCB,
clears its FIFOs, and polls ``SelfTest_SPI_SCB()``. Complete status maps to
PASS; other final statuses or polling timeout map to FAIL. An initialization
failure is logged, but the wrapper still proceeds to the vendor test.

The SCB, IRQ, and STL configuration are not restored on exit. Quiesce them
and restore normal driver ownership before application use; FIFO clearing
does not preserve any application transaction data.

UART loopback
*************

``CONFIG_POST_MTB_STL_UART_LOOPBACK`` registers ``mtb_stl_uart_loopback``.
``uart_loopback_test`` selects a UART initialized by the board/driver.
Use the sample's TX-to-RX jumper; despite the Kconfig label, the sample
requires physical loopback and does not establish internal SCB loopback.

The wrapper stops the test context's ring buffer, aborts its receive/transmit
operations, clears FIFOs, and polls ``SelfTest_UART_SCB()``. Its vendor
completion value 3 maps to PASS; timeout or another result maps to FAIL.
Do not have driver-managed transfers or receive callbacks active on this
UART: the wrapper does not coordinate ownership with those clients.

FIFO/ring-buffer cleanup discards data and is not a restore of an active
UART session. Reestablish any required buffers, callbacks, and runtime
configuration before reuse.

UART master/slave communication
********************************

``CONFIG_POST_MTB_STL_COMM`` registers ``mtb_stl_communication``.
``uart_communication_test`` selects two SCBs and a dedicated TCPWM timeout
counter. Cross-connect master TX to slave RX and slave TX to master RX.
The configured UARTs must not be the console or the loopback instance.

The wrapper installs master, slave, and timer ISRs, initializes the vendor
protocol, and exchanges a ten-byte test payload with slave address 2.
PASS requires the vendor master state to reach ``UM_COMPLETE``.
Each wait phase separately uses ``CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS``;
the total run time can exceed one timeout interval.

The wrapper does not restore either UART, the timeout timer, or their IRQ
handlers on success, protocol failure, or timeout. Stop any pending activity,
clear pending interrupts/FIFOs as appropriate, and restore all three resources
before returning them to application drivers. This checks the test protocol
and physical link, not the application's own message protocol.
