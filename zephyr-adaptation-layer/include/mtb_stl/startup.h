/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef MTB_STL_STARTUP_H
#define MTB_STL_STARTUP_H

#ifdef __cplusplus
extern "C" {
#endif

#ifdef CONFIG_POST_MTB_STL_SAVE_STARTUP_CFGREG
/**
 * @brief Provision a blank startup-register reference at a known-good checkpoint.
 *
 * Call explicitly from thread context after reserving the vendor flash storage
 * and preventing register changes or concurrent flash operations. This is not
 * called by POST. Preserve the reference across resets and firmware updates.
 *
 * @retval 0 Reference saved and readback comparison passed.
 * @retval -EALREADY Reference storage is nonblank, including partial/corrupt data.
 * @retval -EIO Flash write or readback comparison failed.
 * @retval -EBUSY Another startup-register operation is in progress.
 * @retval -EWOULDBLOCK Called from interrupt context.
 */
int mtb_stl_startup_provision(void);
#endif

#ifdef __cplusplus
}
#endif

#endif /* MTB_STL_STARTUP_H */
