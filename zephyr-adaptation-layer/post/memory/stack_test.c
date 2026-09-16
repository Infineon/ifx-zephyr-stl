/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "stack_test.h"

#ifdef CONFIG_POST_MTB_STL_STACK
#define PATTERN_BLOCK_SIZE 8U

static uint16_t *stack_pattern_top;
static uint16_t stack_pattern_size;
#endif

#ifdef CONFIG_POST_MTB_STL_STACK_MARCH

static uint8_t stack_test_backup[2U * K_THREAD_STACK_SIZEOF(z_main_stack)] __aligned(8);

BUILD_ASSERT(K_THREAD_STACK_SIZEOF(z_main_stack) > 0,
	     "MTB-STL stack March requires a nonempty main stack");
BUILD_ASSERT(!IS_ENABLED(CONFIG_DCACHE), "MTB-STL stack March requires uncached SRAM access");
BUILD_ASSERT(!IS_ENABLED(CONFIG_STACK_SENTINEL),
	     "MTB-STL stack March overwrites unused stack memory, including stack sentinels");

static enum post_result mtb_stl_stack_march_wrapper(const struct post_context *ctx)
{
	uintptr_t stack_start = (uintptr_t)K_THREAD_STACK_BUFFER(z_main_stack);
	uintptr_t stack_end = stack_start + K_THREAD_STACK_SIZEOF(z_main_stack);
	uintptr_t irq_stack_start = (uintptr_t)K_KERNEL_STACK_BUFFER(z_interrupt_stacks[0]);
	uintptr_t irq_stack_end = irq_stack_start + K_KERNEL_STACK_SIZEOF(z_interrupt_stacks[0]);
	uintptr_t backup_start = (uintptr_t)stack_test_backup;
	uintptr_t backup_end = backup_start + sizeof(stack_test_backup);
	uint32_t primask;
#if defined(CONFIG_CPU_CORTEX_M_HAS_SPLIM)
	uint32_t psplim;
#endif
	uintptr_t psp;
	uintptr_t msp;
	uint8_t result;

	ARG_UNUSED(ctx);

#ifdef CONFIG_POST_MTB_STL_STACK
	if (stack_pattern_top == NULL) {
		return POST_RESULT_ERROR;
	}
	stack_start = (uintptr_t)stack_pattern_top - stack_pattern_size + PATTERN_BLOCK_SIZE;
	stack_end = (uintptr_t)stack_pattern_top - PATTERN_BLOCK_SIZE;
#endif

	primask = __get_PRIMASK();
	__disable_irq();
	psp = __get_PSP();
	msp = __get_MSP();
	if (__get_IPSR() != 0U || (__get_CONTROL() & CONTROL_SPSEL_Msk) == 0U ||
	    psp <= stack_start || psp > stack_end || msp <= irq_stack_start ||
	    msp > irq_stack_end || (stack_start < irq_stack_end && irq_stack_start < stack_end) ||
	    (backup_start < stack_end && stack_start < backup_end) ||
	    (backup_start < irq_stack_end && irq_stack_start < backup_end) ||
	    !IS_ALIGNED(stack_end, 8) || !IS_ALIGNED(backup_end, 8)) {
		__set_PRIMASK(primask);
		LOG_ERR("Stack March needs the active main stack and separate alternate storage");
		return POST_RESULT_ERROR;
	}

#if defined(CONFIG_CPU_CORTEX_M_HAS_SPLIM)
	psplim = __get_PSPLIM();
	__set_PSPLIM(0U);
#endif
	result = SelfTest_SRAM_Stack((uint8_t *)stack_end, stack_end - stack_start,
				     (uint8_t *)backup_end);
#if defined(CONFIG_CPU_CORTEX_M_HAS_SPLIM)
	__set_PSPLIM(psplim);
#endif
	__set_PRIMASK(primask);

	return (result == 0) ? POST_RESULT_PASS : POST_RESULT_FAIL;
}

POST_TEST_DEFINE(mtb_stl_stack_march, POST_CAT_RAM, POST_LEVEL_POST_KERNEL, 50,
		 POST_FLAG_BOOT_ONLY | POST_FLAG_DESTRUCTIVE | POST_FLAG_VENDOR,
		 mtb_stl_stack_march_wrapper, "MTB-STL Stack March Test");
#endif

#ifdef CONFIG_POST_MTB_STL_STACK

BUILD_ASSERT(K_THREAD_STACK_SIZEOF(z_main_stack) <= UINT16_MAX,
	     "MTB-STL stack pattern range must fit the vendor 16-bit size");

FUNC_NORETURN void __real_arch_switch_to_main_thread(struct k_thread *main_thread, char *stack_ptr,
						     k_thread_entry_t entry);
FUNC_NORETURN void __wrap_arch_switch_to_main_thread(struct k_thread *main_thread, char *stack_ptr,
						     k_thread_entry_t entry);

FUNC_NORETURN void __wrap_arch_switch_to_main_thread(struct k_thread *main_thread, char *stack_ptr,
						     k_thread_entry_t entry)
{
	uintptr_t stack_start = main_thread->stack_info.start;
	uintptr_t stack_end = (uintptr_t)stack_ptr;
	uintptr_t buffer_start = (uintptr_t)K_THREAD_STACK_BUFFER(z_main_stack);
	uintptr_t buffer_end = buffer_start + K_THREAD_STACK_SIZEOF(z_main_stack);

#ifdef CONFIG_MPU_STACK_GUARD
	stack_start =
		MAX(stack_start,
		    buffer_start + MAX(MPU_GUARD_ALIGN_AND_SIZE, MPU_GUARD_ALIGN_AND_SIZE_FLOAT) -
			    MPU_GUARD_ALIGN_AND_SIZE);
#endif

	if (stack_pattern_top != NULL || stack_start < buffer_start || stack_end > buffer_end ||
	    stack_end <= stack_start || stack_end - stack_start <= 2U * PATTERN_BLOCK_SIZE ||
	    !IS_ALIGNED(stack_start, PATTERN_BLOCK_SIZE) ||
	    !IS_ALIGNED(stack_end, PATTERN_BLOCK_SIZE)) {
		k_panic();
	}

	stack_pattern_size = stack_end - stack_start;
	stack_pattern_top = (uint16_t *)stack_end;
	main_thread->stack_info.delta += PATTERN_BLOCK_SIZE;
	SelfTests_Init_Stack_Range(stack_pattern_top, stack_pattern_size, PATTERN_BLOCK_SIZE);
	__real_arch_switch_to_main_thread(main_thread, stack_ptr - PATTERN_BLOCK_SIZE, entry);
}

static enum post_result mtb_stl_stack_wrapper(const struct post_context *ctx)
{
	uint8_t res;

	ARG_UNUSED(ctx);

	if (stack_pattern_top == NULL) {
		return POST_RESULT_ERROR;
	}

	res = SelfTests_Stack_Check_Range(stack_pattern_top, stack_pattern_size);

	if ((ERROR_STACK_OVERFLOW & res)) {
		LOG_ERR("Stack Overflow ERR");
		return POST_RESULT_FAIL;
	} else if ((ERROR_STACK_UNDERFLOW & res)) {
		LOG_ERR("Stack Underflow ERR");
		return POST_RESULT_FAIL;
	} else {
		return (res == 0) ? POST_RESULT_PASS : POST_RESULT_FAIL;
	}
}

POST_TEST_DEFINE(mtb_stl_stack, POST_CAT_STACK, POST_LEVEL_POST_KERNEL, 50,
		 POST_FLAG_RUNTIME_OK | POST_FLAG_VENDOR, mtb_stl_stack_wrapper,
		 "MTB-STL Stack Overflow Test");
#endif
