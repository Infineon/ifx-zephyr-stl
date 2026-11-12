/*
 * Copyright (c) 2026 Aerlync Labs Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Power On Self Test (POST) subsystem API
 *
 * This subsystem provides a framework for hardware and software self-testing
 * at boot time and runtime. Tests can be registered at different initialization
 * levels and optionally executed from userspace.
 */

#ifndef ZEPHYR_INCLUDE_POST_H_
#define ZEPHYR_INCLUDE_POST_H_

#include <stdint.h>
#include <stdbool.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <zephyr/toolchain.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup post_api Power On Self Test (POST)
 * @ingroup os_services
 * @{
 */

/**
 * @brief POST test result codes
 */
enum post_result {
	/** Test passed successfully */
	POST_RESULT_PASS = 0,
	/** Test failed - fault detected */
	POST_RESULT_FAIL = 1,
	/** Test skipped (precondition not met) */
	POST_RESULT_SKIP = 2,
	/** Test error (test itself failed to execute) */
	POST_RESULT_ERROR = 3,
	/** Test has not been executed yet */
	POST_RESULT_NOT_RUN = 0xFF,
};

/**
 * @brief POST test categories
 */
enum post_category {
	/** CPU register and instruction tests */
	POST_CAT_CPU = BIT(0),
	/** RAM integrity tests */
	POST_CAT_RAM = BIT(1),
	/** Flash/ROM integrity tests */
	POST_CAT_FLASH = BIT(2),
	/** Stack tests */
	POST_CAT_STACK = BIT(3),
	/** Watchdog tests */
	POST_CAT_WATCHDOG = BIT(4),
	/** GPIO tests */
	POST_CAT_GPIO = BIT(5),
	/** Start-Up registers tests */
	POST_CAT_STARTUP_CFG_REG = BIT(6),
	/** DMA tests */
	POST_CAT_DMA = BIT(7),
	/** Interrupt tests */
	POST_CAT_INTERRUPT = BIT(8),
	/** Clock tests */
	POST_CAT_CLOCK = BIT(9),
	/** Uart Loopback */
	POST_CAT_UART_LOOPBACK = BIT(10),
	/** Counter tests */
	POST_CAT_COUNTER = BIT(11),
	/** PWM gate kill tests */
	POST_CAT_PWM_GATEKILL = BIT(12),
	/** Uart Communication tests */
	POST_CAT_COMM = BIT(13),
	/** SPI Loopback tests */
	POST_CAT_SPI = BIT(14),
	/** Analog tests */
	POST_CAT_ADC = BIT(15),
	/** PWM tests */
	POST_CAT_PWM = BIT(16),
	/** I2C tests */
	POST_CAT_I2C = BIT(17),
	/** Comparator tests */
	POST_CAT_COMPARATOR = BIT(18),
	/** DAC tests */
	POST_CAT_DAC = BIT(19),
	/** User-defined tests */
	POST_CAT_CUSTOM = BIT(20),
	/** CAN and CAN FD tests */
	POST_CAT_CAN = BIT(21),
};

/**
 * @brief POST test flags
 */
enum post_test_flags {
	/** Test should only run at boot time */
	POST_FLAG_BOOT_ONLY = BIT(0),
	/** Test is safe to run at runtime */
	POST_FLAG_RUNTIME_OK = BIT(1),
	/** Test may affect system state (destructive) */
	POST_FLAG_DESTRUCTIVE = BIT(2),
	/** Test can be called from userspace */
	POST_FLAG_USERSPACE_OK = BIT(3),
	/** Failure of this test should halt boot */
	POST_FLAG_CRITICAL = BIT(4),
	/** Test is from a vendor library */
	POST_FLAG_VENDOR = BIT(5),
};

/**
 * @brief POST initialization levels (matches Zephyr init levels)
 */
enum post_init_level {
	POST_LEVEL_EARLY = 0,
	POST_LEVEL_PRE_KERNEL_1 = 1,
	POST_LEVEL_PRE_KERNEL_2 = 2,
	POST_LEVEL_POST_KERNEL = 3,
	POST_LEVEL_APPLICATION = 4,
};

/* Forward declaration */
struct post_test;

/**
 * @brief POST test execution context
 *
 * Provides information to the test function about its execution environment.
 */
struct post_context {
	/** Current initialization level */
	uint32_t init_level;
	/** Unique test identifier */
	uint32_t test_id;
	/** Test start timestamp (cycles) */
	uint64_t start_time;
	/** Optional user data */
	void *user_data;
};

/**
 * @brief POST test function signature
 *
 * @param ctx Execution context
 * @return Test result
 */
typedef enum post_result (*post_test_fn)(const struct post_context *ctx);

/**
 * @brief POST test descriptor
 *
 * Describes a single POST test including metadata and the test function.
 */
struct post_test {
	/** Human-readable test name */
	const char *name;
	/** Detailed description */
	const char *description;
	/** Test category (POST_CAT_*) */
	uint32_t category;
	/** Earliest init level this test can run */
	uint8_t init_level;
	/** Execution priority within level (0 = highest) */
	uint8_t priority;
	/** Test flags (POST_FLAG_*) */
	uint16_t flags;
	/** Test function */
	post_test_fn test_fn;
};

/**
 * @brief POST test result record
 *
 * Stores the result of a test execution.
 */
struct post_result_record {
	/** Test ID */
	uint32_t test_id;
	/** Test result */
	enum post_result result;
	/** Execution time in microseconds */
	uint64_t duration_us;
	/** Detailed error code (test-specific) */
	uint32_t error_code;
	/** Additional error context data */
	uint32_t error_data;
};

/**
 * @brief POST failure callback signature
 *
 * Called when a test fails or reports an error, even if the result buffer is full.
 * The result record is non-NULL and valid only for the duration of the callback.
 * Copy the record if it is needed after the callback returns.
 *
 * @param test      Descriptor of the test that ran
 * @param result    Result record
 * @param user_data User data supplied at registration
 */
typedef void (*post_failure_cb)(const struct post_test *test,
				const struct post_result_record *result, void *user_data);

/**
 * @brief POST pre-test callback signature
 *
 * Called immediately before the test function executes.
 *
 * @param test      Descriptor of the test about to run
 * @param user_data User data supplied at registration
 */
typedef void (*post_pre_test_cb)(const struct post_test *test, void *user_data);

/**
 * @brief POST post-test callback signature
 *
 * Called after the test completes, even if the result buffer is full.
 * The result record is non-NULL and valid only for the duration of the callback.
 * Copy the record if it is needed after the callback returns.
 *
 * @param test      Descriptor of the test that ran
 * @param result    Result record (result, duration_us, error_code)
 * @param user_data User data supplied at registration
 */
typedef void (*post_post_test_cb)(const struct post_test *test,
				  const struct post_result_record *result, void *user_data);

/** @cond INTERNAL_HIDDEN */

/* Internal macro to generate test entry name */
#define Z_POST_TEST_NAME(name) _CONCAT(__post_test_, name)

#define Z_POST_LEVEL_POST_LEVEL_EARLY        0
#define Z_POST_LEVEL_POST_LEVEL_PRE_KERNEL_1 1
#define Z_POST_LEVEL_POST_LEVEL_PRE_KERNEL_2 2
#define Z_POST_LEVEL_POST_LEVEL_POST_KERNEL  3
#define Z_POST_LEVEL_POST_LEVEL_APPLICATION  4

#define Z_POST_TEST_SORT_KEY(level, prio, name)                                                    \
	CONCAT(L, _CONCAT(Z_POST_LEVEL_, level), _, prio, _, name)

/** @endcond */

/**
 * @brief Define a POST test
 *
 * Registers a test function to be executed at the specified initialization
 * level. Tests are automatically collected into an iterable section.
 * Test IDs are automatically assigned sequentially at link time (0, 1, 2, ...)
 * based on linker ordering by level, priority, and test name.
 *
 * @param _name    Unique C identifier for the test
 * @param _cat     Test category (POST_CAT_*)
 * @param _level   Earliest init level (a POST_LEVEL_* token)
 * @param _prio    Priority within level (0-255, lower = earlier). Must expand
 *                to a decimal integer literal without a suffix or leading zeros.
 * @param _flags   Test flags (POST_FLAG_*)
 * @param _fn      Test function (post_test_fn)
 * @param _desc    Human-readable description string
 */
#define POST_TEST_DEFINE(_name, _cat, _level, _prio, _flags, _fn, _desc)                           \
	BUILD_ASSERT(UTIL_INC(_prio) >= 1 && UTIL_INC(_prio) <= 256,                               \
		     "POST priority must be a decimal integer literal from 0 to 255");             \
	BUILD_ASSERT(_CONCAT(Z_POST_LEVEL_, _level) == (_level), "Invalid POST level");            \
	static const TYPE_SECTION_ITERABLE(struct post_test, Z_POST_TEST_NAME(_name), post_test,   \
					   Z_POST_TEST_SORT_KEY(_level, _prio, _name)) = {         \
		.name = STRINGIFY(_name), .description = _desc, .category = _cat,                  \
				  .init_level = _level, .priority = _prio, .flags = _flags,        \
				  .test_fn = _fn,                                                  \
		}

/**
 * @brief Define a CPU test (convenience macro)
 */
#define POST_CPU_TEST(_name, _level, _fn)                                                          \
	POST_TEST_DEFINE(_name, POST_CAT_CPU, _level, 0,                                           \
			 POST_FLAG_RUNTIME_OK | POST_FLAG_CRITICAL, _fn,                           \
			 "CPU test: " STRINGIFY(_name))

/**
 * @brief Define a RAM test (convenience macro)
 *
 * RAM tests are typically destructive and boot-only.
 */
#define POST_RAM_TEST(_name, _level, _fn)                                                          \
	POST_TEST_DEFINE(_name, POST_CAT_RAM, _level, 10,                                          \
			 POST_FLAG_BOOT_ONLY | POST_FLAG_DESTRUCTIVE | POST_FLAG_CRITICAL, _fn,    \
			 "RAM test: " STRINGIFY(_name))

/**
 * @brief Define a Stack test (convenience macro)
 */
#define POST_STACK_TEST(_name, _level, _fn)                                                        \
	POST_TEST_DEFINE(_name, POST_CAT_STACK, _level, 20,                                        \
			 POST_FLAG_RUNTIME_OK | POST_FLAG_USERSPACE_OK, _fn,                       \
			 "Stack test: " STRINGIFY(_name))

/**
 * @brief Define a Flash test (convenience macro)
 */
#define POST_FLASH_TEST(_name, _level, _fn)                                                        \
	POST_TEST_DEFINE(_name, POST_CAT_FLASH, _level, 30,                                        \
			 POST_FLAG_RUNTIME_OK | POST_FLAG_USERSPACE_OK, _fn,                       \
			 "Flash test: " STRINGIFY(_name))

/*
 * Kernel API
 */

/**
 * @brief Run a specific test by ID
 *
 * @param test_id Test ID to execute
 * @return Test result
 */
enum post_result post_run_test(uint32_t test_id);

/**
 * @brief Run all tests in a category
 *
 * @param category Test category bitmask (POST_CAT_*)
 * @return Number of failed tests
 */
int post_run_category(uint32_t category);

/**
 * @brief Get test result record
 *
 * @param test_id Test ID to query
 * @param record Pointer to result record to fill
 * @return 0 on success, -ENOENT if not found, -EINVAL if record is NULL
 */
int post_get_result(uint32_t test_id, struct post_result_record *record);

/**
 * @brief Get summary of all POST results
 *
 * @param passed Pointer to store pass count (can be NULL)
 * @param failed Pointer to store fail count (can be NULL)
 * @param skipped Pointer to store skip count (can be NULL)
 * @return Total number of tests
 */
int post_get_summary(uint32_t *passed, uint32_t *failed, uint32_t *skipped);

/**
 * @brief Register a failure callback
 *
 * The callback is invoked whenever a test fails.
 *
 * @param cb Callback function
 * @param user_data User data passed to callback
 * @return 0 on success, negative errno on error
 */
int post_register_failure_hook(post_failure_cb cb, void *user_data);

/**
 * @brief Register pre/post lifecycle hooks for a specific test
 *
 * Registers callbacks that are invoked immediately before and after the
 * specified test executes. Either callback may be NULL if not needed.
 * Multiple registrations for the same test_id are allowed up to
 * CONFIG_POST_MAX_LIFECYCLE_HOOKS total.
 *
 * @param test_id   ID of the test to hook (sequential index in linker section)
 * @param pre_cb    Called before the test runs (may be NULL)
 * @param post_cb   Called after the test runs with its result (may be NULL)
 * @param user_data Passed through to both callbacks
 * @return 0 on success, -EINVAL if both callbacks are NULL, -ENOMEM if table is full
 */
int post_register_test_hooks(uint32_t test_id, post_pre_test_cb pre_cb, post_post_test_cb post_cb,
			     void *user_data);

/**
 * @brief Get test descriptor by ID
 *
 * @param test_id Test ID to find
 * @return Pointer to test descriptor, or NULL if not found
 */
const struct post_test *post_get_test(uint32_t test_id);

/**
 * @brief Get total number of registered tests
 *
 * @return Number of tests
 */
int post_get_test_count(void);

#ifdef CONFIG_USERSPACE
/*
 * Userspace API (syscalls)
 */

/**
 * @brief Run a test from userspace
 *
 * Only tests with POST_FLAG_USERSPACE_OK can be executed.
 *
 * @param test_id Test ID to execute
 * @return Test result, or negative errno on error
 */
__syscall int post_run_test_user(uint32_t test_id);

/**
 * @brief Get test result from userspace
 *
 * @param test_id Test ID to query
 * @param result Pointer to store result
 * @return 0 on success, negative errno on error
 */
__syscall int post_get_result_user(uint32_t test_id, enum post_result *result);

/**
 * @brief Get POST summary from userspace
 *
 * @param passed Pointer to store pass count
 * @param failed Pointer to store fail count
 * @param skipped Pointer to store skip count
 * @return Total number of tests, or negative errno on error
 */
__syscall int post_get_summary_user(uint32_t *passed, uint32_t *failed, uint32_t *skipped);

#include <zephyr/syscalls/post.h>
#endif /* CONFIG_USERSPACE */

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* ZEPHYR_INCLUDE_POST_H_ */
