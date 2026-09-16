/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_COUNTER_TEST_H
#define MTB_STL_POST_COUNTER_TEST_H

#include "../common.h"
#include "../tcpwm/tcpwm.h"
#include <zephyr/irq.h>

#if defined(CONFIG_POST_MTB_STL_COUNTER)
#include "SelfTest_Timer_Counter.h"
#define COUNTER_TEST_NODE     DT_NODELABEL(counter_test)
#define COUNTER_CNT_TEST_NODE DT_PHANDLE(COUNTER_TEST_NODE, tcpwm)
#endif

#endif
