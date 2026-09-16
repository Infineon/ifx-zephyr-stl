/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "gpio_test.h"

#ifdef CONFIG_POST_MTB_STL_GPIO

#define GPIO_TEST_NODE DT_NODELABEL(gpio_test)

BUILD_ASSERT(DT_NODE_HAS_STATUS_OKAY(GPIO_TEST_NODE) &&
		     DT_NODE_HAS_PROP(GPIO_TEST_NODE, gpio_port_masks),
	     "MTB-STL GPIO test requires an enabled gpio_test node with gpio-port-masks");
BUILD_ASSERT(DT_PROP_LEN(GPIO_TEST_NODE, gpio_port_masks) <= IO_PORTS,
	     "MTB-STL GPIO port masks exceed IO_PORTS");

#define GPIO_TEST_MASK_OR(node_id, prop, idx) | DT_PROP_BY_IDX(node_id, prop, idx)
BUILD_ASSERT((0 DT_FOREACH_PROP_ELEM(GPIO_TEST_NODE, gpio_port_masks, GPIO_TEST_MASK_OR)) != 0,
	     "MTB-STL GPIO port masks must select at least one pin");
#undef GPIO_TEST_MASK_OR

static enum post_result mtb_stl_gpio_wrapper(const struct post_context *ctx)
{
	static const uint8_t pin_masks[IO_PORTS] = DT_PROP(GPIO_TEST_NODE, gpio_port_masks);

	ARG_UNUSED(ctx);

	SelfTest_IO_SetPinMask(pin_masks);

	return (SelfTest_IO() == 0) ? POST_RESULT_PASS : POST_RESULT_FAIL;
}

POST_TEST_DEFINE(mtb_stl_gpio, POST_CAT_GPIO, POST_LEVEL_POST_KERNEL, 50, POST_FLAG_BOOT_ONLY,
		 mtb_stl_gpio_wrapper, "MTB-STL GPIO Test");
#endif
