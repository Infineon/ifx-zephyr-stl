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
resources. The tests do not offer a complete automatic return to a normal
Zephyr driver, including after FAIL or timeout.

I2C master/slave
*****************

``CONFIG_POST_MTB_STL_I2C`` registers ``mtb_stl_i2c``. The ``i2c_test`` node
selects master ``scb`` and slave ``scb-slave`` instances, slave addressing,
FIFO options, and master timing. Connect SCL to SCL and SDA to SDA with
appropriate pull-ups; do not connect another active bus master.

The wrapper initializes both SCBs using separate STL contexts and buffers,
installs test ISRs, and polls ``SelfTest_I2C_SCB()``. Only
``PASS_COMPLETE_STATUS`` maps to PASS. Polling timeout logs an error and
returns FAIL. Initialization failures are assertions, not a guaranteed
recoverable POST error path.

When ``CONFIG_I2C`` is enabled, the wrapper sets
``ifx_cat1_i2c_set_stl_bypass(dev, true)`` for both devices before takeover.
The API is declared in ``<zephyr/drivers/i2c/infineon.h>`` and returns an
``int`` status that callers must check. It is available with ``CONFIG_POST``.
Takeover is serialized with driver transfers and rejected with ``-EBUSY``
if a driver operation/bus transaction is active or a target is registered.
Unregister targets and quiesce other clients before acquisition.

If either acquisition fails, the wrapper returns POST ERROR without test-side
hardware writes. If only the master was acquired, it attempts to release that
acquisition; a failed rollback is logged and leaves recovery to the caller.
Once both are acquired, neither bypass is cleared at test completion, including
FAIL or timeout. This prevents the normal driver's ISR from processing STL
transactions with the wrong context. The test IRQs themselves may remain
enabled; bypass is not a global IRQ mask.

.. warning::

   While bypass is enabled, normal controller transfers return ``-EBUSY``
   before runtime-PM activation, transfer setup, or hardware access instead of
   waiting for the bus timeout. The operation lock is released before STL runs,
   so callers can reach that check. This does not exclude configuration calls,
   target registration, bus recovery, power-management changes, or external
   bus controllers. The application must serialize those operations and keep
   both SCBs reserved throughout testing and recovery.

The bypass API also returns ``-ENODEV`` for a NULL/unready device,
``-EWOULDBLOCK`` from interrupt context, and ``-EALREADY`` for an unchanged
bypass state. On error, ownership is unchanged. With ``CONFIG_POST=n``, the
bypass API, ownership field, and transfer/ISR guards are compiled out.

Before releasing ownership, stop test activity and restore the runtime SCB
configuration, driver contexts/buffers, pin/clock settings, interrupt masks,
pending status, and driver interrupt handling for both devices. Only then
clear bypass for both using the public driver-specific API and check each
return value. Neither clearing
bypass nor an ``i2c_configure()`` call alone is documented here as a complete
recovery mechanism. The sample does not implement such recovery.

Who should own a complete restore path remains an architectural decision;
until that is implemented, keep test resources reserved or provide a
platform-specific recovery path. A PASS is not a normal-driver readiness
notification.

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

There is no I2C-style bypass or ADC-style ownership rejection in this wrapper.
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
