/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_INTERRUPT_TEST_H
#define MTB_STL_POST_INTERRUPT_TEST_H

#include "../common.h"
#include "../tcpwm/tcpwm.h"
#include <zephyr/irq.h>

#if defined(CONFIG_POST_MTB_STL_INTERRUPT)
#include "SelfTest_Interrupt.h"
#define INTERRUPT_TEST_NODE       DT_NODELABEL(interrupt_test)
#define COUNTER_INTR_TEST_NODE    DT_PHANDLE(INTERRUPT_TEST_NODE, tcpwm)
#define COUNTER_INTR_IRQ_PRIORITY DT_IRQ(DT_PARENT(COUNTER_INTR_TEST_NODE), priority)
#endif

#endif
