/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_ADC_TEST_H
#define MTB_STL_POST_ADC_TEST_H

#include "../common.h"

#ifdef CONFIG_POST_MTB_STL_ANALOG
#include "SelfTest_Analog.h"
#define ANALOG_TEST_NODE  DT_NODELABEL(analog_test)
#define ADC_TEST_NODE     DT_PHANDLE(ANALOG_TEST_NODE, adc)
#define ADC_CHAN0_NODE    DT_CHILD(ADC_TEST_NODE, channel_0)
#define ADC_STL_CSG_NODE  DT_PHANDLE(ANALOG_TEST_NODE, csg)
#define ADC_STL_DAC_SLICE DT_PROP(ANALOG_TEST_NODE, dac_slice)
#endif

#endif
