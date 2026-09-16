/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/devicetree.h>

#define STL_RAM_REGION DT_PHANDLE(DT_NODELABEL(ram_test), ram_region)
#define STL_RAM_START DT_REG_ADDR(STL_RAM_REGION)
#define STL_RAM_END (STL_RAM_START + DT_REG_SIZE(STL_RAM_REGION))

SECTION_DATA_PROLOGUE(mtb_stl_ram_protected, (NOLOAD),)
{
	*(.noinit)
	*(.noinit.*)
	__mtb_stl_ram_protected_end = .;
       . = MAX(ABSOLUTE(.), STL_RAM_START);
} GROUP_DATA_LINK_IN(RAMABLE_REGION, RAMABLE_REGION)

ASSERT(__mtb_stl_ram_protected_end <= STL_RAM_START,
       "MTB-STL RAM test overlaps protected boot memory; increase ram-region start")
ASSERT(__data_start >= STL_RAM_START && __data_region_end <= STL_RAM_END,
       "MTB-STL RAM region must cover all initialized application data")
ASSERT(__bss_start >= STL_RAM_START && __bss_end <= STL_RAM_END,
       "MTB-STL RAM region must cover all application BSS")
ASSERT(__ramfunc_end <= STL_RAM_START,
       "MTB-STL RAM test overlaps executable RAM")
ASSERT(z_interrupt_stacks + CONFIG_ISR_STACK_SIZE <= STL_RAM_START &&
       z_main_stack + CONFIG_MAIN_STACK_SIZE <= STL_RAM_START,
       "MTB-STL RAM test overlaps boot stacks")

#undef STL_RAM_END
#undef STL_RAM_START
#undef STL_RAM_REGION
