/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_PWM_TEST_H
#define MTB_STL_POST_PWM_TEST_H

#include "../common.h"
#include "../tcpwm/tcpwm.h"
#include <zephyr/irq.h>
#include <zephyr/drivers/gpio.h>

#if defined(CONFIG_POST_MTB_STL_PWM)
#include "SelfTest_PWM.h"
#define PWM_TEST_NODE       DT_NODELABEL(pwm_test)
#define TCPWM_PWM_TEST_NODE DT_PHANDLE(PWM_TEST_NODE, tcpwm)
#endif

#if defined(CONFIG_POST_MTB_STL_PWM_GATEKILL)
#include "SelfTest_PWM_GateKill.h"
#define PWM_GK_TEST_NODE         DT_NODELABEL(pwm_gatekill_test)
#define COUNTER_PWM_GK_TEST_NODE DT_PHANDLE(PWM_GK_TEST_NODE, tcpwm)
#endif

#endif
