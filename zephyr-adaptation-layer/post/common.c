/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Shared logging for the MTB-STL POST wrappers
 */

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(mtb_stl_post, CONFIG_POST_LOG_LEVEL);
