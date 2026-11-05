..
   SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
   SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.

   SPDX-License-Identifier: Apache-2.0

Analog POST tests
#################

See the `module README <../../README.rst>`_ for common ownership and result
rules. All analog wrappers run at ``APPLICATION``, priority 50, without
runtime permission. ADC and DAC can share ADC0, CSG0, routing, and trigger
resources: do not combine their overlays or run concurrent clients without
explicit resource coordination.

ADC
***

``CONFIG_POST_MTB_STL_ANALOG`` registers ``mtb_stl_analog``.
Its contract depends on the hardware path; the PSoC4 SAR handoff below
does not apply to the PSC3M5/PSC3M6 HPPASS driver.

PSC3M5 and PSC3M6 internal two-point check
=========================================

The MCPASS v1 (PSC3M5) and v3 (PSC3M6) paths require ready ADC and CSG devices,
12-bit ADC channel 13 on PSC3M5 or channel 17 on PSC3M6,
internal reference, gain 1, and single-ended input. MUX0 selects input 1
on PSC3M5 and input 5 on PSC3M6 for CSG DAC observability. The ``analog_test`` node
selects the CSG and DAC slice; ``zephyr,user`` supplies the ADC spec.
The samples use CSG0 slice 0, SAR group 0, and firmware triggers 0 and 1.
Enable the matching CSG DAC child: the HPPASS drivers derive slice enable
and, on PSC3M6, group power from enabled children. The ADC node must set
``ref-internal-source`` to select VDDA. PSC3M6 uses the 10-bit CSG DAC,
not either standalone 12-bit R2R DAC.
No external source or jumper is required.

After driver channel setup and a prime read, the wrapper routes the DAC
internally to the ADC and checks DAC codes 341 and 682 against ADC counts
1365 and 2730. Both points must pass. The tolerance
``CONFIG_POST_MTB_STL_HPPASS_ADC_ACCURACY`` defaults to +/-100 counts
(range 0 to 682). These are ratio checks using the configured reference,
not independent absolute-voltage or reference-accuracy measurements.
``CONFIG_POST_ADC_REF_VOLTAGE2`` does not select a single point on either board.

Device/setup/prime-read errors, stimulus timeout, comparison failure, or
disconnect failure produce FAIL. After acquiring the internal route, the
wrapper's exit path stops the DAC and attempts to disconnect it; a disconnect
error is reported. It does not restore the previous DAC configuration,
waveform, or ADC sequence. Keep other ADC/DAC/routing users excluded and
restore their configuration before reuse. These HPPASS raw-hardware operations
have no driver-access guard or deferred-initialization handoff.

PSoC4 external-input check and ownership
=========================================

The sample selects ADC0 channel 0 on P2.0. Apply a stable VDDA/3 input, or
2*VDDA/3 with ``CONFIG_POST_ADC_REF_VOLTAGE2=y``, within the board's electrical
limits and with a common ground. The supplied configuration uses 5000 mV
VDDA/reference constants; when adapting supply/reference settings, keep
``cycfg.h``, ``cybsp.h``, devicetree, and the stimulus consistent.
The vendor's ADC tolerance applies here, not the HPPASS tolerance option.
One selected voltage is checked per invocation; there is no automatic
two-point stimulus on this path.

The classic ``infineon,sar-adc`` device must set ``zephyr,deferred-init`` and
provide pinctrl and an initialized clock divider. Enable
``CONFIG_ADC_INFINEON_SAR`` and ``CONFIG_PINCTRL`` for this path.
The wrapper checks that
the normal driver is not ready and its IRQ is disabled before test-side
hardware writes. It applies the pins, assigns the clock, and installs the
test's SAR channel/reference/averaging/routing configuration. The normal
driver's static ISR remains connected but cannot consume the conversion's
EOS status because its NVIC line stays disabled.

The vendor comparison produces PASS or FAIL. On every configured
exit path, the wrapper stops conversion and waits for idle with the configured
timeout. It then disables and deinitializes the SAR, including test routing,
and clears EOS and the pending NVIC interrupt. Shutdown timeout is ERROR;
the wrapper does not forcibly disable a busy SAR or start the normal driver.
Setup and deinitialization errors are also ERROR.

Only vendor PASS and successful cleanup allow ``device_init()``. The normal
SAR driver then initializes its own configuration/context and enables its
IRQ. Driver-initialization failure is POST ERROR. Test FAIL/ERROR leaves the
device uninitialized. This is first-time initialization, not restoration of
a previous application sequence.

Applications must check the POST result and device readiness before channel
setup or reads; driver APIs do not enforce the POST result.
Defer dependent devices and initialize them only after handoff.
Keep other hardware users and external triggers
excluded during POST. An already-ready device or enabled IRQ is rejected,
not taken over. Correct failures and reset rather than calling
``device_init()`` to bypass a failed test.

Other MCPASS versions
======================

MCPASS platforms other than v1 and v3 prime the configured ADC and check one expected
count selected by ``CONFIG_POST_ADC_REF_VOLTAGE2``. It does not generate the
two-point stimulus. Validate that platform's routing, stimulus, and
driver contract separately; the shipped samples are not proof of support.

Comparator
**********

``CONFIG_POST_MTB_STL_COMPARATOR`` registers ``mtb_stl_comparator`` and uses
the ready ``lpcomp0_0`` device. The PSC3M5 overlay selects LPCOMP0 channel 0,
positive input P8.0 and negative input P8.1.

``CONFIG_POST_COMP_EXPECT_HIGH=y`` expects positive above negative; disabling
it expects the opposite. Supply stable inputs within the specified
common-mode range. An unready device or wrong output produces FAIL.

The current vendor call only reads and compares the output. It does not
switch inputs, sweep voltage, or verify both HIGH and LOW in one invocation.
A stuck output matching the configured expectation can pass. Testing the
opposite state requires a separate stimulus/expectation and run; automatic
AMUX input swapping is not implemented.

The wrapper reads the comparator without reconfiguring it. Remove test
stimulus or restore application wiring/routing as required before normal use;
do not disturb a
live comparator client while applying test voltages.

DAC internal loopback
**********************

``CONFIG_POST_MTB_STL_DAC`` registers ``mtb_stl_dac``. The PSC3M5 sample uses
ADC/DAC drivers and CSG0 DAC slice 0 routed internally to ADC0 channel 13,
SAR group 0, firmware trigger 0 for ADC, and trigger 1 for DAC.
``dac_test`` selects the CSG/slice and ``zephyr,user`` supplies the ADC spec.
No external DAC-to-ADC jumper is required.

The vectors are DAC 0/511/1023 against ADC 0/2047/4095, with +/-50 ADC-count
tolerance. All three vendor checks must succeed for PASS. Device, routing,
setup, prime-read, or comparison errors produce FAIL. This measures the
combined DAC/reference/ADC path; it is not an independent DAC calibration.

The wrapper does not disconnect the internal route on exit, including early
failures after routing. The vendor routine stops the DAC during its vector
sequence, but the wrapper does not
restore the DAC trigger/mode configuration or previous ADC sequence and
does not guarantee complete cleanup on every error.
Reserve the entire shared path, quiesce it after the test, disconnect the
test route, and restore ADC/DAC/trigger configuration before other clients
use it. There is no automatic caller-rejection mechanism for this wrapper.
The global POST polling timeout is not an overall deadline for the vendor
DAC routine, which also contains a SAR-busy wait without a wrapper deadline.
