/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_DMA_TEST_H
#define MTB_STL_POST_DMA_TEST_H

#include "../common.h"

#if defined(CONFIG_POST_MTB_STL_DMA)
#define DMA_TEST_NODE DT_NODELABEL(dma_test)
#include "SelfTest_DMAC.h"
#include "SelfTest_DMA_DW.h"
#endif

#endif
