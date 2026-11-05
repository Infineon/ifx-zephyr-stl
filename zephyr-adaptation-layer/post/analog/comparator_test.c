/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "comparator_test.h"

#ifdef CONFIG_POST_MTB_STL_COMPARATOR

#include <zephyr/drivers/comparator.h>
#include <zephyr/drivers/gpio.h>

#define COMP_SETTLE_US 1000U

BUILD_ASSERT(DT_NODE_HAS_COMPAT(COMP_TEST_NODE, infineon_lp_comp_channel),
	     "The comparator test requires an LPCOMP channel");
BUILD_ASSERT(DT_PROP_LEN(COMP_TEST_CONFIG_NODE, input_gpios) == 2,
	     "LPCOMP needs positive and negative input GPIOs");
BUILD_ASSERT(DT_GPIO_FLAGS_BY_IDX(COMP_TEST_CONFIG_NODE, input_gpios, 0) == 0 &&
		     DT_GPIO_FLAGS_BY_IDX(COMP_TEST_CONFIG_NODE, input_gpios, 1) == 0,
	     "LPCOMP input GPIOs must have zero flags for analog high-Z");
BUILD_ASSERT(DT_PROP_LEN(COMP_TEST_CONFIG_NODE, stimulus_gpios) == 2,
	     "LPCOMP stimulus needs two divider endpoint GPIOs");
BUILD_ASSERT(DT_GPIO_FLAGS_BY_IDX(COMP_TEST_CONFIG_NODE, stimulus_gpios, 0) == 0 &&
		     DT_GPIO_FLAGS_BY_IDX(COMP_TEST_CONFIG_NODE, stimulus_gpios, 1) == 0,
	     "LPCOMP stimulus GPIOs must be active-high push-pull without pulls");
BUILD_ASSERT(DT_ENUM_HAS_VALUE(COMP_TEST_NODE, input_p, gpio) &&
		     DT_ENUM_HAS_VALUE(COMP_TEST_NODE, input_n, gpio) &&
		     DT_ENUM_HAS_VALUE(COMP_TEST_NODE, output_mode, direct) &&
		     DT_ENUM_HAS_VALUE(COMP_TEST_NODE, power, normal) &&
		     (!DT_NODE_HAS_PROP(COMP_TEST_NODE, intr_type) ||
		      DT_ENUM_HAS_VALUE(COMP_TEST_NODE, intr_type, disable)),
	     "GPIO stimulus needs direct GPIO inputs/output, normal power and no interrupts");

static const struct gpio_dt_spec comp_inputs[] = {
	GPIO_DT_SPEC_GET_BY_IDX(COMP_TEST_CONFIG_NODE, input_gpios, 0),
	GPIO_DT_SPEC_GET_BY_IDX(COMP_TEST_CONFIG_NODE, input_gpios, 1),
};

static const struct gpio_dt_spec comp_stimulus[] = {
	GPIO_DT_SPEC_GET_BY_IDX(COMP_TEST_CONFIG_NODE, stimulus_gpios, 0),
	GPIO_DT_SPEC_GET_BY_IDX(COMP_TEST_CONFIG_NODE, stimulus_gpios, 1),
};

static enum post_result mtb_stl_comparator_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	const struct device *comp_dev = DEVICE_DT_GET(COMP_TEST_NODE);
	LPCOMP_Type *base = (LPCOMP_Type *)DT_REG_ADDR(DT_PARENT(COMP_TEST_NODE));
	cy_en_lpcomp_channel_t channel =
		(cy_en_lpcomp_channel_t)(DT_PROP(COMP_TEST_NODE, channel) + 1);
	const uint8_t expected_values[] = {ANALOG_COMP_RESULT2, ANALOG_COMP_RESULT1};
	enum post_result result = POST_RESULT_ERROR;
	int err;

	if (!device_is_ready(comp_dev)) {
		LOG_ERR("LPCOMP device not ready");
		return POST_RESULT_FAIL;
	}

	for (size_t i = 0; i < ARRAY_SIZE(comp_inputs); i++) {
		if (!gpio_is_ready_dt(&comp_inputs[i]) || !gpio_is_ready_dt(&comp_stimulus[i])) {
			LOG_ERR("LPCOMP input or stimulus GPIO device not ready");
			return POST_RESULT_ERROR;
		}
	}

	if (comp_inputs[0].port == comp_inputs[1].port &&
	    comp_inputs[0].pin == comp_inputs[1].pin) {
		LOG_ERR("LPCOMP positive and negative inputs must use different GPIOs");
		return POST_RESULT_ERROR;
	}

	if (comp_stimulus[0].port == comp_stimulus[1].port &&
	    comp_stimulus[0].pin == comp_stimulus[1].pin) {
		LOG_ERR("LPCOMP divider endpoints must use different GPIOs");
		return POST_RESULT_ERROR;
	}

	for (size_t i = 0; i < ARRAY_SIZE(comp_stimulus); i++) {
		for (size_t j = 0; j < ARRAY_SIZE(comp_inputs); j++) {
			if (comp_stimulus[i].port == comp_inputs[j].port &&
			    comp_stimulus[i].pin == comp_inputs[j].pin) {
				LOG_ERR("LPCOMP stimulus GPIO overlaps a comparator input");
				return POST_RESULT_ERROR;
			}
		}
	}

	for (size_t i = 0; i < ARRAY_SIZE(comp_inputs); i++) {
		err = gpio_pin_configure_dt(&comp_inputs[i], GPIO_DISCONNECTED);
		if (err != 0) {
			LOG_ERR("LPCOMP analog input setup failed (%d)", err);
			goto out;
		}
	}

	for (size_t i = 0; i < ARRAY_SIZE(comp_stimulus); i++) {
		err = gpio_pin_configure_dt(&comp_stimulus[i], GPIO_OUTPUT_INACTIVE);
		if (err != 0) {
			LOG_ERR("LPCOMP stimulus %u setup failed (%d)", (unsigned int)i, err);
			goto out;
		}
	}

	for (size_t point = 0; point < ARRAY_SIZE(expected_values); point++) {
		const uint8_t expected = expected_values[point];

		err = gpio_pin_set_dt(&comp_stimulus[0], expected != 0U);
		if (err != 0) {
			LOG_ERR("LPCOMP stimulus A write failed (%d)", err);
			goto out;
		}
		err = gpio_pin_set_dt(&comp_stimulus[1], expected == 0U);
		if (err != 0) {
			LOG_ERR("LPCOMP stimulus B write failed (%d)", err);
			goto out;
		}

		k_busy_wait(COMP_SETTLE_US);
		if (SelfTests_Comparator(base, channel, expected) != OK_STATUS) {
			LOG_ERR("LPCOMP expected %s output: failed", expected ? "HIGH" : "LOW");
			result = POST_RESULT_FAIL;
			goto out;
		}
		LOG_INF("LPCOMP %s output verified", expected ? "HIGH" : "LOW");
	}
	result = POST_RESULT_PASS;

out:
	for (size_t i = 0; i < ARRAY_SIZE(comp_stimulus); i++) {
		err = gpio_pin_configure_dt(&comp_stimulus[i], GPIO_DISCONNECTED);
		if (err != 0) {
			LOG_ERR("LPCOMP stimulus %u release failed (%d)", (unsigned int)i, err);
			result = POST_RESULT_ERROR;
		}
	}
	return result;
}

POST_TEST_DEFINE(mtb_stl_comparator, POST_CAT_COMPARATOR, POST_LEVEL_APPLICATION, 50, 0,
		 mtb_stl_comparator_wrapper, "MTB-STL Comparator Self Test");
#endif
