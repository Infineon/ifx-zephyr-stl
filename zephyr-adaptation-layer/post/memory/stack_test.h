/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_STACK_TEST_H
#define MTB_STL_POST_STACK_TEST_H

#include "../common.h"
#include "memory.h"

#if defined(CONFIG_POST_MTB_STL_RAM_MARCH) || defined(CONFIG_POST_MTB_STL_STACK_MARCH)
#include "SelfTest_RAM.h"
#endif

#if defined(CONFIG_POST_MTB_STL_STACK)
#include "SelfTest_Stack.h"
#endif

#endif
