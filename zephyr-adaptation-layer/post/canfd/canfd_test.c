/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "../common.h"
#include "SelfTest_CANFD.h"

#include <cmsis_core.h>
#include <string.h>
#include <zephyr/device.h>
#include <zephyr/drivers/clock_control/clock_control_ifx_cat1.h>
#include <zephyr/drivers/pinctrl.h>
#include <zephyr/irq.h>

#define CANFD_TEST_NODE   DT_NODELABEL(canfd_test)
#define CANFD_DUT_NODE    DT_PHANDLE(CANFD_TEST_NODE, canfd)
#define CANFD_CTRL_NODE   DT_PARENT(CANFD_DUT_NODE)
#define CANFD_CLOCK_NODE  DT_CLOCKS_CTLR(CANFD_DUT_NODE)
#define CANFD_BASE_ADDR   DT_REG_ADDR_BY_NAME(CANFD_CTRL_NODE, wrapper)
#define CANFD_BASE        ((CANFD_Type *)CANFD_BASE_ADDR)
#define CANFD_CH_OFFSET   (DT_REG_ADDR_BY_NAME(CANFD_DUT_NODE, m_can) - CANFD_BASE_ADDR)
#define CANFD_CHAN        (CANFD_CH_OFFSET / CANFD_CH_SECTION_SIZE)
#define CANFD_MRAM_OFFSET DT_PROP_BY_IDX(CANFD_DUT_NODE, bosch_mram_cfg, 0)
#define CANFD_MRAM_ADDR   (DT_REG_ADDR_BY_NAME(CANFD_DUT_NODE, message_ram) + CANFD_MRAM_OFFSET)
#define CANFD_MRAM_WINDOW_SIZE DT_REG_SIZE_BY_NAME(CANFD_DUT_NODE, message_ram)
#define CANFD_IRQ         DT_IRQ_BY_NAME(CANFD_DUT_NODE, int0, irq)
#define CANFD_IRQ1        DT_IRQ_BY_NAME(CANFD_DUT_NODE, int1, irq)
#define CANFD_IRQ_PRIO    DT_IRQ_BY_NAME(CANFD_DUT_NODE, int0, priority)

#define CANFD_FIFO_ELEMENTS 3U
#define CANFD_ELEMENT_BYTES (8U + 64U)
/* The PDL reserves ten Tx event elements even when that FIFO is disabled. */
#define CANFD_MRAM_USED                                                                            \
	(4U + 2U * CANFD_FIFO_ELEMENTS * CANFD_ELEMENT_BYTES + 10U * 8U + CANFD_ELEMENT_BYTES)

BUILD_ASSERT(DT_NODE_HAS_COMPAT(CANFD_DUT_NODE, infineon_can) &&
		     DT_NODE_HAS_COMPAT(CANFD_CTRL_NODE, infineon_canfd_controller),
	     "The CAN FD test requires an Infineon CAN channel and controller");
BUILD_ASSERT(DT_PROP_OR(CANFD_DUT_NODE, zephyr_deferred_init, 0),
	     "The CAN FD test channel requires zephyr,deferred-init");
BUILD_ASSERT(!DT_PROP_OR(CANFD_CTRL_NODE, zephyr_deferred_init, 0),
	     "The CAN FD parent controller must initialize before POST");
BUILD_ASSERT(CANFD_CH_OFFSET % CANFD_CH_SECTION_SIZE == 0 && CANFD_CHAN < 2U,
	     "Invalid CAN FD channel address");
BUILD_ASSERT(CANFD_IRQ < CONFIG_NUM_IRQS && CANFD_IRQ1 < CONFIG_NUM_IRQS && CANFD_IRQ != CANFD_IRQ1,
	     "Invalid CAN FD interrupt lines");
BUILD_ASSERT(DT_REG_ADDR_BY_NAME(CANFD_DUT_NODE, message_ram) ==
		     DT_REG_ADDR_BY_NAME(CANFD_CTRL_NODE, mram),
	     "The PDL requires Message RAM offsets relative to the controller RAM base");
BUILD_ASSERT(CANFD_MRAM_OFFSET < CANFD_MRAM_WINDOW_SIZE &&
		     CANFD_MRAM_OFFSET + CANFD_MRAM_USED <= CANFD_MRAM_WINDOW_SIZE &&
		     CANFD_MRAM_WINDOW_SIZE <= DT_REG_SIZE_BY_NAME(CANFD_CTRL_NODE, mram),
	     "The CAN FD test layout does not fit in the channel's Message RAM");
BUILD_ASSERT(CANFD_MRAM_ADDR % sizeof(uint32_t) == 0, "CAN FD Message RAM must be aligned");
BUILD_ASSERT(DT_PROP_LEN(CANFD_TEST_NODE, canfd_nominal_bitrate) == 4 &&
		     DT_PROP_LEN(CANFD_TEST_NODE, canfd_data_bitrate) == 4,
	     "CAN FD bit timing requires four cells per phase");

#define CANFD_TIMING(prop, idx) DT_PROP_BY_IDX(CANFD_TEST_NODE, prop, idx)
#define CANFD_CHECK_TIMING(prop, brp_max, seg1_min, seg1_max, seg2_min, seg2_max)                  \
	BUILD_ASSERT(CANFD_TIMING(prop, 0) <= (brp_max) && CANFD_TIMING(prop, 1) >= (seg1_min) &&  \
			     CANFD_TIMING(prop, 1) <= (seg1_max) &&                                \
			     CANFD_TIMING(prop, 2) >= (seg2_min) &&                                \
			     CANFD_TIMING(prop, 2) <= (seg2_max) &&                                \
			     CANFD_TIMING(prop, 3) <= CANFD_TIMING(prop, 1) &&                     \
			     CANFD_TIMING(prop, 3) <= CANFD_TIMING(prop, 2),                       \
		     "Invalid CAN FD bit timing: " #prop)

CANFD_CHECK_TIMING(canfd_nominal_bitrate, 511U, 1U, 255U, 1U, 127U);
CANFD_CHECK_TIMING(canfd_data_bitrate, 31U, 0U, 31U, 0U, 15U);

PINCTRL_DT_DEV_CONFIG_DECLARE(CANFD_DUT_NODE);

#define CORTEX_M_CORE_VECTOR_COUNT 16U
#define CANFD_VECTOR_COUNT         (CORTEX_M_CORE_VECTOR_COUNT + CONFIG_NUM_IRQS)

/* Preserve Zephyr's original, potentially MPU-protected vector table. */
static uint32_t canfd_test_vectors[CANFD_VECTOR_COUNT]
	__aligned(1U << LOG2CEIL(MAX(256U, sizeof(uint32_t) * CANFD_VECTOR_COUNT)));
static cy_stc_canfd_context_t canfd_context;

#define CANFD_BITRATE(prop)                                                                        \
	{                                                                                          \
		.prescaler = CANFD_TIMING(prop, 0),                                                \
		.timeSegment1 = CANFD_TIMING(prop, 1),                                             \
		.timeSegment2 = CANFD_TIMING(prop, 2),                                             \
		.syncJumpWidth = CANFD_TIMING(prop, 3),                                            \
	}

static const cy_stc_canfd_bitrate_t canfd_nominal = CANFD_BITRATE(canfd_nominal_bitrate);
static const cy_stc_canfd_bitrate_t canfd_data = CANFD_BITRATE(canfd_data_bitrate);
static const cy_stc_canfd_transceiver_delay_compensation_t canfd_tdc;

/* The vendor test sends 0x60 (rejected) and 0x52 (accepted). */
static const cy_stc_id_filter_t canfd_sid_filter = {
	.sfid2 = 0x55,
	.sfid1 = 0x50,
	.sfec = CY_CANFD_SFEC_STORE_RX_FIFO_0,
	.sft = CY_CANFD_SFT_RANGE_SFID1_SFID2,
};
static const cy_stc_canfd_sid_filter_config_t canfd_sid_config = {
	.numberOfSIDFilters = 1,
	.sidFilter = &canfd_sid_filter,
};
static const cy_stc_canfd_extid_filter_config_t canfd_xid_config = {
	.numberOfEXTIDFilters = 0,
	.extidFilter = NULL,
	.extIDANDMask = 0x1FFFFFFFU,
};
static const cy_stc_canfd_global_filter_config_t canfd_global_filter = {
	.nonMatchingFramesStandard = CY_CANFD_REJECT_NON_MATCHING,
	.nonMatchingFramesExtended = CY_CANFD_REJECT_NON_MATCHING,
	.rejectRemoteFramesStandard = true,
	.rejectRemoteFramesExtended = true,
};
static const cy_en_canfd_fifo_config_t canfd_fifo_config = {
	.mode = CY_CANFD_FIFO_MODE_BLOCKING,
	.numberOfFIFOElements = CANFD_FIFO_ELEMENTS,
};
static const cy_stc_canfd_config_t canfd_config = {
	.canFDMode = true,
	.bitrate = &canfd_nominal,
	.fastBitrate = &canfd_data,
	.tdcConfig = &canfd_tdc,
	.sidFilterConfig = &canfd_sid_config,
	.extidFilterConfig = &canfd_xid_config,
	.globalFilterConfig = &canfd_global_filter,
	.rxBufferDataSize = CY_CANFD_BUFFER_DATA_SIZE_64,
	.rxFIFO1DataSize = CY_CANFD_BUFFER_DATA_SIZE_64,
	.rxFIFO0DataSize = CY_CANFD_BUFFER_DATA_SIZE_64,
	.txBufferDataSize = CY_CANFD_BUFFER_DATA_SIZE_64,
	.rxFIFO0Config = &canfd_fifo_config,
	.rxFIFO1Config = &canfd_fifo_config,
	.noOfTxBuffers = 1,
	.messageRAMaddress = CANFD_MRAM_ADDR,
	.messageRAMsize = CANFD_MRAM_USED,
};

ISR_DIRECT_DECLARE(mtb_stl_canfd_isr)
{
	ISR_DIRECT_PM();
	Cy_CANFD_IrqHandler(CANFD_BASE, CANFD_CHAN, &canfd_context);
	return 1;
}

static int canfd_test_prepare(void)
{
	struct ifx_cat1_clock clock = {
		.block = IFX_CAT1_PERIPHERAL_GROUP_ADJUST(
			DT_PROP_BY_IDX(CANFD_CLOCK_NODE, peri_group, 1),
			DT_PROP(CANFD_CLOCK_NODE, div_type)),
		.channel = DT_PROP(CANFD_CLOCK_NODE, channel),
	};
	const en_clk_dst_t clk_dst = DT_PROP(CANFD_DUT_NODE, clk_dst);
	cy_rslt_t clock_status;
	int err;

	err = pinctrl_apply_state(PINCTRL_DT_DEV_CONFIG_GET(CANFD_DUT_NODE), PINCTRL_STATE_DEFAULT);
	if (err != 0) {
		LOG_ERR("CAN FD test pin setup failed (%d)", err);
		return err;
	}
	clock_status = ifx_cat1_utils_peri_pclk_assign_divider(clk_dst, &clock);
	if (clock_status != CY_RSLT_SUCCESS) {
		LOG_ERR("CAN FD test clock setup failed (%u)", (unsigned int)clock_status);
		return -EIO;
	}
	if (ifx_cat1_utils_peri_pclk_get_frequency(clk_dst, &clock) == 0U) {
		LOG_ERR("CAN FD test clock is stopped");
		return -EIO;
	}

	return 0;
}

static enum post_result mtb_stl_canfd_wrapper(const struct post_context *ctx)
{
	const struct device *dut = DEVICE_DT_GET(CANFD_DUT_NODE);
	enum post_result result = POST_RESULT_ERROR;
	cy_en_canfd_status_t status;
	uint32_t saved_priority;
	uint32_t saved_vtor;
	unsigned int key;
	uint8_t ret;
	int err;

	ARG_UNUSED(ctx);

	if (device_is_ready(dut) || irq_is_enabled(CANFD_IRQ) || irq_is_enabled(CANFD_IRQ1)) {
		LOG_ERR("%s: CAN FD test requires an uninitialized driver and disabled IRQs",
			dut->name);
		return POST_RESULT_ERROR;
	}
	if (!device_is_ready(DEVICE_DT_GET(CANFD_CTRL_NODE)) ||
	    !device_is_ready(DEVICE_DT_GET(CANFD_CLOCK_NODE))) {
		LOG_ERR("CAN FD controller or clock device is not ready");
		return POST_RESULT_ERROR;
	}
	if (canfd_test_prepare() != 0) {
		return POST_RESULT_ERROR;
	}

	/* Seed cleanup bounds even if PDL initialization only partially succeeds. */
	canfd_context.messageRAMaddress = CANFD_MRAM_ADDR;
	canfd_context.messageRAMsize = CANFD_MRAM_USED;
	status = Cy_CANFD_Init(CANFD_BASE, CANFD_CHAN, &canfd_config, &canfd_context);
	if (status != CY_CANFD_SUCCESS) {
		LOG_ERR("CAN FD test initialization failed (%d)", (int)status);
		goto cleanup;
	}

	key = irq_lock();
	saved_vtor = SCB->VTOR;
	saved_priority = NVIC_GetPriority(CANFD_IRQ);
	memcpy(canfd_test_vectors, (const void *)(uintptr_t)saved_vtor, sizeof(canfd_test_vectors));
	canfd_test_vectors[CORTEX_M_CORE_VECTOR_COUNT + CANFD_IRQ] =
		(uint32_t)(uintptr_t)mtb_stl_canfd_isr;
	arm_irq_priority_set(CANFD_IRQ, CANFD_IRQ_PRIO, 0);
	SCB->VTOR = (uint32_t)(uintptr_t)canfd_test_vectors;
	__DSB();
	__ISB();
	Cy_CANFD_ClearInterrupt(CANFD_BASE, CANFD_CHAN,
				Cy_CANFD_GetInterruptStatus(CANFD_BASE, CANFD_CHAN));
	NVIC_ClearPendingIRQ(CANFD_IRQ);
	irq_enable(CANFD_IRQ);
	irq_unlock(key);

	ret = SelfTest_CANFD(CANFD_BASE, CANFD_CHAN, &canfd_config, &canfd_context,
			     CY_CANFD_TEST_MODE_INTERNAL_LOOP_BACK);
	result = ret == OK_STATUS ? POST_RESULT_PASS : POST_RESULT_FAIL;
	if (result != POST_RESULT_PASS) {
		LOG_ERR("CAN FD vendor self-test failed (%u)", ret);
	}

	key = irq_lock();
	irq_disable(CANFD_IRQ);
	SCB->VTOR = saved_vtor;
	NVIC_SetPriority(CANFD_IRQ, saved_priority);
	__DSB();
	__ISB();
	irq_unlock(key);

cleanup:
	/* Both NVIC lines remain disabled, including on partial initialization failure. */
	Cy_CANFD_SetInterruptMask(CANFD_BASE, CANFD_CHAN, 0U);
	Cy_CANFD_EnableInterruptLine(CANFD_BASE, CANFD_CHAN, 0U);
	status = Cy_CANFD_DeInit(CANFD_BASE, CANFD_CHAN, &canfd_context);
	Cy_CANFD_ClearInterrupt(CANFD_BASE, CANFD_CHAN,
				Cy_CANFD_GetInterruptStatus(CANFD_BASE, CANFD_CHAN));
	NVIC_ClearPendingIRQ(CANFD_IRQ);
	NVIC_ClearPendingIRQ(CANFD_IRQ1);
	if (status != CY_CANFD_SUCCESS) {
		LOG_ERR("CAN FD shutdown failed (%d); Zephyr driver remains uninitialized",
			(int)status);
		return POST_RESULT_ERROR;
	}
	if (result != POST_RESULT_PASS) {
		return result;
	}

	err = device_init(dut);
	if (err != 0) {
		LOG_ERR("%s: Zephyr CAN initialization failed after POST (%d)", dut->name, err);
		return POST_RESULT_ERROR;
	}

	LOG_INF("CAN FD POST handoff complete: Zephyr driver ready");
	return POST_RESULT_PASS;
}

/* Apply pins and hand off before the startup register check at priority 51. */
POST_TEST_DEFINE(mtb_stl_canfd, POST_CAT_CAN, POST_LEVEL_POST_KERNEL, 45,
		 POST_FLAG_BOOT_ONLY | POST_FLAG_VENDOR, mtb_stl_canfd_wrapper,
		 "MTB-STL CAN FD Loopback Test");
