..
   SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
   SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.

   SPDX-License-Identifier: Apache-2.0

Analog POST tests
#################

See the `module README <../../README.rst>`_ for common ownership and result
rules. ADC, comparator, and PSC3M5 DAC wrappers run at ``APPLICATION``,
priority 50. The PSC3M6 DAC wrapper runs at ``POST_KERNEL``, priority 50.
None has runtime permission. ADC and DAC can share ADC0, CSG0, routing, and trigger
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
the channel selected by ``comparator_test`` / ``comparator``. This tests
LPCOMP, not the HPPASS CSG comparator. The PSC3M5 and PSC3M6 samples select
``lpcomp0_0`` with positive input P8.0 and negative input P8.1.

Two-state GPIO stimulus
======================

Enabling ``CONFIG_POST_MTB_STL_COMPARATOR`` always runs the two-state test.
It requires GPIO and comparator driver support on PSC3M5 or PSC3M6.
The ``comparator_test`` node must specify the ``comparator`` phandle, two
``input-gpios`` (positive then negative), and two ``stimulus-gpios`` endpoints A/B.
Every GPIO controller and pin is read from this configuration; the wrapper
does not fix a GPIO port or comparator channel.
Three equal 10-kohm resistors
connect A -- R -- V+ -- R -- V- -- R -- B. The samples use P8.2/P8.3 as A/B;
see the sample README for board connector locations.

The wrapper configures the selected input GPIOs as analog high-Z, then drives A/B LOW/HIGH
and HIGH/LOW. After 1 ms settling per polarity, it calls the unchanged
vendor ``SelfTests_Comparator()`` with the predetermined LOW and HIGH
expectations respectively. Both must match in the same invocation for PASS;
a constant HIGH or LOW output cannot pass. The expected values are not
derived from the observed output. There is no single-state test or
separate GPIO-stimulus enable option.

This uses dedicated GPIO inputs, normal power, direct output, and disabled
comparator interrupts, checked using the named devicetree enum values.
The input GPIOs must describe the selected channel's physical positive and
negative pads; devicetree does not create new analog connections. On these
devices channel 0 uses P8.0/P8.1 and channel 1 uses P8.2/P8.3.
Stimulus outputs may use other available GPIOs; all four pins must be distinct.
The wrapper does not switch AMUX routing or depend on the
previously unvalidated GPIO-to-AMUX path. A wrong output or unready comparator
produces FAIL; GPIO readiness, configuration, write, or release errors
produce ERROR. Both count as failures.

Reserve the comparator and all four pins exclusively for boot POST. Do not
connect divider endpoints to fixed supply rails or another driver. No
concurrent comparator, GPIO, trace, or peripheral client may use these pins;
the samples disable LPCOMP channel 1, whose inputs share P8.2/P8.3.
After setup starts, cleanup attempts to disconnect both stimulus outputs on
every exit. It continues to release the second even if releasing the first
fails. The inputs remain analog high-Z. Previous pin configuration is not
saved or restored; reconfigure application resources before reuse, and
correct any release failure and reset before normal operation.

The resistor network needs hardware validation on each board. PASS is a
two-state functional check, not proof of open-wire detection, threshold
accuracy, hysteresis or timing. Floating inputs have undefined behavior.

DAC internal loopback
**********************

PSC3M5 CSG DAC
=============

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

PSC3M6 standalone R2R DACs
=========================

On MCPASS v3, ``CONFIG_POST_MTB_STL_DAC`` checks standalone 12-bit DAC0 and
DAC1, not the CSG DACs. Each DAC is tested at codes 1365 and 2730 against
matching SAR results, with +/-100 counts tolerance. Internal readback uses
AN_A5 / SAR channel 5 for DAC0 and AN_B5 / channel 18 for DAC1. No jumper is
required; keep output pads unloaded and free of external drivers.
Validate on target hardware.

Set ``dacs = <&dac0 &dac1>`` in ``dac_test`` and ``zephyr,deferred-init`` on
the HPPASS parent and both DACs. Disable all other HPPASS children, including
SAR and CSG, and use the board's default 180 MHz clock setup. The unchanged
vendor routine owns and resets HPPASS, so other clients/tests cannot share
it during POST. The normal ADC driver is not needed.

The wrapper runs at POST_KERNEL before MFD startup and rejects ready
drivers, enabled HPPASS IRQs, or active hardware. After every vendor call,
including failure, it clears TR0/TR1 levels, waits up to 1 ms for idle,
disables both DACs, deinitializes HPPASS, clears pending IRQs, and verifies
shutdown. Cleanup failure returns ERROR and blocks handoff; busy hardware
is not forcibly reset. Reset before reuse after a cleanup error. Vendor
failure returns FAIL after successful cleanup. The timeout cannot interrupt
a vendor call that does not return.

The vendor configuration uses firmware LEVEL triggers for SAR despite
PSC3M6 documenting them as CSG-only. The wrapper releases these levels
before waiting for idle; it does not correct or validate the vendor's
measurement configuration. This limitation remains open.

All four checks and cleanup must pass before initializing the HPPASS parent,
then DAC0/DAC1. Applications must check POST status and device readiness,
and call ``dac_channel_setup()`` before output use. Handoff errors return
ERROR without rolling back initialized devices. Previous configurations
are not restored, and runtime reruns are prohibited.

This test covers the combined standalone DAC/reference/SAR path, not
independent DAC calibration. The separate ADC POST exercises one CSG DAC
slice as stimulus; it is not a dedicated PSC3M6 CSG DAC self-test.
