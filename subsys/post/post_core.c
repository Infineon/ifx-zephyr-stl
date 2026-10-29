/*
 * Copyright (c) 2026 Aerlync Labs Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief POST subsystem core implementation
 */

#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/post/post.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(post, CONFIG_POST_LOG_LEVEL);

/* Iterable section bounds */
STRUCT_SECTION_START_EXTERN(post_test);
STRUCT_SECTION_END_EXTERN(post_test);

/* Result storage */
static struct post_result_record results[CONFIG_POST_RESULT_BUFFER_SIZE];
static uint32_t result_count;

/* Failure hooks */
struct failure_hook {
	post_failure_cb cb;
	void *user_data;
};

static struct failure_hook failure_hooks[CONFIG_POST_MAX_FAILURE_HOOKS];
static uint32_t hook_count;

/* Per-test lifecycle hooks */
struct lifecycle_hook {
	uint32_t test_id;
	post_pre_test_cb pre_cb;
	post_post_test_cb post_cb;
	void *user_data;
};

static struct lifecycle_hook lifecycle_hooks[CONFIG_POST_MAX_LIFECYCLE_HOOKS];
static uint32_t lifecycle_hook_count;

/* Statistics */
static uint32_t total_passed;
static uint32_t total_failed;
static uint32_t total_skipped;

/*
 * Internal helpers
 */

/**
 * @brief Compute test ID from test pointer position
 *
 * Test IDs are computed from the test's position in the sorted array.
 * This provides sequential IDs (0, 1, 2, ...) based on linker sort order.
 */
static inline uint32_t post_compute_test_id(const struct post_test *test)
{
	return (uint32_t)(test - TYPE_SECTION_START(post_test));
}

static struct post_result_record *find_result(uint32_t test_id)
{
	for (uint32_t i = 0; i < result_count; i++) {
		if (results[i].test_id == test_id) {
			return results + i;
		}
	}

	return NULL;
}

static struct post_result_record *alloc_result(const struct post_test *test)
{
	uint32_t test_id = post_compute_test_id(test);

	/* Check if already exists */
	struct post_result_record *rec = find_result(test_id);

	if (rec != NULL) {
		return rec;
	}

	/* Allocate new slot */
	if (result_count < CONFIG_POST_RESULT_BUFFER_SIZE) {
		rec = &results[result_count++];
		rec->test_id = test_id;
		rec->result = POST_RESULT_NOT_RUN;
		return rec;
	}

	LOG_WRN("Result buffer full, cannot store result for test %u", test_id);

	return NULL;
}

static void invoke_failure_hooks(const struct post_test *test,
				 const struct post_result_record *result)
{
	for (uint32_t i = 0; i < hook_count; i++) {
		if (failure_hooks[i].cb != NULL) {
			failure_hooks[i].cb(test, result, failure_hooks[i].user_data);
		}
	}
}

static void invoke_pre_hooks(const struct post_test *test, uint32_t test_id)
{
	for (uint32_t i = 0; i < lifecycle_hook_count; i++) {
		if (lifecycle_hooks[i].test_id == test_id && lifecycle_hooks[i].pre_cb != NULL) {
			lifecycle_hooks[i].pre_cb(test, lifecycle_hooks[i].user_data);
		}
	}
}

static void invoke_post_hooks(const struct post_test *test, uint32_t test_id,
			      const struct post_result_record *rec)
{
	for (uint32_t i = 0; i < lifecycle_hook_count; i++) {
		if (lifecycle_hooks[i].test_id == test_id && lifecycle_hooks[i].post_cb != NULL) {
			lifecycle_hooks[i].post_cb(test, rec, lifecycle_hooks[i].user_data);
		}
	}
}

static enum post_result execute_test(const struct post_test *test)
{
	uint32_t test_id = post_compute_test_id(test);

	struct post_context ctx = {
		.init_level = test->init_level,
		.test_id = test_id,
		.start_time = 0,
		.user_data = NULL,
	};

	uint64_t duration = 0;
	enum post_result result;

	LOG_INF("Running test: %s (ID=%u)", test->name, test_id);

	invoke_pre_hooks(test, test_id);

	if (test->init_level >= POST_LEVEL_POST_KERNEL) {
		ctx.start_time = k_cycle_get_64();
	}

	/* Execute the test */
	result = test->test_fn(&ctx);

	if (test->init_level >= POST_LEVEL_POST_KERNEL) {
		uint64_t end_cycles = k_cycle_get_64();

		duration = k_cyc_to_us_floor64(end_cycles - ctx.start_time);
	}

	/* Store result */
	struct post_result_record fallback_rec = {
		.test_id = test_id,
	};
	struct post_result_record *rec = alloc_result(test);

	if (rec == NULL) {
		rec = &fallback_rec;
	}

	rec->result = result;
	rec->duration_us = duration;
	rec->error_code = 0;
	rec->error_data = 0;

	invoke_post_hooks(test, test_id, rec);

	/* Update statistics */
	switch (result) {
	case POST_RESULT_PASS:
		total_passed++;
		LOG_INF("  PASS (%u us)", (uint32_t)duration);
		break;
	case POST_RESULT_FAIL:
		total_failed++;
		LOG_ERR("  FAIL (%u us)", (uint32_t)duration);
		invoke_failure_hooks(test, rec);
		break;
	case POST_RESULT_SKIP:
		total_skipped++;
		LOG_WRN("  SKIP");
		break;
	case POST_RESULT_ERROR:
		total_failed++;
		LOG_ERR("  ERROR");
		invoke_failure_hooks(test, rec);
		break;
	default:
		break;
	}

	return result;
}

/**
 * @brief Run all POST tests for a given initialization level during boot
 *
 * Tests are executed in increasing priority value within the level (0 runs
 * first). Tests with equal priority run in test-name order. Test IDs may change
 * when registrations, levels, priorities, or names change.
 *
 * @param level Initialization level to run
 * @return Number of failed tests
 */
static int post_run_level(enum post_init_level level)
{
	int failures = 0;

	LOG_INF("POST: Running level %d tests", level);

	STRUCT_SECTION_FOREACH(post_test, test) {
		if (test->init_level != level) {
			continue;
		}

		enum post_result result = execute_test(test);

		if ((result == POST_RESULT_FAIL) || (result == POST_RESULT_ERROR)) {
			failures++;

			if ((test->flags & POST_FLAG_CRITICAL) &&
			    IS_ENABLED(CONFIG_POST_HALT_ON_FAILURE)) {
				LOG_ERR("Critical test failed, halting!");
				k_panic();
			}
		}
	}

	return failures;
}

/*
 * Public API
 */

enum post_result post_run_test(uint32_t test_id)
{
	uintptr_t start = (uintptr_t)TYPE_SECTION_START(post_test);
	uintptr_t end = (uintptr_t)TYPE_SECTION_END(post_test);

	uint32_t test_count = (uint32_t)((end - start) / sizeof(struct post_test));

	if (test_id >= test_count) {
		LOG_ERR("Test ID %u not found", test_id);
		return POST_RESULT_ERROR;
	}

	const struct post_test *test =
		(const struct post_test *)(start + (test_id * sizeof(struct post_test)));

	if (!IS_ENABLED(CONFIG_POST_RUNTIME_TESTS)) {
		LOG_ERR("Runtime tests are disabled");
		return POST_RESULT_SKIP;
	}

	if ((test->flags & POST_FLAG_BOOT_ONLY) != 0U) {
		LOG_ERR("Test [%u] is boot-only", test_id);
		return POST_RESULT_SKIP;
	}

	if ((test->flags & POST_FLAG_DESTRUCTIVE) != 0U) {
		LOG_ERR("Test [%u] is destructive", test_id);
		return POST_RESULT_SKIP;
	}

	if ((test->flags & POST_FLAG_RUNTIME_OK) == 0U) {
		LOG_ERR("Test [%u] is not safe for runtime execution", test_id);
		return POST_RESULT_SKIP;
	}

	return execute_test(test);
}

int post_run_category(uint32_t category)
{
	int failures = 0;

	STRUCT_SECTION_FOREACH(post_test, test) {

		if ((test->category & category) == 0U) {
			continue;
		}

		if ((test->flags & POST_FLAG_RUNTIME_OK) == 0U) {
			continue;
		}

		enum post_result result = execute_test(test);

		if ((result == POST_RESULT_FAIL) || (result == POST_RESULT_ERROR)) {
			failures++;
		}
	}

	return failures;
}

int post_get_result(uint32_t test_id, struct post_result_record *record)
{
	if (record == NULL) {
		return -EINVAL;
	}

	struct post_result_record *rec = find_result(test_id);

	if (rec == NULL) {
		return -ENOENT;
	}

	*record = *rec;
	return 0;
}

int post_get_summary(uint32_t *passed, uint32_t *failed, uint32_t *skipped)
{
	if (passed != NULL) {
		*passed = total_passed;
	}
	if (failed != NULL) {
		*failed = total_failed;
	}
	if (skipped != NULL) {
		*skipped = total_skipped;
	}

	return post_get_test_count();
}

int post_register_failure_hook(post_failure_cb cb, void *user_data)
{
	if (cb == NULL) {
		return -EINVAL;
	}

	if (hook_count >= CONFIG_POST_MAX_FAILURE_HOOKS) {
		return -ENOMEM;
	}

	failure_hooks[hook_count].cb = cb;
	failure_hooks[hook_count].user_data = user_data;
	hook_count++;

	return 0;
}

int post_register_test_hooks(uint32_t test_id, post_pre_test_cb pre_cb, post_post_test_cb post_cb,
			     void *user_data)
{
	if (pre_cb == NULL && post_cb == NULL) {
		return -EINVAL;
	}

	if (lifecycle_hook_count >= CONFIG_POST_MAX_LIFECYCLE_HOOKS) {
		return -ENOMEM;
	}

	lifecycle_hooks[lifecycle_hook_count].test_id = test_id;
	lifecycle_hooks[lifecycle_hook_count].pre_cb = pre_cb;
	lifecycle_hooks[lifecycle_hook_count].post_cb = post_cb;
	lifecycle_hooks[lifecycle_hook_count].user_data = user_data;
	lifecycle_hook_count++;

	return 0;
}

const struct post_test *post_get_test(uint32_t test_id)
{
	uintptr_t start = (uintptr_t)TYPE_SECTION_START(post_test);
	uintptr_t end = (uintptr_t)TYPE_SECTION_END(post_test);

	uint32_t count = (uintptr_t)((end - start) / sizeof(struct post_test));

	/* Direct array access - O(1) lookup */
	if (test_id >= count) {
		return NULL;
	}

	return &TYPE_SECTION_START(post_test)[test_id];
}

int post_get_test_count(void)
{
	int count = 0;

	STRUCT_SECTION_FOREACH(post_test, test) {
		ARG_UNUSED(test);
		count++;
	}

	return count;
}

/*
 * Boot-time initialization
 */

#ifdef CONFIG_POST_EARLY_TESTS
static int post_init_early(void)
{
	return post_run_level(POST_LEVEL_EARLY);
}

SYS_INIT(post_init_early, EARLY, 99);
#endif

static int post_init_pre_kernel_1(void)
{
	return post_run_level(POST_LEVEL_PRE_KERNEL_1);
}

SYS_INIT(post_init_pre_kernel_1, PRE_KERNEL_1, 99);

static int post_init_pre_kernel_2(void)
{
	return post_run_level(POST_LEVEL_PRE_KERNEL_2);
}

SYS_INIT(post_init_pre_kernel_2, PRE_KERNEL_2, 99);

static int post_init_post_kernel(void)
{
	return post_run_level(POST_LEVEL_POST_KERNEL);
}

SYS_INIT(post_init_post_kernel, POST_KERNEL, 99);

static int post_init_application(void)
{
	int result = post_run_level(POST_LEVEL_APPLICATION);

	LOG_INF("POST complete: %u passed, %u failed, %u skipped", total_passed, total_failed,
		total_skipped);

	return result;
}

SYS_INIT(post_init_application, APPLICATION, 99);
