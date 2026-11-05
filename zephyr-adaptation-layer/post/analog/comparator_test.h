/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_COMPARATOR_TEST_H
#define MTB_STL_POST_COMPARATOR_TEST_H

#include "../common.h"

#ifdef CONFIG_POST_MTB_STL_COMPARATOR
#include "SelfTest_Analog.h"
#define COMP_TEST_CONFIG_NODE DT_NODELABEL(comparator_test)
#define COMP_TEST_NODE DT_PHANDLE(COMP_TEST_CONFIG_NODE, comparator)
#endif

#endif
