/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_MEMORY_H
#define MTB_STL_POST_MEMORY_H

#include "../common.h"

K_KERNEL_STACK_ARRAY_DECLARE(z_interrupt_stacks, CONFIG_MP_MAX_NUM_CPUS, CONFIG_ISR_STACK_SIZE);
K_THREAD_STACK_DECLARE(z_main_stack, CONFIG_MAIN_STACK_SIZE);

#ifndef CONFIG_MAIN_STACK_SIZE
#define DEVICE_STACK_SIZE (0x00000400) /* Default 1KB if not configured */
#else
#define DEVICE_STACK_SIZE (CONFIG_MAIN_STACK_SIZE)
#endif
#define DEVICE_SRAM_BASE  DT_REG_ADDR(DT_CHOSEN(zephyr_sram))
#define DEVICE_SRAM_SIZE  DT_REG_SIZE(DT_CHOSEN(zephyr_sram))
#define DEVICE_FLASH_BASE DT_REG_ADDR(DT_CHOSEN(zephyr_flash))
#define DEVICE_FLASH_SIZE DT_REG_SIZE(DT_CHOSEN(zephyr_flash))
#define DEVICE_STACK_BASE ((uintptr_t)z_main_stack)

#endif
