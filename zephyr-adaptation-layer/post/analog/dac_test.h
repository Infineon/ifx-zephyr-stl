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
#if CY_IP_MXS40MCPASS_VERSION == 3U
#define DAC_STL_DAC0_NODE DT_PHANDLE_BY_IDX(DAC_TEST_NODE, dacs, 0)
#define DAC_STL_DAC1_NODE DT_PHANDLE_BY_IDX(DAC_TEST_NODE, dacs, 1)
#define DAC_STL_HPPASS_NODE DT_PARENT(DAC_STL_DAC0_NODE)
#else
#define DAC_STL_CSG_NODE DT_PHANDLE(DAC_TEST_NODE, csg)
#define DAC_STL_SLICE    DT_PROP(DAC_TEST_NODE, dac_slice)
#endif
#endif

#endif
