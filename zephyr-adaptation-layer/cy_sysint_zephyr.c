/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/irq.h>

#include "cy_sysint.h"

static cy_israddress sysint_isr_table[CONFIG_NUM_IRQS];

/* Zephyr dispatcher */
static void sysint_dispatcher(const void *arg)
{
	IRQn_Type irq = (IRQn_Type)(uintptr_t)arg;

	if ((irq < CONFIG_NUM_IRQS) && sysint_isr_table[irq]) {
		sysint_isr_table[irq]();   /* Calls static vendor ISR */
	}
}

/*
 * Zephyr replacement for Infineon SysInt
 */
cy_en_sysint_status_t Cy_SysInt_Init(const cy_stc_sysint_t *config, cy_israddress isr)
{
	IRQn_Type irq;

	#if defined(CY_IP_M7CPUSS)
	irq = (IRQn_Type)(config->intrSrc & 0xFFFFU);
	#else
	irq = (IRQn_Type)(config->intrSrc);
	#endif

	if (irq >= CONFIG_NUM_IRQS) {
		return CY_SYSINT_BAD_PARAM;
	}

	/* Save vendor ISR */
	sysint_isr_table[irq] = isr;

	/* Runtime-safe IRQ connection */
	irq_connect_dynamic(irq, config->intrPriority, sysint_dispatcher,
			(const void *)(uintptr_t)irq, 0);
	irq_enable(irq);

	return CY_SYSINT_SUCCESS;
}
