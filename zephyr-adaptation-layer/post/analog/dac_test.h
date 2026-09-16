/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_DAC_TEST_H
#define MTB_STL_POST_DAC_TEST_H

#include "../common.h"

#ifdef CONFIG_POST_MTB_STL_DAC
#include "SelfTest_Analog.h"
#define DAC_TEST_NODE    DT_NODELABEL(dac_test)
#define DAC_STL_CSG_NODE DT_PHANDLE(DAC_TEST_NODE, csg)
#define DAC_STL_SLICE    DT_PROP(DAC_TEST_NODE, dac_slice)
#endif

#endif
