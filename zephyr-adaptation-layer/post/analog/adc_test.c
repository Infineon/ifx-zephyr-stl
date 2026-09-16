/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "adc_test.h"

#ifdef CONFIG_POST_MTB_STL_ANALOG

#include <zephyr/drivers/adc.h>

#if defined(CY_IP_MXS40MCPASS)

#define ADC_STL_GROUP      0U
#define ADC_STL_TRIG_MSK   CY_HPPASS_TRIG_0_MSK
#define ADC_STL_FULL_SCALE 4095

#ifdef CONFIG_POST_ADC_REF_VOLTAGE2
#define ADC_STL_EXPECTED ((ADC_STL_FULL_SCALE * 2) / 3)
#else
#define ADC_STL_EXPECTED (ADC_STL_FULL_SCALE / 3)
#endif
#define ADC_STL_ACCURACY CONFIG_POST_MTB_STL_HPPASS_ADC_ACCURACY

static const struct adc_dt_spec adc_stl_spec = ADC_DT_SPEC_GET(DT_PATH(zephyr_user));

#if CY_IP_MXS40MCPASS_VERSION == 1U

#include <infineon_hppass_csg.h>

BUILD_ASSERT(ADC_STL_DAC_SLICE >= 0 &&
		     ADC_STL_DAC_SLICE < DT_PROP(ADC_STL_CSG_NODE, infineon_num_slices),
	     "ADC stimulus DAC slice is outside the selected CSG node's range");

static enum post_result mtb_stl_adc_internal_check(void)
{
	const struct device *csg_dev = DEVICE_DT_GET(ADC_STL_CSG_NODE);
	const uint16_t dac_values[] = {1023U / 3U, (1023U * 2U) / 3U};
	const int32_t adc_values[] = {ADC_STL_FULL_SCALE / 3, (ADC_STL_FULL_SCALE * 2) / 3};
	enum post_result result = POST_RESULT_FAIL;
	uint32_t dac_cfg;
	int err;

	if (!device_is_ready(csg_dev)) {
		LOG_ERR("HPPASS CSG device not ready");
		return POST_RESULT_FAIL;
	}

	err = mfd_infineon_hppass_csg_route_dac_to_adc(csg_dev, ADC_STL_DAC_SLICE);
	if (err != 0) {
		LOG_ERR("ADC stimulus route failed (%d)", err);
		return POST_RESULT_FAIL;
	}

	Cy_HPPASS_DAC_Stop(ADC_STL_DAC_SLICE);
	dac_cfg =
		_VAL2FLD(HPPASS_CSG_SLICE_DAC_CFG_DAC_TR_START_SEL, CY_HPPASS_DAC_START_TRIG_1) |
		_VAL2FLD(HPPASS_CSG_SLICE_DAC_CFG_DAC_TR_UPDATE_SEL, CY_HPPASS_DAC_UPDATE_TRIG_1) |
		_VAL2FLD(HPPASS_CSG_SLICE_DAC_CFG_DAC_MODE, CY_HPPASS_DAC_MODE_BUFFERED);
	HPPASS_CSG_SLICE_DAC_CFG(HPPASS_BASE, ADC_STL_DAC_SLICE) = dac_cfg;

	for (size_t point = 0; point < ARRAY_SIZE(dac_values); point++) {
		Cy_HPPASS_DAC_SetValue(ADC_STL_DAC_SLICE, dac_values[point]);
		Cy_HPPASS_DAC_Start(ADC_STL_DAC_SLICE, CY_HPPASS_DAC_HW);
		if (Cy_HPPASS_SetFwTrigger(CY_HPPASS_TRIG_1_MSK) != CY_HPPASS_SUCCESS) {
			LOG_ERR("ADC stimulus trigger failed");
			goto out;
		}

		int64_t start = k_uptime_get();

		k_busy_wait(1U);
		while ((HPPASS_CSG_SLICE_DAC_STATUS(HPPASS_BASE, ADC_STL_DAC_SLICE) &
			HPPASS_CSG_SLICE_DAC_STATUS_DAC_VAL_Msk) != dac_values[point]) {
			if (k_uptime_get() - start >= CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS) {
				uint32_t dac_value =
					HPPASS_CSG_SLICE_DAC_STATUS(HPPASS_BASE, ADC_STL_DAC_SLICE);

				dac_value &= HPPASS_CSG_SLICE_DAC_STATUS_DAC_VAL_Msk;

				LOG_ERR("ADC DAC update timeout: point=%u value=%u expected=%u",
					(unsigned int)point, (unsigned int)dac_value,
					dac_values[point]);
				goto out;
			}
			k_busy_wait(1U);
		}

		Cy_HPPASS_DAC_Stop(ADC_STL_DAC_SLICE);
		start = k_uptime_get();
		while (Cy_HPPASS_DAC_IsBusy(ADC_STL_DAC_SLICE)) {
			if (k_uptime_get() - start >= CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS) {
				LOG_ERR("ADC stimulus did not stop before timeout");
				goto out;
			}
			k_busy_wait(1U);
		}
		Cy_HPPASS_SAR_Result_ClearStatus(BIT(adc_stl_spec.channel_id));

		if (SelfTests_ADC_TrigIn(ADC_STL_GROUP, adc_stl_spec.channel_id, adc_values[point],
					 ADC_STL_ACCURACY, ADC_STL_TRIG_MSK) != OK_STATUS) {
			LOG_ERR("ADC self-test point %u (expected=%d) failed", (unsigned int)point,
				adc_values[point]);
			goto out;
		}
	}
	result = POST_RESULT_PASS;

out:
	Cy_HPPASS_DAC_Stop(ADC_STL_DAC_SLICE);
	err = mfd_infineon_hppass_csg_route_dac_to_adc(csg_dev, -1);
	if (err != 0) {
		LOG_ERR("ADC stimulus disconnect failed (%d)", err);
		result = POST_RESULT_FAIL;
	}
	return result;
}

#endif

static enum post_result mtb_stl_analog_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	int16_t sample = 0;
	int err;

	if (!adc_is_ready_dt(&adc_stl_spec)) {
		LOG_ERR("HPPASS ADC device not ready");
		return POST_RESULT_FAIL;
	}

#if CY_IP_MXS40MCPASS_VERSION == 1U
	if (adc_stl_spec.channel_id != 13U || adc_stl_spec.resolution != 12U ||
	    adc_stl_spec.channel_cfg.reference != ADC_REF_INTERNAL ||
	    adc_stl_spec.channel_cfg.gain != ADC_GAIN_1 || adc_stl_spec.channel_cfg.differential) {
		LOG_ERR("Internal ADC test needs 12-bit channel 13, internal reference, gain 1");
		return POST_RESULT_FAIL;
	}
#endif

	err = adc_channel_setup_dt(&adc_stl_spec);
	if (err) {
		LOG_ERR("HPPASS ADC channel setup failed (%d)", err);
		return POST_RESULT_FAIL;
	}

	struct adc_sequence seq = {
		.buffer = &sample,
		.buffer_size = sizeof(sample),
	};

	err = adc_sequence_init_dt(&adc_stl_spec, &seq);
	if (err) {
		LOG_ERR("HPPASS ADC sequence init failed (%d)", err);
		return POST_RESULT_FAIL;
	}

	err = adc_read_dt(&adc_stl_spec, &seq);
	if (err) {
		LOG_ERR("HPPASS ADC prime read failed (%d)", err);
		return POST_RESULT_FAIL;
	}

#if CY_IP_MXS40MCPASS_VERSION == 1U
	return mtb_stl_adc_internal_check();
#else
	if (SelfTests_ADC_TrigIn(ADC_STL_GROUP, adc_stl_spec.channel_id, ADC_STL_EXPECTED,
				 ADC_STL_ACCURACY, ADC_STL_TRIG_MSK) != OK_STATUS) {
		return POST_RESULT_FAIL;
	}

	return POST_RESULT_PASS;
#endif
}

#else

#include <zephyr/drivers/adc/infineon_sar.h>

const cy_stc_sar_channel_config_t ifx_dut_sar_adc_ch_cfg = {
	.addr = DT_PROP(ADC_CHAN0_NODE, zephyr_input_positive),
	.differential = DT_PROP(ADC_CHAN0_NODE, zephyr_differential),
	.resolution = CY_SAR_MAX_RES,
	.avgEn = false,
	.sampleTimeSel = DT_PROP(ANALOG_TEST_NODE, adc_sample_time_sel_ch),
	.rangeIntrEn = false,
	.satIntrEn = false,
};

const cy_stc_sar_config_t ifx_dut_sar_adc_cfg = {
	.vrefSel = DT_PROP(ANALOG_TEST_NODE, adc_vref_sel),
	.vrefBypCapEn = true,
	.negSel = DT_PROP(ANALOG_TEST_NODE, adc_neg_sel),
	.negVref = DT_PROP(ANALOG_TEST_NODE, adc_neg_vref),
	.boostPump = false,
	.power = DT_PROP(ANALOG_TEST_NODE, adc_power),
	.sarMuxDsEn = false,
	.switchDisable = false,
	.subResolution = DT_PROP(ANALOG_TEST_NODE, adc_sub_resolution),
	.leftAlign = false,
	.singleEndedSigned = false,
	.differentialSigned = false,
	.avgCnt = DT_PROP(ANALOG_TEST_NODE, adc_avg_cnt),
	.avgShift = DT_PROP(ANALOG_TEST_NODE, adc_avg_shift),
	.trigMode = DT_PROP(ANALOG_TEST_NODE, adc_trig_mode),
	.eosEn = DT_PROP(ANALOG_TEST_NODE, adc_eos_en),
	.sampleTime0 = DT_PROP(ANALOG_TEST_NODE, adc_sample_time0),
	.sampleTime1 = DT_PROP(ANALOG_TEST_NODE, adc_sample_time1),
	.sampleTime2 = DT_PROP(ANALOG_TEST_NODE, adc_sample_time2),
	.sampleTime3 = DT_PROP(ANALOG_TEST_NODE, adc_sample_time3),
	.rangeThresLow = 0UL,
	.rangeThresHigh = 0UL,
	.rangeCond = DT_PROP(ANALOG_TEST_NODE, adc_range_cond),
	.chanEn = DT_PROP(ANALOG_TEST_NODE, adc_chan_en),
	.channelConfig = {&ifx_dut_sar_adc_ch_cfg, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
			  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL},
	.routingConfig = NULL,
	.vrefMvValue = DT_PROP(ADC_TEST_NODE, vref_mv),
};

static enum post_result mtb_stl_analog_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	SAR_Type *base = (SAR_Type *)DT_REG_ADDR(ADC_TEST_NODE);
	cy_en_sar_status_t sar_res;
	enum post_result result = POST_RESULT_ERROR;

#ifdef CONFIG_ADC
	const struct device *adc_dev = DEVICE_DT_GET(ADC_TEST_NODE);
	int err;

	err = ifx_sar_set_stl_bypass(adc_dev, true);
	if (err != 0) {
		LOG_ERR("SAR ADC STL takeover failed (%d)", err);
		return POST_RESULT_ERROR;
	}
#endif /* CONFIG_ADC */

	base->MUX_SWITCH0 = DT_PROP(ANALOG_TEST_NODE, adc_sar_mux_switch_msk);
	base->MUX_SWITCH_HW_CTRL = DT_PROP(ANALOG_TEST_NODE, adc_sar_mux_switch_hw_ctrl_msk);
	base->CTRL |= SAR_CTRL_ENABLED_Msk;

	SAR_MUX_SWITCH0(base) = CY_SAR_MUX_FW_VSSA_VMINUS;
	SAR_MUX_SWITCH_HW_CTRL(base) |= CY_SAR_MUX_HW_CTRL_VSSA;

	sar_res = Cy_SAR_Init(base, &ifx_dut_sar_adc_cfg);
	if (sar_res != CY_SAR_SUCCESS) {
		LOG_ERR("SAR ADC initialization failed (%d)", sar_res);
		goto out;
	}

	Cy_SAR_Enable(base);

#ifdef CONFIG_POST_ADC_REF_VOLTAGE2
	result = (SelfTests_ADC(base, 0, ANALOG_ADC_SAR_RESULT2, ANALOG_ADC_ACURACCY, 0, 1) == 0)
			 ? POST_RESULT_PASS
			 : POST_RESULT_FAIL;
#else
	result = (SelfTests_ADC(base, 0, ANALOG_ADC_SAR_RESULT1, ANALOG_ADC_ACURACCY, 0, 1) == 0)
			 ? POST_RESULT_PASS
			 : POST_RESULT_FAIL;
#endif

out:
	if (result == POST_RESULT_ERROR) {
		Cy_SAR_SetConvertMode(base, CY_SAR_TRIGGER_MODE_FW_ONLY);
		Cy_SAR_StopConvert(base);

		int64_t start = k_uptime_get();

		while (Cy_SAR_GetBusyStatus(base)) {
			if (k_uptime_get() - start >= CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS) {
				LOG_ERR("SAR ADC shutdown timed out; runtime recovery required");
				return result;
			}
			k_busy_wait(1U);
		}
		base->CTRL &= ~SAR_CTRL_ENABLED_Msk;
		return result;
	}

	return result;
}

#endif /* CY_IP_MXS40MCPASS */

POST_TEST_DEFINE(mtb_stl_analog, POST_CAT_ADC, POST_LEVEL_APPLICATION, 50, 0,
		 mtb_stl_analog_wrapper, "MTB-STL Analog Self Test");
#endif
