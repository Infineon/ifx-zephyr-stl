/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/* Place the checksum after the Cortex-M image's final flash payload. */

SECTIONS
{
    .flash_checksum ALIGN(LOADADDR(.last_section) + SIZEOF(.last_section), 8) :
        AT(ADDR(.flash_checksum))
    {
        KEEP(*(.flash_checksum))
    } > FLASH

    _flash_used = ADDR(.flash_checksum) + SIZEOF(.flash_checksum) - __rom_region_start;

    ASSERT(SIZEOF(.flash_checksum) == 8, "MTB-STL checksum must occupy eight bytes")
    ASSERT(LOADADDR(.flash_checksum) == ADDR(.flash_checksum),
           "MTB-STL checksum requires flash execution")
    ASSERT(ADDR(.flash_checksum) + SIZEOF(.flash_checksum) <= ORIGIN(FLASH) + LENGTH(FLASH),
           "MTB-STL checksum exceeds flash")
}
