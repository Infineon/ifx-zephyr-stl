/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "flash_test.h"

#ifdef CONFIG_POST_MTB_STL_FLASH

/* Patched after linking over [DEVICE_FLASH_BASE, &flash_StoredCheckSum). */
static volatile const uint64_t flash_StoredCheckSum
	__attribute__((used, section(".flash_checksum"))) = 0ULL;

static enum post_result mtb_stl_flash_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	static bool flash_test_initialized;
	uint8_t res;
	uint32_t flash_base;
	uint32_t flash_size;
	uint32_t flash_start_addr;
	uint32_t flash_end_addr;
	uint32_t checksum_addr;
	uint8_t flash_CheckSum_temp;

	flash_base = DEVICE_FLASH_BASE;
	flash_size = DEVICE_FLASH_SIZE;

	checksum_addr = (uint32_t)(uintptr_t)&flash_StoredCheckSum;

	flash_start_addr = flash_base;

	/* Exclude the checksum word itself from the checked range. */
	if ((checksum_addr >= flash_base + FLASH_RESERVED_CHECKSUM_SIZE) &&
	    (checksum_addr < flash_base + flash_size)) {
		flash_end_addr = checksum_addr;
	} else {
		flash_end_addr = flash_base + flash_size - FLASH_RESERVED_CHECKSUM_SIZE;
		LOG_WRN("Checksum at 0x%08lX outside flash [0x%08lX, 0x%08lX), using end-8",
			(unsigned long)checksum_addr, (unsigned long)flash_base,
			(unsigned long)(flash_base + flash_size));
	}

	LOG_INF("Flash: base=0x%08lX, size=0x%08lX", (unsigned long)flash_base,
		(unsigned long)flash_size);
	LOG_INF("Checksum range: start=0x%08lX, end=0x%08lX (checksum at 0x%08lX, "
		"value=0x%016llX)",
		(unsigned long)flash_start_addr, (unsigned long)flash_end_addr,
		(unsigned long)checksum_addr, (unsigned long long)flash_StoredCheckSum);

	if (flash_start_addr >= flash_end_addr) {
		LOG_ERR("Invalid flash range: start=0x%08lX >= end=0x%08lX",
			(unsigned long)flash_start_addr, (unsigned long)flash_end_addr);
		return POST_RESULT_FAIL;
	}

	if (flash_end_addr > flash_base + flash_size) {
		LOG_ERR("Flash end address exceeds flash: end=0x%08lX > 0x%08lX",
			(unsigned long)flash_end_addr, (unsigned long)(flash_base + flash_size));
		return POST_RESULT_FAIL;
	}

	/* Ensure addresses are 4-byte aligned (required for uint32_t access) */
	if ((flash_start_addr & 0x3) != 0 || (flash_end_addr & 0x3) != 0) {
		LOG_ERR("Flash addresses must be 4-byte aligned: start=0x%08lX, end=0x%08lX",
			(unsigned long)flash_start_addr, (unsigned long)flash_end_addr);
		return POST_RESULT_FAIL;
	}

	if (!flash_test_initialized) {
		SelfTest_Flash_init(flash_start_addr, flash_end_addr, flash_StoredCheckSum);
		flash_test_initialized = true;
	}

	int64_t start = k_uptime_get();

	do {
		res = SelfTest_FlashCheckSum(FLASH_DOUBLE_WORDS_TO_TEST);
		if (res == PASS_STILL_TESTING_STATUS &&
		    k_uptime_get() - start >= CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS) {
			LOG_ERR("Flash self-test timed out");
			return POST_RESULT_FAIL;
		}
	} while (res == PASS_STILL_TESTING_STATUS);

	if (res == ERROR_STATUS) {
		LOG_ERR("FLASH CHECKSUM:");
		printk("0x");
		for (int16_t i = sizeof(flash_CheckSum) - 1; i >= 0; i--) {
			flash_CheckSum_temp = (uint8_t)(flash_CheckSum >> (i * 8u));
			printk("%02X", flash_CheckSum_temp);
		}
		printk("\n");
		return POST_RESULT_FAIL;
	}

	return (res == PASS_COMPLETE_STATUS) ? POST_RESULT_PASS : POST_RESULT_FAIL;
}

POST_TEST_DEFINE(mtb_stl_flash, POST_CAT_FLASH, POST_LEVEL_APPLICATION, 50,
		 POST_FLAG_RUNTIME_OK | POST_FLAG_VENDOR, mtb_stl_flash_wrapper,
		 "MTB-STL Flash Checksum Test");
#endif
