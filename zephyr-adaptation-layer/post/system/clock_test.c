/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "clock_test.h"

#ifdef CONFIG_POST_MTB_STL_CLOCK

static void clock_test_init(uint32_t cnt_num, TCPWM_Type *base)
{
	uint32_t intr_src = DT_PROP(CLOCK_TEST_NODE, tcpwm_interrupt_sources);
	uint32_t ignore_bits = DT_PROP(CLOCK_TEST_NODE, wdt_ignore_bits);

#if defined(CONFIG_SOC_FAMILY_INFINEON_CAT1)
	Cy_WDT_Unlock();
#endif

	Cy_WDT_SetIgnoreBits(ignore_bits);

	if (Cy_WDT_GetIgnoreBits() != ignore_bits) {
		LOG_ERR("IGNORE BITS MISMATCH!!!");
	}

	Cy_WDT_ClearInterrupt();

	Cy_WDT_Enable();
	if (Cy_WDT_IsEnabled() == false) {
		LOG_ERR("WDT IS NOT ENABLED!!!");
	}

#if defined(CONFIG_SOC_FAMILY_INFINEON_CAT1)
	Cy_WDT_Lock();
#endif

	Cy_TCPWM_Counter_Enable(base, cnt_num);
	Cy_TCPWM_SetInterruptMask(base, cnt_num, intr_src);
}

static enum post_result mtb_stl_clock_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	uint8_t res;
	uint32_t period = DT_PROP(CLOCK_TEST_NODE, tcpwm_period);
	uint32_t compare0 = DT_PROP(CLOCK_TEST_NODE, tcpwm_compare0);
	uint32_t compare1 = DT_PROP(CLOCK_TEST_NODE, tcpwm_compare1);
	const uint32_t irq_num = DT_IRQN(DT_PARENT(COUNTER_CLK_TEST_NODE));
	uint32_t cnt_num = IFX_TCPWM_CNT_NUM(COUNTER_CLK_TEST_NODE);
	TCPWM_Type *base = (TCPWM_Type *)(DT_REG_ADDR(DT_PARENT(DT_PARENT(COUNTER_CLK_TEST_NODE))));

	IRQ_CONNECT(irq_num, COUNTER_CLK_IRQ_PRIORITY, SelfTest_Clock_ISR_TIMER, NULL, 0);
	irq_enable(irq_num);

	/* Reserve the selected counter for POST; its state is not restored. */
	infineon_stl_stop_running_cnt(base, cnt_num);
	infineon_stl_config_post_parameter(base, cnt_num, period, compare0, compare1);
	clock_test_init(cnt_num, base);

	int64_t start = k_uptime_get();

	do {
		res = SelfTest_Clock(base, cnt_num);
		if (res == PASS_STILL_TESTING_STATUS &&
		    k_uptime_get() - start >= CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS) {
			infineon_stl_stop_running_cnt(base, cnt_num);
#if defined(CONFIG_SOC_FAMILY_INFINEON_CAT1)
			Cy_WDT_Unlock();
#endif
			Cy_WDT_ClearInterrupt();
			Cy_WDT_Disable();
			return POST_RESULT_FAIL;
		}
	} while (res == PASS_STILL_TESTING_STATUS);

	infineon_stl_stop_running_cnt(base, cnt_num);
#if defined(CONFIG_SOC_FAMILY_INFINEON_CAT1)
	Cy_WDT_Unlock();
#endif
	Cy_WDT_ClearInterrupt();
	Cy_WDT_Disable();

	return (res == PASS_COMPLETE_STATUS) ? POST_RESULT_PASS : POST_RESULT_FAIL;
}
POST_TEST_DEFINE(mtb_stl_clock, POST_CAT_CLOCK, POST_LEVEL_POST_KERNEL, 50,
		 POST_FLAG_RUNTIME_OK | POST_FLAG_VENDOR, mtb_stl_clock_wrapper,
		 "MTB-STL Clock Frequency Test");
#endif
