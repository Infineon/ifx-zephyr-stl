/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_CPU_TEST_H
#define MTB_STL_POST_CPU_TEST_H

#include "../common.h"

#if defined(CONFIG_POST_MTB_STL_CPU_REGS) || defined(CONFIG_POST_MTB_STL_CPU_PC) ||                \
	defined(CONFIG_POST_MTB_STL_PROGRAM_FLOW)
#include "SelfTest_CPU.h"
#endif

#ifdef CONFIG_POST_MTB_STL_APSR
#include "SelfTest_APSR.h"
#endif

#ifdef CONFIG_POST_MTB_STL_CONTROL
#include "SelfTest_CONTROL.h"
#endif

#ifdef CONFIG_POST_MTB_STL_PRIMASK
#include "SelfTest_PRIMASK.h"
#endif

#ifdef CONFIG_POST_MTB_STL_FPU
#include "SelfTest_FPU_Regs.h"
#endif

#endif
