/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_UART_TEST_H
#define MTB_STL_POST_UART_TEST_H

#include "../common.h"
#include "../tcpwm/tcpwm.h"
#include <zephyr/irq.h>
#include <zephyr/drivers/pinctrl.h>

#if defined(CONFIG_POST_MTB_STL_UART_LOOPBACK)
#include "SelfTest_UART_SCB.h"
#define UART_TEST_NODE    DT_NODELABEL(uart_loopback_test)
#define UART_LP_TEST_NODE DT_PHANDLE(UART_TEST_NODE, scb)
#endif

#if defined(CONFIG_POST_MTB_STL_COMM)
#include "SelfTest_CRC_calc.h"
#include "SelfTest_UART_master_message.h"
#include "SelfTest_UART_slave_message.h"
#define UART_COMMUNICATION_TEST_NODE  DT_NODELABEL(uart_communication_test)
#define UART_COMM_MASTER_TEST_NODE    DT_PHANDLE(UART_COMMUNICATION_TEST_NODE, scb)
#define UART_COMM_SLAVE_TEST_NODE     DT_PHANDLE(UART_COMMUNICATION_TEST_NODE, scb_slave)
#define COUNTER_COMM_TEST_NODE        DT_PHANDLE(UART_COMMUNICATION_TEST_NODE, tcpwm)
#define CNT_CLOCK_COMM_TEST_NODE      DT_PHANDLE(COUNTER_COMM_TEST_NODE, clocks)
#define UART_COMM_MASTER_IRQ_PRIORITY DT_IRQ(UART_COMM_MASTER_TEST_NODE, priority)
#define UART_COMM_SLAVE_IRQ_PRIORITY  DT_IRQ(UART_COMM_SLAVE_TEST_NODE, priority)
#define COUNTER_COMM_IRQ_PRIORITY     DT_IRQ(DT_PARENT(COUNTER_COMM_TEST_NODE), priority)
#endif

#endif
