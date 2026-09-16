/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "counter_test.h"

#ifdef CONFIG_POST_MTB_STL_COUNTER

const cy_stc_tcpwm_counter_config_t ifx_timer_counter_config = {
	.period = DT_PROP(COUNTER_TEST_NODE, tcpwm_period),
	.clockPrescaler = CY_TCPWM_COUNTER_PRESCALER_DIVBY_1,
	.runMode = CY_TCPWM_COUNTER_CONTINUOUS,
	.countDirection = CY_TCPWM_COUNTER_COUNT_UP,
	.compareOrCapture = CY_TCPWM_COUNTER_MODE_COMPARE,
	.compare0 = DT_PROP(COUNTER_TEST_NODE, tcpwm_compare0),
	.compare1 = DT_PROP(COUNTER_TEST_NODE, tcpwm_compare1),
	.enableCompareSwap = false,
	.interruptSources = DT_PROP(COUNTER_TEST_NODE, tcpwm_interrupt_sources),
	.captureInputMode = 0x3U,
	.captureInput = CY_TCPWM_INPUT_0,
	.reloadInputMode = 0x3U,
	.reloadInput = CY_TCPWM_INPUT_0,
	.startInputMode = 0x3U,
	.startInput = CY_TCPWM_INPUT_0,
	.stopInputMode = 0x3U,
	.stopInput = CY_TCPWM_INPUT_0,
	.countInputMode = 0x3U,
	.countInput = CY_TCPWM_INPUT_1,
};

static enum post_result mtb_stl_counter_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	uint8_t result;
	TCPWM_Type *base;
	uint32_t cnt_num = IFX_TCPWM_CNT_NUM(COUNTER_CNT_TEST_NODE);
	const uint32_t irq_num = DT_IRQN(DT_PARENT(COUNTER_CNT_TEST_NODE));

	base = (TCPWM_Type *)(DT_REG_ADDR(DT_PARENT(DT_PARENT(COUNTER_CNT_TEST_NODE))));

	infineon_stl_stop_running_cnt(base, cnt_num);

	SelfTest_Timer_Counter_init(base, cnt_num, &ifx_timer_counter_config, irq_num);

	result = SelfTest_Counter_Timer();

	return (result == OK_STATUS) ? POST_RESULT_PASS : POST_RESULT_FAIL;
}

POST_TEST_DEFINE(mtb_stl_counter, POST_CAT_COUNTER, POST_LEVEL_APPLICATION, 10, 0,
		 mtb_stl_counter_wrapper, "MTB-STL TCPWM Counter Self-Test");

#endif /* CONFIG_POST_MTB_STL_COUNTER */
