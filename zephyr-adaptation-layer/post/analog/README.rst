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
Its contract depends on the hardware path; the PSoC4 SAR protection below
does not apply to the PSC3M5 HPPASS driver.

PSC3M5 internal two-point check
================================

The MCPASS v1 path requires a ready ADC and CSG device, 12-bit ADC channel 13,
internal reference, gain 1, and single-ended input. The ``analog_test`` node
selects the CSG and DAC slice; ``zephyr,user`` supplies the ADC spec.
The sample uses CSG0 slice 0, SAR group 0, and firmware triggers 0 and 1.
No external source or jumper is required.

After a driver channel setup and prime read, the wrapper routes the DAC
internally to the ADC and checks DAC codes 341 and 682 against ADC counts
1365 and 2730. Both points must pass. The tolerance
``CONFIG_POST_MTB_STL_HPPASS_ADC_ACCURACY`` defaults to +/-100 counts
(range 0 to 682). These are ratio checks using the configured reference,
not independent absolute-voltage or reference-accuracy measurements.
``CONFIG_POST_ADC_REF_VOLTAGE2`` does not select a single point on PSC3M5.

Device/setup/prime-read errors, stimulus timeout, comparison failure, or
disconnect failure produce FAIL. After acquiring the internal route, the
wrapper's exit path stops the DAC and attempts to disconnect it; a disconnect
error is reported. It does not restore the previous DAC configuration,
waveform, or ADC sequence. Keep other ADC/DAC/routing users excluded and
restore their configuration before reuse. There is no SAR-style bypass guard
for these HPPASS raw-hardware operations.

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

When ``CONFIG_ADC`` is enabled, the wrapper first calls the public
``int ifx_sar_set_stl_bypass(const struct device *dev, bool bypass)`` API
declared in ``<zephyr/drivers/adc/infineon_sar.h>``. Applications include the
same header and must check the return value. This API applies only to the
Infineon SAR driver, not the HPPASS or AutAnalog SAR drivers.
If takeover fails, it logs the error and returns POST ERROR before test-side
register writes. Successful takeover masks the driver's IRQ and records STL
ownership. The test then installs its SAR channel/reference/averaging/routing
configuration. Vendor comparison success maps to PASS and mismatch to FAIL.

The SAR driver's protection is compiled only with ``CONFIG_POST``:

* Takeover/release uses the existing ADC context semaphore with ``K_NO_WAIT``.
  An active read/channel setup or busy SAR returns ``-EBUSY`` without changing
  ownership. Null/unready device, ISR context, and duplicate state requests
  return ``-ENODEV``, ``-EWOULDBLOCK``, and ``-EALREADY``, respectively.
* The semaphore is released before STL executes. Synchronous/asynchronous
  reads and channel setup can obtain it and reject STL-owned hardware with
  ``-EBUSY``, rather than starting a conversion with its IRQ masked.
  A rejected asynchronous request returns the error directly; it does not
  submit a conversion or produce a completion signal.
* Reads return ``-EIO`` if ownership has been released but the driver's IRQ
  is still disabled. Ordinary driver behavior is unchanged with
  ``CONFIG_POST=n``; the bypass API and ownership checks are absent.

The wrapper never releases bypass automatically after takeover, including
PASS, comparison FAIL, initialization ERROR, and shutdown timeout.
Initialization-error cleanup stops conversion and waits for idle before
disabling the SAR. If shutdown times out, it reports the need for recovery
and does not forcibly disable a busy SAR.

Recovery must serialize all clients and external triggers, restore an idle
SAR and its complete runtime configuration, and only then call the public
driver-specific API with ``false`` and check its return. Release clears pending EOS,
invalidates the cached sequence-routing mask, and restores the previous IRQ
enable state. It does not restore or validate all runtime registers; clearing
bypass alone is not recovery. Channel setup cannot be used to bypass this
restriction while ownership is retained. The sample provides no complete
reinitialization API or automatic restore sequence. Full recovery ownership
remains an architectural decision.

Other MCPASS versions
======================

The non-v1 MCPASS branch primes the configured ADC and checks one expected
count selected by ``CONFIG_POST_ADC_REF_VOLTAGE2``. It does not generate the
PSC3M5 two-point stimulus. Validate that platform's routing, stimulus, and
driver contract separately; the shipped PSC3M5 sample is not proof of support.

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

The wrapper does not reconfigure the comparator or install a bypass, so there
is no test-owned driver restore sequence. Remove test stimulus or restore
application wiring/routing as required before normal use; do not disturb a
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

Unlike the ADC two-point wrapper, this wrapper does not disconnect the
internal route on exit, including early failures after routing. The vendor
routine stops the DAC during its vector sequence, but the wrapper does not
restore the DAC trigger/mode configuration or previous ADC sequence and
does not guarantee complete cleanup on every error.
Reserve the entire shared path, quiesce it after the test, disconnect the
test route, and restore ADC/DAC/trigger configuration before other clients
use it. There is no automatic caller-rejection mechanism for this wrapper.
The global POST polling timeout is not an overall deadline for the vendor
DAC routine, which also contains a SAR-busy wait without a wrapper deadline.
