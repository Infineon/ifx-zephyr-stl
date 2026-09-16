/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_SPI_TEST_H
#define MTB_STL_POST_SPI_TEST_H

#include "../common.h"
#include <zephyr/irq.h>
#include <zephyr/drivers/spi.h>

#ifdef CONFIG_POST_MTB_STL_SPI_LOOPBACK
#include "SelfTest_SPI_SCB.h"
#define SPI_TEST_NODE       DT_NODELABEL(spi_loopback_test)
#define SPI_LB_TEST_NODE    DT_PHANDLE(SPI_TEST_NODE, scb)
#define SPI_LB_IRQ_PRIORITY DT_IRQ(SPI_LB_TEST_NODE, priority)
#endif

#endif
