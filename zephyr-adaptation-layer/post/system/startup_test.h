/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_STARTUP_TEST_H
#define MTB_STL_POST_STARTUP_TEST_H

#include "../common.h"

#if defined(CONFIG_POST_MTB_STL_STARTUP_CFGREG) || defined(CONFIG_POST_MTB_STL_SAVE_STARTUP_CFGREG)
#include "SelfTest_CRC_calc.h"
#include "SelfTest_ConfigRegisters.h"
#endif

#endif
