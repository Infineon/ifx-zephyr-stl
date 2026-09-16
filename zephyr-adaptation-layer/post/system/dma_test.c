/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "dma_test.h"

#ifdef CONFIG_POST_MTB_STL_DMA

#if defined(CY_IP_M0S8CPUSSV3_DMAC)

static enum post_result mtb_stl_dmac_wrapper(const struct post_context *ctx)
{
	uint32_t channel = DT_PROP(DMA_TEST_NODE, dma_channel);

	return (SelfTest_DMAC(DMAC, channel, TRIG0_OUT_CPUSS_DMAC_TR_IN0 + channel) == 0)
		       ? POST_RESULT_PASS
		       : POST_RESULT_FAIL;
}

POST_TEST_DEFINE(mtb_stl_dmac, POST_CAT_DMA, POST_LEVEL_APPLICATION, 50, 0, mtb_stl_dmac_wrapper,
		 "MTB-STL DMAC Test");

#elif defined(CY_IP_MXDW)

static cy_stc_dma_descriptor_t ifx_dma_dw_descriptor_0;
static cy_stc_dma_descriptor_t ifx_dma_dw_descriptor_1;

static const cy_stc_dma_descriptor_config_t ifx_dma_dw_descriptor_0_config = {
	.retrigger = CY_DMA_RETRIG_IM,
	.interruptType = CY_DMA_DESCR_CHAIN,
	.triggerOutType = CY_DMA_DESCR_CHAIN,
	.channelState = CY_DMA_CHANNEL_ENABLED,
	.triggerInType = CY_DMA_DESCR_CHAIN,
	.dataSize = CY_DMA_WORD,
	.srcTransferSize = CY_DMA_TRANSFER_SIZE_WORD,
	.dstTransferSize = CY_DMA_TRANSFER_SIZE_WORD,
	.descriptorType = CY_DMA_1D_TRANSFER,
	.srcAddress = NULL,
	.dstAddress = NULL,
	.srcXincrement = 1,
	.dstXincrement = 1,
	.xCount = 16,
	.srcYincrement = 1,
	.dstYincrement = 1,
	.yCount = 1,
	.nextDescriptor = &ifx_dma_dw_descriptor_1,
};

static const cy_stc_dma_descriptor_config_t ifx_dma_dw_descriptor_1_config = {
	.retrigger = CY_DMA_RETRIG_IM,
	.interruptType = CY_DMA_DESCR_CHAIN,
	.triggerOutType = CY_DMA_DESCR_CHAIN,
	.channelState = CY_DMA_CHANNEL_ENABLED,
	.triggerInType = CY_DMA_DESCR,
	.dataSize = CY_DMA_BYTE,
	.srcTransferSize = CY_DMA_TRANSFER_SIZE_DATA,
	.dstTransferSize = CY_DMA_TRANSFER_SIZE_DATA,
	.descriptorType = CY_DMA_2D_TRANSFER,
	.srcAddress = NULL,
	.dstAddress = NULL,
	.srcXincrement = 1,
	.dstXincrement = 1,
	.xCount = 3,
	.srcYincrement = 3,
	.dstYincrement = 3,
	.yCount = 22,
	.nextDescriptor = NULL,
};

static const cy_stc_dma_channel_config_t ifx_dma_dw_channel_config = {
	.descriptor = &ifx_dma_dw_descriptor_0,
	.preemptable = DT_PROP(DMA_TEST_NODE, dma_preemptable),
	.priority = DT_PROP(DMA_TEST_NODE, dma_priority),
	.enable = false,
	.bufferable = DT_PROP(DMA_TEST_NODE, dma_bufferable),
};

static enum post_result mtb_stl_dma_dw_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);
	uint32_t channel = DT_PROP(DMA_TEST_NODE, dma_channel);

	return (SelfTest_DMA_DW(DW0, channel, &ifx_dma_dw_descriptor_0, &ifx_dma_dw_descriptor_1,
				&ifx_dma_dw_descriptor_0_config, &ifx_dma_dw_descriptor_1_config,
				&ifx_dma_dw_channel_config,
				TRIG_OUT_MUX_0_PDMA0_TR_IN0 + channel) == OK_STATUS)
		       ? POST_RESULT_PASS
		       : POST_RESULT_FAIL;
}

POST_TEST_DEFINE(mtb_stl_dma_dw, POST_CAT_DMA, POST_LEVEL_APPLICATION, 50, 0,
		 mtb_stl_dma_dw_wrapper, "MTB-STL DMA DW Test");
#else
#warning                                                                                           \
	"CONFIG_POST_MTB_STL_DMA has no effect: MTB-STL provides no DMA self-test for this SoC's DMA IP"
#endif /* CY_IP_M0S8CPUSSV3_DMAC / CY_IP_MXDW */
#endif /* CONFIG_POST_MTB_STL_DMA */
