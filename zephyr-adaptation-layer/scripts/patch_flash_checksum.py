# SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
# SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
#
# SPDX-License-Identifier: Apache-2.0

import argparse
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from elftools.elf.elffile import ELFFile


def fletcher64(data, little_endian=True):
    if not data or len(data) % 4:
        raise ValueError("Checksum input must contain complete 32-bit words")

    mask = 0xFFFFFFFF
    sum_a = mask
    sum_b = mask
    word_format = "<I" if little_endian else ">I"
    for chunk_start in range(0, len(data), 512 * 4):
        chunk = data[chunk_start:chunk_start + 512 * 4]
        for block_start in range(0, len(chunk), 359 * 4):
            block = chunk[block_start:block_start + 359 * 4]
            for (word,) in struct.iter_unpack(word_format, block):
                sum_a += word
                sum_b += sum_a
            sum_a = (sum_a & mask) + (sum_a >> 32)
            sum_b = (sum_b & mask) + (sum_b >> 32)

    sum_a = (sum_a & mask) + (sum_a >> 32)
    sum_b = (sum_b & mask) + (sum_b >> 32)
    return (sum_b << 32) | sum_a


def checksum_image(elf, flash_start, flash_size):
    section = elf.get_section_by_name(".flash_checksum")
    if section is None or section["sh_type"] != "SHT_PROGBITS":
        raise ValueError("Missing file-backed .flash_checksum section")
    if section["sh_size"] != 8 or not section["sh_flags"] & 2:
        raise ValueError(".flash_checksum must reserve eight loadable bytes")

    checksum_address = section["sh_addr"]
    if not flash_start + 8 <= checksum_address <= flash_start + flash_size - 8:
        raise ValueError("Checksum is outside the runtime flash range")
    if flash_start % 4 or checksum_address % 4:
        raise ValueError("Runtime flash range must be 32-bit aligned")

    segments = sorted(
        (segment for segment in elf.iter_segments()
         if segment["p_type"] == "PT_LOAD" and segment["p_filesz"]),
        key=lambda segment: segment["p_paddr"],
    )
    if any(
        segment["p_paddr"] < flash_start + flash_size
        and segment["p_paddr"] + segment["p_filesz"] > checksum_address + 8
        for segment in segments
    ):
        raise ValueError("Flash payload follows .flash_checksum and would not be checked")
    if not any(
        segment["p_offset"] <= section["sh_offset"]
        and section["sh_offset"] + 8 <= segment["p_offset"] + segment["p_filesz"]
        and segment["p_paddr"] + section["sh_offset"] - segment["p_offset"]
        == checksum_address
        for segment in segments
    ):
        raise ValueError("Checksum load address differs from its runtime address")

    image = bytearray()
    cursor = flash_start
    for segment in segments:
        start = max(flash_start, segment["p_paddr"])
        end = min(checksum_address, segment["p_paddr"] + segment["p_filesz"])
        if start >= end:
            continue
        if start != cursor:
            raise ValueError(f"Unmapped or overlapping flash at 0x{cursor:x}")
        offset = start - segment["p_paddr"]
        image.extend(segment.data()[offset:offset + end - start])
        cursor = end
    if cursor != checksum_address:
        raise ValueError(f"Flash image does not cover runtime range at 0x{cursor:x}")

    return bytes(image), section["sh_offset"], checksum_address


def patch_checksum(elf_path, objcopy, flash_start, flash_size, gap_fill):
    with tempfile.TemporaryDirectory(dir=elf_path.parent, prefix=".stl-checksum-") as directory:
        patched_path = Path(directory) / elf_path.name
        subprocess.run(
            [objcopy, f"--gap-fill={gap_fill}", str(elf_path), str(patched_path)],
            check=True,
        )
        with patched_path.open("r+b") as stream:
            elf = ELFFile(stream)
            image, offset, address = checksum_image(elf, flash_start, flash_size)
            checksum = fletcher64(image, elf.little_endian)
            stream.seek(offset)
            stream.write(struct.pack("<Q" if elf.little_endian else ">Q", checksum))
        patched_path.chmod(elf_path.stat().st_mode)
        os.replace(patched_path, elf_path)
    print(f"MTB-STL Fletcher-64: [0x{flash_start:x}, 0x{address:x}) = 0x{checksum:016X}")


def integer(value):
    return int(value, 0)


def main():
    parser = argparse.ArgumentParser(description="Patch the MTB-STL flash checksum in a linked ELF")
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--objcopy", required=True)
    parser.add_argument("--flash-start", type=integer, required=True)
    parser.add_argument("--flash-size", type=integer, required=True)
    parser.add_argument("--gap-fill", type=integer, required=True)
    args = parser.parse_args()
    if not 0 <= args.gap_fill <= 255:
        parser.error("--gap-fill must be a byte")
    try:
        patch_checksum(args.elf, args.objcopy, args.flash_start, args.flash_size, args.gap_fill)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"MTB-STL checksum error: {error}\n")


if __name__ == "__main__":
    main()