/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_FLASH_TEST_H
#define MTB_STL_POST_FLASH_TEST_H

#include "../common.h"
#include "memory.h"

#if defined(CONFIG_POST_MTB_STL_FLASH)
#include "SelfTest_Flash.h"
#include <zephyr/devicetree.h>
#include <zephyr/storage/flash_map.h>
#endif

#endif
