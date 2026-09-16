/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "pwm_test.h"

#ifdef CONFIG_POST_MTB_STL_PWM

#define GPIO_CTRL_NODE_IN DT_PHANDLE_BY_IDX(PWM_TEST_NODE, pwm_in_gpios, 0)
#define GPIO_CTRL_BASE_IN DT_REG_ADDR(GPIO_CTRL_NODE_IN)

static const struct gpio_dt_spec pwm_in_spec = GPIO_DT_SPEC_GET(PWM_TEST_NODE, pwm_in_gpios);

const cy_stc_tcpwm_pwm_config_t ifx_pwm_config = {
	.pwmMode = DT_PROP(PWM_TEST_NODE, pwm_mode),
	.clockPrescaler = DT_PROP(PWM_TEST_NODE, tcpwm_clock_prescaler),
	.pwmAlignment = DT_PROP(PWM_TEST_NODE, pwm_alignment),
	.deadTimeClocks = 0,
	.runMode = DT_PROP(PWM_TEST_NODE, tcpwm_run_mode),
	.period0 = DT_PROP(PWM_TEST_NODE, pwm_period0),
	.period1 = DT_PROP(PWM_TEST_NODE, pwm_period1),
	.enablePeriodSwap = false,
	.compare0 = DT_PROP(PWM_TEST_NODE, pwm_compare0),
	.compare1 = DT_PROP(PWM_TEST_NODE, pwm_compare1),
	.enableCompareSwap = false,
	.interruptSources = DT_PROP(PWM_TEST_NODE, tcpwm_interrupt_sources),
	.invertPWMOut = CY_TCPWM_PWM_INVERT_DISABLE,
	.invertPWMOutN = CY_TCPWM_PWM_INVERT_DISABLE,
	.killMode = DT_PROP(PWM_TEST_NODE, pwm_kill_mode),
	.swapInputMode = 0x3U,
	.swapInput = CY_TCPWM_INPUT_0,
	.reloadInputMode = 0x3U,
	.reloadInput = CY_TCPWM_INPUT_0,
	.startInputMode = 0x3U,
	.startInput = CY_TCPWM_INPUT_0,
	.killInputMode = 0x3U,
	.killInput = CY_TCPWM_INPUT_0,
	.countInputMode = 0x3U,
	.countInput = CY_TCPWM_INPUT_1,
};

static enum post_result mtb_stl_pwm_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	uint8_t result;
	int ret;
	TCPWM_Type *base;
	const uint32_t irq_num = DT_IRQN(DT_PARENT(TCPWM_PWM_TEST_NODE));
	uint32_t cnt_num = IFX_TCPWM_CNT_NUM(TCPWM_PWM_TEST_NODE);

#if !(defined(CY_IP_MXTCPWM) && (CY_IP_MXTCPWM_VERSION >= 2U))
	if (!gpio_is_ready_dt(&pwm_in_spec)) {
		LOG_ERR("GPIO-IN dev not ready for PWM test!!!");
	}

	ret = gpio_pin_configure_dt(&pwm_in_spec, GPIO_INPUT);
	if (ret != 0) {
		LOG_ERR("Pin not configured for pwm-in pin");
	}
#else
	ARG_UNUSED(ret);
#endif

	/* Initialize PWM  */
	base = (TCPWM_Type *)(DT_REG_ADDR(DT_PARENT(DT_PARENT(TCPWM_PWM_TEST_NODE))));

	if (SelfTest_PWM_init(base, cnt_num, &ifx_pwm_config, irq_num) != OK_STATUS) {
		LOG_ERR("PWM_TEST INIT FAILED");
	}

#if defined(CY_IP_MXTCPWM) && (CY_IP_MXTCPWM_VERSION >= 2U)
	/* On MXTCPWM v2 the line-output source defaults to CONSTANT_0; route it
	 * to the PWM comparator so SelfTest_PWM() can observe the toggling line
	 * via the STATUS register (no external pin/jumper on v2). */
	Cy_TCPWM_PWM_Configure_LineSelect(base, cnt_num, CY_TCPWM_OUTPUT_PWM_SIGNAL,
					  CY_TCPWM_OUTPUT_INVERTED_PWM_SIGNAL);
#endif

	/*
	 * Run the vendor PWM self-test. On v1 (PSoC4/M0S8) it reads the PWM
	 * output back through the physical pin, so a loopback jumper between
	 * p2.2 and p2.3 is required; on v2 (PSC3) it reads the internal
	 * line-out status register and ignores the pin/base arguments.
	 */
	result = SelfTest_PWM((GPIO_PRT_Type *)GPIO_CTRL_BASE_IN, pwm_in_spec.pin);

	return (result == OK_STATUS) ? POST_RESULT_PASS : POST_RESULT_FAIL;
}

POST_TEST_DEFINE(mtb_stl_pwm, POST_CAT_PWM, POST_LEVEL_APPLICATION, 10, 0, mtb_stl_pwm_wrapper,
		 "MTB-STL PWM Self-Test");
#endif /* CONFIG_POST_MTB_STL_PWM */

#ifdef CONFIG_POST_MTB_STL_PWM_GATEKILL

static const cy_stc_tcpwm_pwm_config_t ifx_pwm_gatekill_config = {
	.pwmMode = CY_TCPWM_PWM_MODE_PWM,
	.clockPrescaler = CY_TCPWM_PWM_PRESCALER_DIVBY_128,
	.pwmAlignment = CY_TCPWM_PWM_LEFT_ALIGN,
	.runMode = CY_TCPWM_PWM_CONTINUOUS,
	.period0 = UINT16_MAX,
	.period1 = UINT16_MAX,
	.compare0 = UINT16_MAX / 2U,
	.compare1 = UINT16_MAX / 2U,
	.killMode = CY_TCPWM_PWM_STOP_ON_KILL,
	.swapInputMode = CY_TCPWM_INPUT_LEVEL,
	.swapInput = CY_TCPWM_INPUT_0,
	.reloadInputMode = CY_TCPWM_INPUT_LEVEL,
	.reloadInput = CY_TCPWM_INPUT_0,
	.startInputMode = CY_TCPWM_INPUT_LEVEL,
	.startInput = CY_TCPWM_INPUT_0,
	.killInputMode = CY_TCPWM_INPUT_LEVEL,
	.killInput = CY_TCPWM_INPUT_0,
	.countInputMode = CY_TCPWM_INPUT_LEVEL,
	.countInput = CY_TCPWM_INPUT_1,
};

static enum post_result mtb_stl_pwm_gatekill_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	uint8_t result;
	TCPWM_Type *base_gk_cnt;
	uint32_t cnt_num = IFX_TCPWM_CNT_NUM(COUNTER_PWM_GK_TEST_NODE);

	if (!device_is_ready(DEVICE_DT_GET(COUNTER_PWM_GK_TEST_NODE))) {
		return POST_RESULT_ERROR;
	}

	base_gk_cnt = (TCPWM_Type *)(DT_REG_ADDR(DT_PARENT(DT_PARENT(COUNTER_PWM_GK_TEST_NODE))));

	Cy_TCPWM_PWM_Disable(base_gk_cnt, cnt_num);
	if (Cy_TCPWM_PWM_Init(base_gk_cnt, cnt_num, &ifx_pwm_gatekill_config) != CY_TCPWM_SUCCESS) {
		return POST_RESULT_ERROR;
	}

	Cy_TCPWM_PWM_Enable(base_gk_cnt, cnt_num);
#if defined(CY_IP_M0S8TCPWM)
	Cy_TCPWM_TriggerReloadOrIndex(base_gk_cnt, (1UL << cnt_num));
#else
	Cy_TCPWM_TriggerReloadOrIndex_Single(base_gk_cnt, cnt_num);
#endif

	result = SelfTest_PWM_GateKill(base_gk_cnt, cnt_num);
	if (result != ERROR_STATUS) {
		Cy_TCPWM_PWM_Disable(base_gk_cnt, cnt_num);
		LOG_ERR("PWM gate/kill: counter did not advance before kill");
		return POST_RESULT_FAIL;
	}

#if defined(CY_IP_M0S8TCPWM)
	Cy_TCPWM_TriggerStopOrKill(base_gk_cnt, (1UL << cnt_num));
#else
	Cy_TCPWM_TriggerStopOrKill_Single(base_gk_cnt, cnt_num);
#endif

	int64_t stop_start = k_uptime_get();

	while ((Cy_TCPWM_PWM_GetStatus(base_gk_cnt, cnt_num) &
		CY_TCPWM_PWM_STATUS_COUNTER_RUNNING) != 0U) {
		if (k_uptime_get() - stop_start >= CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS) {
			Cy_TCPWM_PWM_Disable(base_gk_cnt, cnt_num);
			LOG_ERR("PWM gate/kill: counter did not stop before timeout");
			return POST_RESULT_FAIL;
		}
		k_busy_wait(1U);
	}

	result = SelfTest_PWM_GateKill(base_gk_cnt, cnt_num);
	Cy_TCPWM_PWM_Disable(base_gk_cnt, cnt_num);

	if (result != OK_STATUS) {
		LOG_ERR("PWM gate/kill: counter changed after stop");
	}

	return (result == OK_STATUS) ? POST_RESULT_PASS : POST_RESULT_FAIL;
}

POST_TEST_DEFINE(mtb_stl_pwm_gatekill, POST_CAT_PWM_GATEKILL, POST_LEVEL_APPLICATION, 10, 0,
		 mtb_stl_pwm_gatekill_wrapper, "MTB-STL PWM Gatekill Self-Test");
#endif /* CONFIG_POST_MTB_STL_PWM_GATEKILL */
