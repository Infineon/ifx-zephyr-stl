/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
 * SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "cpu_test.h"

#ifdef CONFIG_POST_MTB_STL_CPU_REGS
POST_VENDOR_TEST_WRAP_FLAGS(mtb_stl_cpu_regs, POST_CAT_CPU, POST_LEVEL_POST_KERNEL, 50,
			    POST_FLAG_BOOT_ONLY, SelfTest_CPU_Registers,
			    "MTB-STL CPU Register Checkerboard Test");
#endif

#ifdef CONFIG_POST_MTB_STL_APSR
POST_VENDOR_TEST_WRAP_FLAGS(mtb_stl_apsr, POST_CAT_CPU, POST_LEVEL_POST_KERNEL, 50,
			    POST_FLAG_BOOT_ONLY, SelfTest_APSR, "MTB-STL APSR Register Test");
#endif

#ifdef CONFIG_POST_MTB_STL_CONTROL
POST_VENDOR_TEST_WRAP_FLAGS(mtb_stl_control, POST_CAT_CPU, POST_LEVEL_POST_KERNEL, 50,
			    POST_FLAG_BOOT_ONLY, SelfTest_CONTROL,
			    "MTB-STL CONTROL Register and Stack Selection Test");
#endif

#ifdef CONFIG_POST_MTB_STL_PRIMASK
POST_VENDOR_TEST_WRAP_FLAGS(mtb_stl_primask, POST_CAT_CPU, POST_LEVEL_POST_KERNEL, 50,
			    POST_FLAG_BOOT_ONLY, SelfTest_PRIMASK, "MTB-STL PRIMASK Register Test");
#endif

#ifdef CONFIG_POST_MTB_STL_CPU_PC
POST_VENDOR_TEST_WRAP_FLAGS(mtb_stl_cpu_pc, POST_CAT_CPU, POST_LEVEL_POST_KERNEL, 50,
			    POST_FLAG_BOOT_ONLY, SelfTest_PC, "MTB-STL Program Counter Test");
#endif

#ifdef CONFIG_POST_MTB_STL_PROGRAM_FLOW
POST_VENDOR_TEST_WRAP_FLAGS(mtb_stl_program_flow, POST_CAT_CPU, POST_LEVEL_POST_KERNEL, 50,
			    POST_FLAG_BOOT_ONLY, SelfTest_PROGRAM_FLOW,
			    "MTB-STL Program Flow Test");
#endif

#ifdef CONFIG_POST_MTB_STL_FPU
#ifdef CONFIG_FPU
POST_VENDOR_TEST_WRAP(mtb_stl_fpu, POST_CAT_CPU, POST_LEVEL_POST_KERNEL, 50, SelfTest_FPU_Registers,
		      "MTB-STL FPU Register Test");
#endif
#endif
