..
   SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
   SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.

   SPDX-License-Identifier: Apache-2.0

TCPWM POST tests
################

See the `module README <../../README.rst>`_ for common ownership and result
rules. All three tests run at ``APPLICATION``, priority 10, without runtime
permission. The TCPWM sample selects separate instances for each test.
Do not share them with application counter/PWM users or the system-domain
clock/interrupt tests.

Counter
*******

``CONFIG_POST_MTB_STL_COUNTER`` registers ``mtb_stl_counter``.
``counter_test`` selects the ``tcpwm`` device and initial period, compare,
and interrupt settings. No external jumper is required.

The wrapper stops the selected counter, installs the vendor configuration
and IRQ handling, and calls ``SelfTest_Counter_Timer()``. The vendor checks
counter progress and interrupt completion within its own timeout; zero maps
to PASS. The test changes period, compare, and counter values, rather than
validating the application's current configuration.

On PSoC4 and PSC3M6, the build defines ``NDEBUG`` only for the vendor counter
source. This selects its explicit counter/ISR initialization calls; otherwise
``CY_NO_ASSERT`` can discard those calls inside ``CY_ASSERT()``. The vendor
measurement and PASS/FAIL checks remain enabled.

No full deinitialization or restoration is performed. The vendor ISR can
disable the counter on completion, but failure paths and retained IRQ/
configuration state still require explicit quiescing and reinitialization
before reuse.

PWM duty cycle
**************

``CONFIG_POST_MTB_STL_PWM`` registers ``mtb_stl_pwm``. The ``pwm_test`` node
provides the TCPWM, PWM configuration, and ``pwm-in-gpios`` input.
The vendor programs a nominal one-third duty cycle and compares sampled
LOW/HIGH counts; its accepted ratio is strictly between 1.875 and 2.125.

* PSoC4/M0S8 reads a physical GPIO input. The sample requires a jumper from
  P2.2 output to P2.3 input.
* PSC3M5/MXTCPWM v2 and PSC3M6/MXTCPWM v3 read internal line-output status.
  The wrapper selects the
  PWM comparator as the line source. No feedback jumper is required; the
  configured P4.2 output can toggle, but P6.4 is not sampled by this path.
  PASS does not validate external pin continuity.

The vendor uses its own measurement timing/timeout. The wrapper logs some
initialization errors but ultimately maps the vendor measurement result to
PASS/FAIL; inspect diagnostics as well as the summary.
It does not call the vendor deinitialization routine or restore the prior
PWM, pin, or interrupt state. Reserve the output during testing and restore
the intended runtime configuration before reuse.

PWM software gate/kill
***********************

``CONFIG_POST_MTB_STL_PWM_GATEKILL`` registers ``mtb_stl_pwm_gatekill`` and
requires the corresponding Infineon PWM driver. ``pwm_gatekill_test`` selects
a dedicated PWM through ``tcpwm``. No external kill jumper is used.

The wrapper initializes and starts the PWM, checks that the counter advances,
issues a software stop/kill, waits until the running status clears, and checks
that the counter no longer changes. Both phases must succeed: a counter stuck
from the beginning cannot pass. The stop wait uses
``CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS``.

An unavailable device or initialization error produces ERROR; failed movement,
failed stopping, or timeout produces FAIL. Once the test has started the PWM,
the wrapper disables it on its completion/failure paths, but leaves the test
configuration installed. Restore the application PWM settings before reuse.
This verifies software kill behavior, not an external fault-input route or
the electrical state of an attached load.
