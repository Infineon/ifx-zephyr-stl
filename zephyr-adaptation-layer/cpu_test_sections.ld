/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Linker script for MTB-STL CPU PC tests
 */

#include <zephyr/devicetree.h>

#define STL_PC_NODE DT_NODELABEL(cpu_pc_test)

#if !DT_NODE_HAS_STATUS_OKAY(STL_PC_NODE) || \
    !DT_NODE_HAS_PROP(STL_PC_NODE, pc5555_address) || \
    !DT_NODE_HAS_PROP(STL_PC_NODE, pcaaaa_address)
#error "MTB-STL PC test requires cpu_pc_test with pc5555-address and pcaaaa-address"
#endif

#define STL_PC5555_ADDR DT_PROP(STL_PC_NODE, pc5555_address)
#define STL_PCAAAA_ADDR DT_PROP(STL_PC_NODE, pcaaaa_address)

ASSERT((STL_PC5555_ADDR & 3) == 0 && (STL_PCAAAA_ADDR & 3) == 0,
    "MTB-STL PC helper addresses must be 4-byte aligned");
ASSERT(ABSOLUTE(STL_PC5555_ADDR) >= ORIGIN(ROMABLE_REGION) &&
    ABSOLUTE(STL_PCAAAA_ADDR) < ORIGIN(ROMABLE_REGION) + LENGTH(ROMABLE_REGION),
    "MTB-STL PC helpers must be inside the executable flash image");
ASSERT(STL_PC5555_ADDR < STL_PCAAAA_ADDR,
    "MTB-STL PC5555 must precede PCAAAA");
ASSERT(ABSOLUTE(.) <= ABSOLUTE(STL_PC5555_ADDR),
    "MTB-STL PC5555 overlaps ROM startup data");

. = ABSOLUTE(STL_PC5555_ADDR);
__mtb_stl_pc5555_start = .;
KEEP(*(PC5555 .PC5555))
__mtb_stl_pc5555_end = .;

ASSERT(__mtb_stl_pc5555_end > __mtb_stl_pc5555_start,
    "MTB-STL PC5555 helper is missing");
ASSERT(ABSOLUTE(.) <= ABSOLUTE(STL_PCAAAA_ADDR),
    "MTB-STL PC helpers overlap");

. = ABSOLUTE(STL_PCAAAA_ADDR);
__mtb_stl_pcaaaa_start = .;
KEEP(*(PCAAAA .PCAAAA))
__mtb_stl_pcaaaa_end = .;

ASSERT(__mtb_stl_pcaaaa_end > __mtb_stl_pcaaaa_start,
    "MTB-STL PCAAAA helper is missing");
ASSERT(__mtb_stl_pcaaaa_end <= ORIGIN(ROMABLE_REGION) + LENGTH(ROMABLE_REGION),
    "MTB-STL PCAAAA exceeds the executable flash image");

#undef STL_PCAAAA_ADDR
#undef STL_PC5555_ADDR
#undef STL_PC_NODE
