/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_POST_TCPWM_H
#define MTB_STL_POST_TCPWM_H

#include "../common.h"

#if defined(CONFIG_SOC_FAMILY_INFINEON_PSOC4)
#define IFX_TCPWM_CNT_NUM(cnt_node)                                                                \
	((DT_REG_ADDR(DT_PARENT(cnt_node)) - DT_REG_ADDR(DT_PARENT(DT_PARENT(cnt_node))) -         \
	  0x100UL) /                                                                               \
	 0x40UL)
#else
#define IFX_TCPWM_CNT_NUM(cnt_node)                                                                \
	((DT_REG_ADDR(DT_PARENT(cnt_node)) - DT_REG_ADDR(DT_PARENT(DT_PARENT(cnt_node)))) /        \
	 DT_REG_SIZE(DT_PARENT(cnt_node)))
#endif

static inline void infineon_stl_stop_running_cnt(TCPWM_Type *base, uint32_t cntnum)
{
#if defined(CY_IP_M0S8TCPWM)
	uint32_t shiftedValue = (uint32_t)1U << cntnum;
	Cy_TCPWM_TriggerStopOrKill(base, shiftedValue);
#else
	Cy_TCPWM_TriggerStopOrKill_Single(base, cntnum);
#endif
}

/* Configure counter with POST test parameters */
static inline void infineon_stl_config_post_parameter(TCPWM_Type *base, uint32_t cntnum,
						      uint32_t test_period, uint32_t test_compare0,
						      uint32_t test_compare1)
{
	Cy_TCPWM_Counter_SetPeriod(base, cntnum, test_period);
	Cy_TCPWM_Counter_SetCompare0(base, cntnum, test_compare0);
	Cy_TCPWM_Counter_SetCompare1(base, cntnum, test_compare1);
}

#endif
