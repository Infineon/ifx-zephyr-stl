/*
 * Copyright (c) 2026 Aerlync Labs Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/linker/iterable_sections.h>

#define Z_POST_TEST_LEVEL(level) \
	KEEP(*(SORT_BY_NAME(._post_test.static.L##level##_?_*))) \
	KEEP(*(SORT_BY_NAME(._post_test.static.L##level##_??_*))) \
	KEEP(*(SORT_BY_NAME(._post_test.static.L##level##_???_*)))

SECTION_PROLOGUE(post_test_area,,)
{
	PLACE_SYMBOL_HERE(_post_test_list_start);
	Z_POST_TEST_LEVEL(0)
	Z_POST_TEST_LEVEL(1)
	Z_POST_TEST_LEVEL(2)
	Z_POST_TEST_LEVEL(3)
	Z_POST_TEST_LEVEL(4)
	PLACE_SYMBOL_HERE(_post_test_list_end);
} GROUP_ROM_LINK_IN(RAMABLE_REGION, ROMABLE_REGION)

#undef Z_POST_TEST_LEVEL
