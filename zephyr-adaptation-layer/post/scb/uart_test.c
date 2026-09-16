/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "uart_test.h"

#ifdef CONFIG_POST_MTB_STL_UART_LOOPBACK

static cy_stc_scb_uart_context_t ifx_uart_test_ctx;

static uint8_t UART_SelfTest(CySCB_Type *scb_block)
{
	uint8_t ret;

	Cy_SCB_UART_StopRingBuffer(scb_block, &ifx_uart_test_ctx);
	Cy_SCB_UART_AbortReceive(scb_block, &ifx_uart_test_ctx);
	Cy_SCB_UART_AbortTransmit(scb_block, &ifx_uart_test_ctx);

	Cy_SCB_UART_ClearRxFifo(scb_block);
	Cy_SCB_UART_ClearTxFifo(scb_block);

	ret = SelfTest_UART_SCB(scb_block);

	Cy_SysLib_DelayUs(100u);
	Cy_SCB_UART_ClearRxFifo(scb_block);
	Cy_SCB_UART_ClearTxFifo(scb_block);

	return ret;
}

static enum post_result mtb_stl_uart_loopback_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	CySCB_Type *scb_block = (CySCB_Type *)DT_REG_ADDR(UART_LP_TEST_NODE);
	uint8_t res = PASS_STILL_TESTING_STATUS;

	Cy_SysLib_DelayUs(100u);
	Cy_SCB_UART_ClearRxFifo(scb_block);
	Cy_SCB_UART_ClearTxFifo(scb_block);

	int64_t start = k_uptime_get();

	do {
		res = UART_SelfTest(scb_block);
		if (res == PASS_STILL_TESTING_STATUS &&
		    k_uptime_get() - start >= CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS) {
			LOG_ERR("UART loopback self-test timed out");
			return POST_RESULT_FAIL;
		}
	} while (res == PASS_STILL_TESTING_STATUS);

	return (res == 3) ? POST_RESULT_PASS : POST_RESULT_FAIL;
}

POST_TEST_DEFINE(mtb_stl_uart_loopback, POST_CAT_UART_LOOPBACK, POST_LEVEL_APPLICATION, 50, 0,
		 mtb_stl_uart_loopback_wrapper, "MTB-STL UART Loopback Self Test");
#endif

#ifdef CONFIG_POST_MTB_STL_COMM

#define IFX_COMM_SLAVE_ADDR       2
#define IFX_COMM_TRANSMITTED_DATA 10

static enum post_result mtb_stl_communication_wrapper(const struct post_context *ctx)
{
	ARG_UNUSED(ctx);

	uint8_t rxd[16u];
	uint8_t txd[] = "1234567890ABCDEF";
	uint8_t slave_resp_res;
	int64_t start;
	TCPWM_Type *cnt_base;
	CySCB_Type *scb_uart_master = (CySCB_Type *)DT_REG_ADDR(UART_COMM_MASTER_TEST_NODE);
	CySCB_Type *scb_uart_slave = (CySCB_Type *)DT_REG_ADDR(UART_COMM_SLAVE_TEST_NODE);
	uint32_t cnt_num = IFX_TCPWM_CNT_NUM(COUNTER_COMM_TEST_NODE);
	const uint32_t irq_num_cnt = DT_IRQN(DT_PARENT(COUNTER_COMM_TEST_NODE));
	const uint32_t irq_num_master = DT_IRQN(UART_COMM_MASTER_TEST_NODE);
	const uint32_t irq_num_slave = DT_IRQN(UART_COMM_SLAVE_TEST_NODE);

	cnt_base = (TCPWM_Type *)(DT_REG_ADDR(DT_PARENT(DT_PARENT(COUNTER_COMM_TEST_NODE))));

	/* Note: Connect p4.0 -> p2.5 and p4.1 -> p2.4 */

	IRQ_CONNECT(irq_num_cnt, COUNTER_COMM_IRQ_PRIORITY, UartMesMaster_Timeout_ISR, NULL, 0);
	irq_enable(irq_num_cnt);

	IRQ_CONNECT(irq_num_master, UART_COMM_MASTER_IRQ_PRIORITY, UartMesMaster_Msg_ISR, NULL, 0);
	irq_enable(irq_num_master);

	IRQ_CONNECT(irq_num_slave, UART_COMM_SLAVE_IRQ_PRIORITY, UartMesSlave_Msg_ISR, NULL, 0);
	irq_enable(irq_num_slave);

	UartMesMaster_Init(scb_uart_master, cnt_base, cnt_num);
	UartMesSlave_Init(scb_uart_slave, IFX_COMM_SLAVE_ADDR);

	/* Settle SCB clock/enable and RX idle line before TX, without this the
	 * slave misses the first packet when this POST test runs at early boot.
	 */
	k_busy_wait(1000);

	start = k_uptime_get();

	/* Wait if master is busy (should be idle initially) */
	while (UM_BUSY == UartMesMaster_State()) {
		if (k_uptime_get() - start >= CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS) {
			LOG_ERR("ERR: Master stuck in busy state");
			return POST_RESULT_FAIL; /* Timeout */
		}
	}

	/* Send the test packet */
	UartMesMaster_DataProc(IFX_COMM_SLAVE_ADDR, txd, IFX_COMM_TRANSMITTED_DATA, rxd,
			       sizeof(rxd));

	start = k_uptime_get();

	/* Wait for slave to receive packet */
	while (UM_PACKREADY != UartMesSlave_State()) {
		if (k_uptime_get() - start >= CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS) {
			LOG_ERR("ERR: Slave never received packet");
			return POST_RESULT_FAIL; /* Timeout */
		}
	}

	/* Slave processes and responds */
	slave_resp_res = UartMesSlave_Respond((uint8_t *)UartMesSlave_GetDataPtr(),
					      UartMesSlave_GetDataSize());

	if (slave_resp_res) {
		LOG_ERR("ERR: slave response failed");
		return POST_RESULT_FAIL;
	}

	start = k_uptime_get();

	/* Wait for master to complete transaction */
	while (UM_BUSY == UartMesMaster_State()) {
		if (k_uptime_get() - start >= CONFIG_POST_MTB_STL_TEST_TIMEOUT_MS) {
			LOG_ERR("ERR: master response timeout");
			return POST_RESULT_FAIL; /* Timeout */
		}
	}

	/* final result */
	if (UM_COMPLETE == UartMesMaster_State()) {
		return POST_RESULT_PASS;
	} else {
		return POST_RESULT_FAIL;
	}
}

POST_TEST_DEFINE(mtb_stl_communication, POST_CAT_COMM, POST_LEVEL_APPLICATION, 50, 0,
		 mtb_stl_communication_wrapper, "MTB-STL Communication Self-Test");
#endif /* CONFIG_POST_MTB_STL_COMM */
