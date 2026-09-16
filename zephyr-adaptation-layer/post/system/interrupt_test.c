/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "interrupt_test.h"

#ifdef CONFIG_POST_MTB_STL_INTERRUPT

static enum post_result mtb_stl_interrupt_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	uint8_t res;
	TCPWM_Type *base;
	uint32_t period = DT_PROP(INTERRUPT_TEST_NODE, tcpwm_period);
	uint32_t compare0 = DT_PROP(INTERRUPT_TEST_NODE, tcpwm_compare0);
	uint32_t compare1 = DT_PROP(INTERRUPT_TEST_NODE, tcpwm_compare1);
	uint32_t intr_src = DT_PROP(INTERRUPT_TEST_NODE, tcpwm_interrupt_sources);
	const uint32_t irq_num = DT_IRQN(DT_PARENT(COUNTER_INTR_TEST_NODE));
	uint32_t cnt_num = IFX_TCPWM_CNT_NUM(COUNTER_INTR_TEST_NODE);

	base = (TCPWM_Type *)(DT_REG_ADDR(DT_PARENT(DT_PARENT(COUNTER_INTR_TEST_NODE))));

	/* IRQ setup */
	IRQ_CONNECT(irq_num, COUNTER_INTR_IRQ_PRIORITY, SelfTest_Interrupt_ISR_TIMER, NULL, 0);
	irq_enable(irq_num);

	infineon_stl_stop_running_cnt(base, cnt_num);

	/* Configure counter with POST test parameters */
	infineon_stl_config_post_parameter(base, cnt_num, period, compare0, compare1);
	Cy_TCPWM_Counter_Enable(base, cnt_num);
	Cy_TCPWM_SetInterruptMask(base, cnt_num, intr_src);

	res = SelfTest_Interrupt(base, cnt_num);

	return (res == 0) ? POST_RESULT_PASS : POST_RESULT_FAIL;
}

POST_TEST_DEFINE(mtb_stl_interrupt, POST_CAT_INTERRUPT, POST_LEVEL_POST_KERNEL, 50, 0,
		 mtb_stl_interrupt_wrapper, "MTB-STL Interrupt Test");
#endif
