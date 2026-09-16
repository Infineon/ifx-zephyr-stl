/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "ram_test.h"

#ifdef CONFIG_POST_MTB_STL_RAM_MARCH

#define RAM_TEST_NODE   DT_NODELABEL(ram_test)
#define RAM_TEST_REGION DT_PHANDLE(RAM_TEST_NODE, ram_region)
#define RAM_SAVE_REGION DT_PHANDLE(RAM_TEST_NODE, ram_save_region)
#define RAM_REGIONS_DISJOINT(first, second)                                                        \
	((uint64_t)DT_REG_ADDR(first) + DT_REG_SIZE(first) <= DT_REG_ADDR(second) ||               \
	 (uint64_t)DT_REG_ADDR(second) + DT_REG_SIZE(second) <= DT_REG_ADDR(first))

BUILD_ASSERT(DT_NODE_HAS_STATUS_OKAY(RAM_TEST_NODE) &&
		     DT_NODE_HAS_PROP(RAM_TEST_NODE, ram_region) &&
		     DT_NODE_HAS_PROP(RAM_TEST_NODE, ram_save_region),
	     "MTB-STL RAM March requires ram_test with ram-region and ram-save-region");
BUILD_ASSERT(IS_ENABLED(CONFIG_CPU_CORTEX_M) && IS_ENABLED(CONFIG_XIP) && !IS_ENABLED(CONFIG_SMP) &&
		     !IS_ENABLED(CONFIG_USERSPACE) && !IS_ENABLED(CONFIG_CODE_DATA_RELOCATION),
	     "MTB-STL RAM March requires the single-core Cortex-M XIP linker layout");
BUILD_ASSERT(!IS_ENABLED(CONFIG_DCACHE) && !IS_ENABLED(CONFIG_STACK_CANARIES) &&
		     !IS_ENABLED(CONFIG_COVERAGE),
	     "MTB-STL RAM March requires uncached, uninstrumented memory access");

#define RAM_REGION_CHECK(node_id)                                                                  \
	BUILD_ASSERT(DT_NODE_HAS_STATUS_OKAY(node_id) && DT_NODE_HAS_COMPAT(node_id, mmio_sram),   \
		     "MTB-STL RAM regions must reference enabled mmio-sram nodes");                \
	BUILD_ASSERT(DT_REG_ADDR(node_id) != 0 && DT_REG_SIZE(node_id) > 0 &&                      \
			     DT_REG_SIZE(node_id) <= UINT32_MAX &&                                 \
			     (uint64_t)DT_REG_ADDR(node_id) + DT_REG_SIZE(node_id) <= UINTPTR_MAX, \
		     "MTB-STL RAM regions must have nonzero, nonwrapping address ranges")

RAM_REGION_CHECK(RAM_TEST_REGION);
RAM_REGION_CHECK(RAM_SAVE_REGION);
BUILD_ASSERT(DT_REG_ADDR(RAM_TEST_REGION) >= DT_REG_ADDR(DT_CHOSEN(zephyr_sram)) &&
		     (uint64_t)DT_REG_ADDR(RAM_TEST_REGION) + DT_REG_SIZE(RAM_TEST_REGION) <=
			     (uint64_t)DT_REG_ADDR(DT_CHOSEN(zephyr_sram)) +
				     DT_REG_SIZE(DT_CHOSEN(zephyr_sram)),
	     "MTB-STL RAM test region must be inside zephyr,sram");
BUILD_ASSERT(RAM_REGIONS_DISJOINT(RAM_SAVE_REGION, DT_CHOSEN(zephyr_sram)),
	     "MTB-STL RAM save region must be reserved outside zephyr,sram");
BUILD_ASSERT(RAM_REGIONS_DISJOINT(RAM_TEST_REGION, RAM_SAVE_REGION),
	     "MTB-STL RAM test and save regions must not overlap");
BUILD_ASSERT(DT_REG_SIZE(RAM_SAVE_REGION) >= DT_REG_SIZE(RAM_TEST_REGION) ||
		     DT_REG_SIZE(RAM_TEST_REGION) % MAX(DT_REG_SIZE(RAM_SAVE_REGION), 1) == 0,
	     "MTB-STL RAM test size must be divisible by the smaller save-buffer size");

#undef RAM_REGION_CHECK
#undef RAM_REGIONS_DISJOINT

static enum post_result mtb_stl_ram_march_wrapper(const struct post_context *ctx)
{
	uint32_t primask;
	uint8_t result;

	ARG_UNUSED(ctx);

	primask = __get_PRIMASK();
	__disable_irq();
	result =
		SelfTest_SRAM(SRAM_MARCH_TEST_MODE, (uint8_t *)DT_REG_ADDR(RAM_TEST_REGION),
			      DT_REG_SIZE(RAM_TEST_REGION), (uint8_t *)DT_REG_ADDR(RAM_SAVE_REGION),
			      DT_REG_SIZE(RAM_SAVE_REGION));
	__set_PRIMASK(primask);

	return (result == 0) ? POST_RESULT_PASS : POST_RESULT_FAIL;
}

POST_TEST_DEFINE(mtb_stl_ram_march, POST_CAT_RAM, POST_LEVEL_PRE_KERNEL_1, 50,
		 POST_FLAG_BOOT_ONLY | POST_FLAG_DESTRUCTIVE | POST_FLAG_VENDOR,
		 mtb_stl_ram_march_wrapper, "MTB-STL RAM March Test");
#endif
