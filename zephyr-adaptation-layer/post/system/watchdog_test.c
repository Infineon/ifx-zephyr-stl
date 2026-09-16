/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "watchdog_test.h"

#ifdef CONFIG_POST_MTB_STL_WDT
/*
 * WDT test causes a deliberate system reset on the first run.  After the
 * reset the test detects CY_SYSLIB_RESET_HWWDT and returns OK immediately.
 * On PSoC4 the WDT is not cleared by a watchdog reset, so we must disable
 * it after the test returns to prevent an infinite reboot loop.
 */
static enum post_result mtb_stl_wdt_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);
	uint8_t res = SelfTest_WDT();

	/* Disable WDT unconditionally: on the pass path it fired (still
	 * enabled after reset); on the fail path it was never armed. */
	Cy_WDT_ClearInterrupt();
	Cy_WDT_Disable();

	return (res == 0) ? POST_RESULT_PASS : POST_RESULT_FAIL;
}
POST_TEST_DEFINE(mtb_stl_wdt, POST_CAT_WATCHDOG, POST_LEVEL_APPLICATION, 50,
		 POST_FLAG_VENDOR | POST_FLAG_DESTRUCTIVE, mtb_stl_wdt_wrapper,
		 "MTB-STL Watchdog Reset Test");
#endif
