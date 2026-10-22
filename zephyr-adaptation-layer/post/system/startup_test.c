/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "startup_test.h"

#ifdef CONFIG_POST_MTB_STL_STARTUP_CFGREG

#include <errno.h>
#include <mtb_stl/startup.h>

#include "SelfTest_Flash.h"

BUILD_ASSERT(STARTUP_CFG_REGS_MODE == CFG_REGS_TO_FLASH_MODE,
	     "Startup POST requires read-only verification, not vendor CRC auto-provisioning");

#define STARTUP_REFERENCE_SIZE (CONF_REG_NUMBER_OF_ROWS * CY_FLASH_SIZEOF_ROW)
#if defined(CY_IP_MXFLASHC_VERSION_ECT)
#define STARTUP_REFERENCE_DATA_SIZE STARTUP_REFERENCE_SIZE
#else
/* The vendor preserves these trailing checksum bytes when writing the row. */
#define STARTUP_REFERENCE_DATA_SIZE (STARTUP_REFERENCE_SIZE - FLASH_RESERVED_CHECKSUM_SIZE)
#endif
#define STARTUP_FLASH_NODE DT_CHOSEN(zephyr_flash)
#if DT_NODE_HAS_COMPAT(STARTUP_FLASH_NODE, zephyr_mapped_partition)
#define STARTUP_FLASH_CONTROLLER DT_MTD_FROM_MAPPED_PARTITION(STARTUP_FLASH_NODE)
#else
#define STARTUP_FLASH_CONTROLLER DT_PARENT(STARTUP_FLASH_NODE)
#endif
#define STARTUP_ERASE_VALUE DT_PROP(STARTUP_FLASH_CONTROLLER, erase_value)

static K_SEM_DEFINE(startup_lock, 1, 1);

static bool startup_reference_blank(void)
{
	const volatile uint8_t *reference = (const volatile uint8_t *)CONF_REG_FIRST_ROW_ADDR;

	for (size_t i = 0; i < STARTUP_REFERENCE_DATA_SIZE; i++) {
		if (reference[i] != STARTUP_ERASE_VALUE) {
			return false;
		}
	}
	return true;
}

static int startup_acquire(void)
{
	if (k_is_in_isr()) {
		LOG_ERR("Startup register operations require thread context");
		return -EWOULDBLOCK;
	}
	if (k_sem_take(&startup_lock, K_NO_WAIT) != 0) {
		LOG_ERR("Startup register operation already in progress");
		return -EBUSY;
	}
#if defined(SELFTEST_PSOC6_FAMILY)
	SelfTests_Init_StartUp_ConfigReg();
#endif
	return 0;
}

#ifdef CONFIG_POST_MTB_STL_SAVE_STARTUP_CFGREG
int mtb_stl_startup_provision(void)
{
	int ret = startup_acquire();

	if (ret != 0) {
		return ret;
	}
	if (!startup_reference_blank()) {
		LOG_ERR("Startup reference is not blank; refusing to overwrite it");
		ret = -EALREADY;
		goto out;
	}

	cy_en_flashdrv_status_t status = SelfTests_Save_StartUp_ConfigReg();

	if (status != CY_FLASH_DRV_SUCCESS) {
		LOG_ERR("Startup reference write failed (%d)", status);
		ret = -EIO;
	} else if (startup_reference_blank() || SelfTests_StartUp_ConfigReg() != OK_STATUS) {
		LOG_ERR("Startup reference readback verification failed");
		ret = -EIO;
	} else {
		LOG_INF("Startup reference provisioning PASS");
	}
out:
	k_sem_give(&startup_lock);
	return ret;
}
#endif

static enum post_result mtb_stl_startup_verify(const struct post_context *ctx)
{
	enum post_result result = POST_RESULT_ERROR;

	ARG_UNUSED(ctx);
	if (startup_acquire() != 0) {
		return result;
	}
	if (startup_reference_blank()) {
		LOG_ERR("Startup reference is blank; explicit provisioning required");
	} else if (SelfTests_StartUp_ConfigReg() != OK_STATUS) {
		LOG_ERR("Startup configuration differs from the provisioned reference");
		result = POST_RESULT_FAIL;
	} else {
		result = POST_RESULT_PASS;
	}
	k_sem_give(&startup_lock);
	return result;
}

POST_TEST_DEFINE(mtb_stl_run_startup_cfgreg, POST_CAT_STARTUP_CFG_REG, POST_LEVEL_POST_KERNEL, 51,
		 POST_FLAG_VENDOR | POST_FLAG_RUNTIME_OK, mtb_stl_startup_verify,
		 "MTB-STL Startup Reg Test");
#endif
