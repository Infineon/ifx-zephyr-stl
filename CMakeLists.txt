# SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
# SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
#
# SPDX-License-Identifier: Apache-2.0

zephyr_include_directories(include)
zephyr_syscall_include_directories(include)

add_subdirectory_ifdef(CONFIG_POST subsys/post)
add_subdirectory(zephyr-adaptation-layer)
