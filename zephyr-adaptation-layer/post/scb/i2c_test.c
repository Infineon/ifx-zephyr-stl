/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "i2c_test.h"

#ifdef CONFIG_POST_MTB_STL_I2C

#include <cmsis_core.h>
#include <string.h>
#include <zephyr/device.h>
#include <zephyr/drivers/clock_control/clock_control_ifx_cat1.h>
#include <zephyr/drivers/pinctrl.h>
#include <zephyr/sys/util.h>

BUILD_ASSERT(DT_PROP_OR(I2C_MASTER_TEST_NODE, zephyr_deferred_init, 0),
	     "The I2C test master requires zephyr,deferred-init");
BUILD_ASSERT(DT_PROP_OR(I2C_SLAVE_TEST_NODE, zephyr_deferred_init, 0),
	     "The I2C test slave requires zephyr,deferred-init");
BUILD_ASSERT(DT_NODE_HAS_COMPAT(I2C_MASTER_TEST_NODE, infineon_i2c) &&
		     DT_NODE_HAS_COMPAT(I2C_SLAVE_TEST_NODE, infineon_i2c),
	     "The I2C test requires Infineon PDL I2C devices");
BUILD_ASSERT(DT_IRQN(I2C_MASTER_TEST_NODE) != DT_IRQN(I2C_SLAVE_TEST_NODE),
	     "The I2C test requires distinct master and slave IRQs");
BUILD_ASSERT(!DT_SAME_NODE(DT_CLOCKS_CTLR(I2C_MASTER_TEST_NODE),
			  DT_CLOCKS_CTLR(I2C_SLAVE_TEST_NODE)),
	     "The I2C test requires separate clock dividers");

PINCTRL_DT_DEV_CONFIG_DECLARE(I2C_MASTER_TEST_NODE);
PINCTRL_DT_DEV_CONFIG_DECLARE(I2C_SLAVE_TEST_NODE);

static cy_stc_scb_i2c_context_t i2c_master_context;
static cy_stc_scb_i2c_context_t i2c_slave_context;
static uint8_t i2c_slave_read_buf[PACKET_SIZE];
static uint8_t i2c_slave_write_buf[PACKET_SIZE];

/* External IRQ vectors follow the 16 Cortex-M core vector entries. */
#define CORTEX_M_CORE_VECTOR_COUNT 16U
#define I2C_VECTOR_COUNT (CORTEX_M_CORE_VECTOR_COUNT + CONFIG_NUM_IRQS)

/* Split long waits: 60 s exceeds WAIT_FOR's 32-bit cycle range at 180 MHz. */
#define I2C_TEST_WAIT_FOR(expr, timeout_ms, delay_stmt)                                         \
	({                                                                                   \
		int64_t _i2c_remaining_ms = (timeout_ms);                                      \
		int64_t _i2c_deadline = k_uptime_get() + _i2c_remaining_ms;                     \
		bool _i2c_ready;                                                             \
                                                                                             \
		do {                                                                         \
			_i2c_ready = WAIT_FOR(                                                \
				expr, MIN(_i2c_remaining_ms, MSEC_PER_SEC) * USEC_PER_MSEC,    \
				delay_stmt);                                                 \
			_i2c_remaining_ms = _i2c_deadline - k_uptime_get();                     \
			if (!_i2c_ready && _i2c_remaining_ms > 0) {                            \
				delay_stmt;                                                  \
				_i2c_remaining_ms = _i2c_deadline - k_uptime_get();             \
			}                                                                    \
		} while (!_i2c_ready && _i2c_remaining_ms > 0);                                \
		_i2c_ready;                                                                   \
	})

/* Keep Zephyr's original, potentially MPU-protected vector table untouched. */
static uint32_t i2c_test_vectors[I2C_VECTOR_COUNT]
	__aligned(1U << LOG2CEIL(MAX(256U, sizeof(uint32_t) * I2C_VECTOR_COUNT)));

/* Master configuration */
static const cy_stc_scb_i2c_config_t i2c_master_config = {
	.i2cMode = CY_SCB_I2C_MASTER,
	.useRxFifo = DT_PROP(I2C_TEST_NODE, i2c_master_use_rxfifo),
	.useTxFifo = DT_PROP(I2C_TEST_NODE, i2c_master_use_txfifo),
	.slaveAddress = 0U,
	.slaveAddressMask = 0U,
	.acceptAddrInFifo = false,
	.ackGeneralAddr = false,
	.enableWakeFromSleep = false,
	.enableDigitalFilter = false,
	.lowPhaseDutyCycle = DT_PROP(I2C_TEST_NODE, i2c_master_lp_duty_cycle),
	.highPhaseDutyCycle = DT_PROP(I2C_TEST_NODE, i2c_master_hp_duty_cycle),
};

/* Slave configuration */
static const cy_stc_scb_i2c_config_t i2c_slave_config = {
	.i2cMode = CY_SCB_I2C_SLAVE,
	.useRxFifo = DT_PROP(I2C_TEST_NODE, i2c_slave_use_rxfifo),
	.useTxFifo = DT_PROP(I2C_TEST_NODE, i2c_slave_use_txfifo),
	.slaveAddress = DT_PROP(I2C_TEST_NODE, i2c_test_slave_addrs),
	.slaveAddressMask = DT_PROP(I2C_TEST_NODE, i2c_test_slave_addrs_mask),
	.acceptAddrInFifo = false,
	.ackGeneralAddr = false,
	.enableWakeFromSleep = false,
	.enableDigitalFilter = false,
	.lowPhaseDutyCycle = 0,
	.highPhaseDutyCycle = 0,
};

/* Direct test ISRs use STL contexts while the normal drivers remain deferred. */
ISR_DIRECT_DECLARE(mtb_stl_i2c_slave_isr)
{
	CySCB_Type *i2c_slave = (CySCB_Type *)DT_REG_ADDR(I2C_SLAVE_TEST_NODE);

	ISR_DIRECT_PM();
	Cy_SCB_I2C_Interrupt(i2c_slave, &i2c_slave_context);
	return 1;
}

ISR_DIRECT_DECLARE(mtb_stl_i2c_master_isr)
{
	CySCB_Type *i2c_master = (CySCB_Type *)DT_REG_ADDR(I2C_MASTER_TEST_NODE);

	ISR_DIRECT_PM();
	Cy_SCB_I2C_Interrupt(i2c_master, &i2c_master_context);
	return 1;
}

struct i2c_test_device {
	const struct device *dev;
	const struct device *clock_dev;
	const struct pinctrl_dev_config *pinctrl;
	CySCB_Type *base;
	const cy_stc_scb_i2c_config_t *config;
	cy_stc_scb_i2c_context_t *context;
	struct ifx_cat1_clock clock;
	en_clk_dst_t clk_dst;
	IRQn_Type irq;
	unsigned int priority;
	void (*isr)(void);
};

#define I2C_TEST_DEVICE(node, cfg, ctx, handler)                                                \
	{                                                                                     \
		.dev = DEVICE_DT_GET(node),                                                    \
		.clock_dev = DEVICE_DT_GET(DT_CLOCKS_CTLR(node)),                              \
		.pinctrl = PINCTRL_DT_DEV_CONFIG_GET(node),                                    \
		.base = (CySCB_Type *)DT_REG_ADDR(node),                                       \
		.config = cfg, .context = ctx,                                                \
		.clock = {.block = DT_PROP(DT_CLOCKS_CTLR(node), div_type),                    \
			  .channel = DT_PROP(DT_CLOCKS_CTLR(node), channel)},                \
		.clk_dst = DT_PROP(node, clk_dst), .irq = DT_IRQN(node),                       \
		.priority = DT_IRQ(node, priority), .isr = handler,                            \
	}

static const struct i2c_test_device i2c_test_devices[] = {
	I2C_TEST_DEVICE(I2C_MASTER_TEST_NODE, &i2c_master_config, &i2c_master_context,
			mtb_stl_i2c_master_isr),
	I2C_TEST_DEVICE(I2C_SLAVE_TEST_NODE, &i2c_slave_config, &i2c_slave_context,
			mtb_stl_i2c_slave_isr),
};

/* Apply pins and connect the configured clock before driver initialization. */
static int i2c_test_init(const struct i2c_test_device *dut)
{
	int err = pinctrl_apply_state(dut->pinctrl, PINCTRL_STATE_DEFAULT);
	cy_rslt_t clock_status;
	cy_en_scb_i2c_status_t status;

	if (err != 0) {
		LOG_ERR("%s: I2C test pin setup failed (%d)", dut->dev->name, err);
		return err;
	}

	clock_status = ifx_cat1_utils_peri_pclk_assign_divider(dut->clk_dst, &dut->clock);
	if (clock_status != CY_RSLT_SUCCESS) {
		LOG_ERR("%s: I2C test clock setup failed (%u)", dut->dev->name,
			(unsigned int)clock_status);
		return -EIO;
	}
	if (ifx_cat1_utils_peri_pclk_get_frequency(dut->clk_dst, &dut->clock) == 0U) {
		LOG_ERR("%s: I2C test clock is stopped", dut->dev->name);
		return -EIO;
	}

	status = Cy_SCB_I2C_Init(dut->base, dut->config, dut->context);
	if (status != CY_SCB_I2C_SUCCESS) {
		LOG_ERR("%s: I2C test initialization failed (%d)", dut->dev->name, status);
		return -EIO;
	}

	return 0;
}

static enum post_result mtb_stl_i2c_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	CySCB_Type *i2c_master = (CySCB_Type *)DT_REG_ADDR(I2C_MASTER_TEST_NODE);
	CySCB_Type *i2c_slave = (CySCB_Type *)DT_REG_ADDR(I2C_SLAVE_TEST_NODE);
	enum post_result result = POST_RESULT_ERROR;
	uint32_t priorities[ARRAY_SIZE(i2c_test_devices)];
	uint32_t saved_vtor = 0U;
	size_t initialized = 0U;
	bool irqs_installed = false;
	bool completed;
	uint8_t ret = PASS_STILL_TESTING_STATUS;
	unsigned int key;

	for (size_t i = 0; i < ARRAY_SIZE(i2c_test_devices); i++) {
		const struct i2c_test_device *dut = &i2c_test_devices[i];

		if (device_is_ready(dut->dev) || irq_is_enabled(dut->irq)) {
			LOG_ERR("%s: I2C test requires an uninitialized device and disabled IRQ",
				dut->dev->name);
			return POST_RESULT_ERROR;
		}
		if (!device_is_ready(dut->clock_dev)) {
			LOG_ERR("%s: I2C test clock device is not ready", dut->dev->name);
			return POST_RESULT_ERROR;
		}
	}

	for (size_t i = 0; i < ARRAY_SIZE(i2c_test_devices); i++) {
		if (i2c_test_init(&i2c_test_devices[i]) != 0) {
			goto out;
		}
		initialized++;
	}

	Cy_SCB_I2C_SlaveConfigReadBuf(i2c_slave, i2c_slave_read_buf, PACKET_SIZE,
				      &i2c_slave_context);
	Cy_SCB_I2C_SlaveConfigWriteBuf(i2c_slave, i2c_slave_write_buf, PACKET_SIZE,
				       &i2c_slave_context);

	/* Route test IRQs to STL contexts, not the deferred drivers' ISRs. */
	key = irq_lock();
	saved_vtor = SCB->VTOR;
	memcpy(i2c_test_vectors, (const void *)(uintptr_t)saved_vtor, sizeof(i2c_test_vectors));
	for (size_t i = 0; i < ARRAY_SIZE(i2c_test_devices); i++) {
		const struct i2c_test_device *dut = &i2c_test_devices[i];

		priorities[i] = NVIC_GetPriority(dut->irq);
		i2c_test_vectors[CORTEX_M_CORE_VECTOR_COUNT + dut->irq] =
			(uint32_t)(uintptr_t)dut->isr;
		arm_irq_priority_set(dut->irq, dut->priority, 0);
	}
	SCB->VTOR = (uint32_t)(uintptr_t)i2c_test_vectors;
	__DSB();
	__ISB();
	irqs_installed = true;

	for (size_t i = 0; i < ARRAY_SIZE(i2c_test_devices); i++) {
		const struct i2c_test_device *dut = &i2c_test_devices[i];

#if defined(CY_IP_M0S8CPUSSV3)
		Cy_SCB_I2C_Enable(dut->base, dut->context);
#else
		Cy_SCB_I2C_Enable(dut->base);
#endif
		NVIC_ClearPendingIRQ(dut->irq);
		irq_enable(dut->irq);
	}
	irq_unlock(key);

	k_busy_wait(1000U);

	completed = I2C_TEST_WAIT_FOR(
		(ret = SelfTest_I2C_SCB(i2c_master, &i2c_master_context, i2c_slave,
				       &i2c_slave_context, i2c_slave_read_buf,
				       i2c_slave_write_buf)) != PASS_STILL_TESTING_STATUS,
		CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS, k_busy_wait(10U));
	if (!completed) {
		LOG_ERR("I2C self-test timed out");
	}
	result = (ret == PASS_COMPLETE_STATUS) ? POST_RESULT_PASS : POST_RESULT_FAIL;

	if (!I2C_TEST_WAIT_FOR(
		    (Cy_SCB_I2C_MasterGetStatus(i2c_master, &i2c_master_context) &
		     CY_SCB_I2C_MASTER_BUSY) == 0U &&
			    (Cy_SCB_I2C_SlaveGetStatus(i2c_slave, &i2c_slave_context) &
			     (CY_SCB_I2C_SLAVE_RD_BUSY | CY_SCB_I2C_SLAVE_WR_BUSY)) == 0U &&
			    !Cy_SCB_I2C_IsBusBusy(i2c_master),
		    CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS, k_busy_wait(1U))) {
		LOG_ERR("I2C shutdown timed out; Zephyr drivers remain uninitialized");
		result = POST_RESULT_ERROR;
	}

out:
	/* Stop SCBs and clear pending IRQs before restoring Zephyr's vectors. */
	key = irq_lock();
	for (size_t i = 0; i < initialized; i++) {
		const struct i2c_test_device *dut = &i2c_test_devices[i];

		irq_disable(dut->irq);
		Cy_SCB_I2C_Disable(dut->base, dut->context);
		Cy_SCB_I2C_DeInit(dut->base);
		NVIC_ClearPendingIRQ(dut->irq);
	}
	if (irqs_installed) {
		SCB->VTOR = saved_vtor;
		for (size_t i = 0; i < ARRAY_SIZE(i2c_test_devices); i++) {
			NVIC_SetPriority(i2c_test_devices[i].irq, priorities[i]);
		}
		__DSB();
		__ISB();
	}
	irq_unlock(key);

	/* Start normal drivers only after PASS and successful cleanup. */
	if (result != POST_RESULT_PASS) {
		return result;
	}

	for (size_t i = 0; i < ARRAY_SIZE(i2c_test_devices); i++) {
		const struct i2c_test_device *dut = &i2c_test_devices[i];
		int err = device_init(dut->dev);

		if (err != 0) {
			LOG_ERR("%s: Zephyr I2C initialization failed after POST (%d)",
				dut->dev->name, err);
			irq_disable(dut->irq);
			Cy_SCB_I2C_Disable(dut->base, dut->context);
			Cy_SCB_I2C_DeInit(dut->base);
			NVIC_ClearPendingIRQ(dut->irq);
			return POST_RESULT_ERROR;
		}
	}

	LOG_INF("I2C POST handoff complete: Zephyr drivers ready");
	return POST_RESULT_PASS;
}

/* Register MTB-STL test */
POST_TEST_DEFINE(mtb_stl_i2c, POST_CAT_I2C, POST_LEVEL_APPLICATION, 50, 0, mtb_stl_i2c_wrapper,
		 "MTB-STL I2C Test");

#endif /* CONFIG_POST_MTB_STL_I2C */
