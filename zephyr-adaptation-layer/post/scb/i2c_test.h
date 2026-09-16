/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_I2C_TEST_H
#define MTB_STL_POST_I2C_TEST_H

#include "../common.h"
#include <zephyr/irq.h>

#if defined(CONFIG_POST_MTB_STL_I2C)
#include "SelfTest_I2C_SCB.h"
#define I2C_TEST_NODE           DT_NODELABEL(i2c_test)
#define I2C_MASTER_TEST_NODE    DT_PHANDLE(I2C_TEST_NODE, scb)
#define I2C_SLAVE_TEST_NODE     DT_PHANDLE(I2C_TEST_NODE, scb_slave)
#define I2C_MASTER_IRQ_PRIORITY DT_IRQ(I2C_MASTER_TEST_NODE, priority)
#define I2C_SLAVE_IRQ_PRIORITY  DT_IRQ(I2C_SLAVE_TEST_NODE, priority)
#endif

#endif
