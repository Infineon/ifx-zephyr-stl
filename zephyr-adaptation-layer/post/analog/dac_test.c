/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "dac_test.h"

#ifdef CONFIG_POST_MTB_STL_DAC

#if CY_IP_MXS40MCPASS_VERSION == 3U

#include <zephyr/device.h>
#include <zephyr/irq.h>
#include <cy_hppass_dac.h>

#define DAC_STL_ACCURACY 100
#define DAC_STL_SHUTDOWN_US 1000U
#define DAC_STL_ENABLE_MASK HPPASS_DAC_BUFFER_DAC_BUFFER_DAC_BUFFER_CFG_ENABLE_Msk

BUILD_ASSERT(DT_PROP_LEN(DAC_TEST_NODE, dacs) == 2,
	     "The PSC3M6 DAC test requires standalone DAC0 and DAC1");
BUILD_ASSERT(DT_NODE_HAS_COMPAT(DAC_STL_HPPASS_NODE, infineon_hppass_analog_v3) &&
		     DT_REG_ADDR(DAC_STL_HPPASS_NODE) == HPPASS_BASE,
	     "The PSC3M6 DAC test requires the MCPASS v3 parent");
BUILD_ASSERT(DT_SAME_NODE(DT_PARENT(DAC_STL_DAC1_NODE), DAC_STL_HPPASS_NODE) &&
		     DT_CHILD_NUM_STATUS_OKAY(DAC_STL_HPPASS_NODE) == 2,
	     "Only the two standalone DAC children may be enabled during DAC POST");
BUILD_ASSERT((DT_NODE_HAS_COMPAT(DAC_STL_DAC0_NODE, infineon_hppass_dac) ||
		      DT_NODE_HAS_COMPAT(DAC_STL_DAC0_NODE, infineon_hppass_dac_v3)) &&
		     (DT_NODE_HAS_COMPAT(DAC_STL_DAC1_NODE, infineon_hppass_dac) ||
		      DT_NODE_HAS_COMPAT(DAC_STL_DAC1_NODE, infineon_hppass_dac_v3)),
	     "The DAC test requires standalone DAC devices, not CSG DACs");
BUILD_ASSERT(DT_REG_ADDR(DAC_STL_DAC0_NODE) ==
		     HPPASS_BASE + offsetof(HPPASS_Type, DAC_BUFFER) &&
		     DT_REG_ADDR(DAC_STL_DAC1_NODE) ==
		     DT_REG_ADDR(DAC_STL_DAC0_NODE) + sizeof(HPPASS_DAC_BUFFER_DAC_BUFFER_Type),
	     "dacs must list standalone DAC0 followed by DAC1");
BUILD_ASSERT(DT_PROP_OR(DAC_STL_HPPASS_NODE, zephyr_deferred_init, 0) &&
		     DT_PROP_OR(DAC_STL_DAC0_NODE, zephyr_deferred_init, 0) &&
		     DT_PROP_OR(DAC_STL_DAC1_NODE, zephyr_deferred_init, 0),
	     "HPPASS and both DAC drivers require zephyr,deferred-init");

#define DAC_STL_CHILD_IRQ(node) \
	COND_CODE_1(DT_NODE_HAS_PROP(node, interrupts), (DT_IRQN(node),), ())

static const unsigned int dac_stl_irqs[] = {
	DT_IRQN(DAC_STL_HPPASS_NODE),
	DT_FOREACH_CHILD(DAC_STL_HPPASS_NODE, DAC_STL_CHILD_IRQ)
};

static int mtb_stl_dac_cleanup(void)
{
	/* Release the vendor's latched triggers before waiting for SAR to drain. */
	Cy_HPPASS_ClearFwTriggerLevel(CY_HPPASS_TRIG_0_MSK | CY_HPPASS_TRIG_1_MSK);

	if (!WAIT_FOR(!Cy_HPPASS_AC_IsRunning() && !Cy_HPPASS_SAR_IsBusy() &&
			      !Cy_HPPASS_DAC_Buf_IsBusy(0U) && !Cy_HPPASS_DAC_Buf_IsBusy(1U),
		      DAC_STL_SHUTDOWN_US, k_busy_wait(1U))) {
		LOG_ERR("DAC POST shutdown timed out; reset before using HPPASS");
		LOG_ERR("DAC POST activity: AC=%d SAR=%d DAC0=%d DAC1=%d",
			Cy_HPPASS_AC_IsRunning(), Cy_HPPASS_SAR_IsBusy(),
			Cy_HPPASS_DAC_Buf_IsBusy(0U), Cy_HPPASS_DAC_Buf_IsBusy(1U));
		return -ETIMEDOUT;
	}

	Cy_HPPASS_DAC_Disable(0U);
	Cy_HPPASS_DAC_Disable(1U);
	Cy_HPPASS_DeInit();
	for (size_t i = 0; i < ARRAY_SIZE(dac_stl_irqs); i++) {
		NVIC_ClearPendingIRQ(dac_stl_irqs[i]);
	}

	if (!WAIT_FOR(!Cy_HPPASS_AC_IsBlockReady() &&
			      (HPPASS_DAC_CFG(HPPASS_BASE, 0U) & DAC_STL_ENABLE_MASK) == 0U &&
			      (HPPASS_DAC_CFG(HPPASS_BASE, 1U) & DAC_STL_ENABLE_MASK) == 0U,
		      DAC_STL_SHUTDOWN_US, k_busy_wait(1U))) {
		LOG_ERR("DAC POST cleanup failed; HPPASS drivers remain uninitialized");
		return -EIO;
	}
	return 0;
}

static enum post_result mtb_stl_dac_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	const struct device *devices[] = {
		DEVICE_DT_GET(DAC_STL_HPPASS_NODE),
		DEVICE_DT_GET(DAC_STL_DAC0_NODE),
		DEVICE_DT_GET(DAC_STL_DAC1_NODE),
	};
	const uint32_t values[] = {1365U, 2730U};
	int err;

	for (size_t i = 0; i < ARRAY_SIZE(devices); i++) {
		if (device_is_ready(devices[i])) {
			LOG_ERR("DAC POST requires uninitialized HPPASS and DAC drivers");
			return POST_RESULT_ERROR;
		}
	}
	for (size_t i = 0; i < ARRAY_SIZE(dac_stl_irqs); i++) {
		if (irq_is_enabled(dac_stl_irqs[i])) {
			LOG_ERR("DAC POST requires disabled HPPASS IRQs");
			return POST_RESULT_ERROR;
		}
	}
	if (Cy_HPPASS_AC_IsRunning() || Cy_HPPASS_AC_IsBlockReady() ||
	    Cy_HPPASS_SAR_IsBusy() ||
	    (HPPASS_DAC_CFG(HPPASS_BASE, 0U) & DAC_STL_ENABLE_MASK) != 0U ||
	    (HPPASS_DAC_CFG(HPPASS_BASE, 1U) & DAC_STL_ENABLE_MASK) != 0U) {
		LOG_ERR("DAC POST cannot take over an active HPPASS subsystem");
		return POST_RESULT_ERROR;
	}

	for (uint8_t dac = 0U; dac < 2U; dac++) {
		for (size_t point = 0; point < ARRAY_SIZE(values); point++) {
			uint8_t status = SelfTests_DAC_TrigIn(dac, values[point], values[point],
							    DAC_STL_ACCURACY);

			if (status != OK_STATUS) {
				LOG_ERR("Standalone DAC%u code %u failed", dac, values[point]);
			}
			/* The vendor call resets HPPASS but does not shut it down on exit. */
			err = mtb_stl_dac_cleanup();
			if (err != 0) {
				LOG_ERR("Standalone DAC%u code %u cleanup failed "
					"(vendor status %u)", dac, values[point], status);
				return POST_RESULT_ERROR;
			}
			if (status != OK_STATUS) {
				return POST_RESULT_FAIL;
			}
			LOG_INF("Standalone DAC%u code %u verified", dac, values[point]);
		}
	}

	for (size_t i = 0; i < ARRAY_SIZE(devices); i++) {
		err = device_init(devices[i]);
		if (err != 0) {
			LOG_ERR("HPPASS/DAC driver %s initialization failed after POST (%d)",
				devices[i]->name, err);
			return POST_RESULT_ERROR;
		}
	}
	LOG_INF("Standalone DAC POST handoff complete");
	return POST_RESULT_PASS;
}

POST_TEST_DEFINE(mtb_stl_dac, POST_CAT_DAC, POST_LEVEL_POST_KERNEL, 50, 0, mtb_stl_dac_wrapper,
		 "MTB-STL Standalone DAC Self Test");

#else

#include <zephyr/drivers/adc.h>
#include <infineon_hppass_csg.h>

#define DAC_STL_SAR_CHANNEL  13U
#define DAC_STL_ACCURACY     50
#define DAC_STL_ADC_TRIG_MSK CY_HPPASS_TRIG_0_MSK
#define DAC_STL_DAC_TRIG_MSK CY_HPPASS_TRIG_1_MSK

struct dac_stl_vector {
	uint32_t dac_val;
	int16_t adc_val;
};

static const struct dac_stl_vector dac_stl_vectors[] = {
	{0U, 0},
	{511U, 2047},
	{1023U, 4095},
};

static const struct adc_dt_spec dac_adc_spec = ADC_DT_SPEC_GET(DT_PATH(zephyr_user));

static enum post_result mtb_stl_dac_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	const struct device *csg_dev = DEVICE_DT_GET(DAC_STL_CSG_NODE);
	int16_t sample = 0;
	uint32_t dac_cfg;
	int err;

	if (!adc_is_ready_dt(&dac_adc_spec)) {
		LOG_ERR("HPPASS ADC device not ready");
		return POST_RESULT_FAIL;
	}

	if (!device_is_ready(csg_dev)) {
		LOG_ERR("HPPASS CSG device not ready");
		return POST_RESULT_FAIL;
	}

	/* Route the DAC slice output to the SAR AROUTE MUX0 (internal loopback). */
	err = mfd_infineon_hppass_csg_route_dac_to_adc(csg_dev, DAC_STL_SLICE);
	if (err) {
		LOG_ERR("HPPASS DAC->ADC route failed (%d)", err);
		return POST_RESULT_FAIL;
	}

	/* Prime the SAR: program sequence group 0 / FW trigger 0 for the muxed
	 * sampler channel.
	 */
	err = adc_channel_setup_dt(&dac_adc_spec);
	if (err) {
		LOG_ERR("HPPASS ADC channel setup failed (%d)", err);
		return POST_RESULT_FAIL;
	}

	struct adc_sequence seq = {
		.buffer = &sample,
		.buffer_size = sizeof(sample),
	};

	err = adc_sequence_init_dt(&dac_adc_spec, &seq);
	if (err) {
		LOG_ERR("HPPASS ADC sequence init failed (%d)", err);
		return POST_RESULT_FAIL;
	}

	err = adc_read_dt(&dac_adc_spec, &seq);
	if (err) {
		LOG_ERR("HPPASS ADC prime read failed (%d)", err);
		return POST_RESULT_FAIL;
	}

	/* Select FW trigger 1 (buffered mode) as the DAC slice start source so the
	 * STL's Cy_HPPASS_SetFwTrigger() starts each conversion.
	 */
	dac_cfg = HPPASS_CSG_SLICE_DAC_CFG(HPPASS_BASE, DAC_STL_SLICE);
	dac_cfg &= ~(HPPASS_CSG_SLICE_DAC_CFG_DAC_TR_START_SEL_Msk |
		     HPPASS_CSG_SLICE_DAC_CFG_DAC_MODE_Msk);
	dac_cfg |= _VAL2FLD(HPPASS_CSG_SLICE_DAC_CFG_DAC_TR_START_SEL, CY_HPPASS_DAC_START_TRIG_1);
	dac_cfg |= _VAL2FLD(HPPASS_CSG_SLICE_DAC_CFG_DAC_MODE, CY_HPPASS_DAC_MODE_BUFFERED);
	HPPASS_CSG_SLICE_DAC_CFG(HPPASS_BASE, DAC_STL_SLICE) = dac_cfg;

	for (size_t i = 0; i < ARRAY_SIZE(dac_stl_vectors); i++) {
		if (SelfTests_DAC_TrigIn(DAC_STL_SAR_CHANNEL, DAC_STL_SLICE,
					 dac_stl_vectors[i].dac_val, dac_stl_vectors[i].adc_val,
					 DAC_STL_ACCURACY, DAC_STL_ADC_TRIG_MSK,
					 DAC_STL_DAC_TRIG_MSK) != OK_STATUS) {
			LOG_ERR("DAC self-test vector %u (in=%u exp=%d) failed", (unsigned int)i,
				dac_stl_vectors[i].dac_val, dac_stl_vectors[i].adc_val);
			return POST_RESULT_FAIL;
		}
	}

	return POST_RESULT_PASS;
}

POST_TEST_DEFINE(mtb_stl_dac, POST_CAT_DAC, POST_LEVEL_APPLICATION, 50, 0, mtb_stl_dac_wrapper,
		 "MTB-STL DAC Self Test");
#endif /* CY_IP_MXS40MCPASS_VERSION */
#endif
