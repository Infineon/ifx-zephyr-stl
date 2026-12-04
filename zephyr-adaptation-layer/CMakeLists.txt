# SPDX-FileCopyrightText: Copyright (c) 2026 Infineon Technologies AG,
# SPDX-FileCopyrightText: or an affiliate of Infineon Technologies AG. All rights reserved.
#
# SPDX-License-Identifier: Apache-2.0

if(CONFIG_POST_VENDOR_MTB_STL)

set(MTB_STL_BASE ${CMAKE_CURRENT_SOURCE_DIR}/../mtb-stl)

if(NOT EXISTS "${MTB_STL_BASE}/stl/cpu/SelfTest_CPU.c")
  message(FATAL_ERROR
    "Bundled MTB-STL assets are missing. Restore mtb-stl/ from the selected "
    "ifx-zephyr-stl revision. Maintainers: see "
    "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/README.md for release import instructions.")
endif()

zephyr_library()
zephyr_include_directories(include)

zephyr_library_compile_options_ifdef(CONFIG_SOC_DIE_PSC3M6
  "$<$<COMPILE_LANGUAGE:C>:SHELL:-include infineon_kconfig.h>")

if(CONFIG_SOC_SERIES_PSC3)
  # Enable CY_PDL_TZ_ENABLED so SelfTest_IO() configures pin security before GPIO writes.
  zephyr_library_compile_definitions_ifdef(CONFIG_TRUSTED_EXECUTION_SECURE COMPONENT_SECURE_DEVICE)
endif()

zephyr_library_include_directories(${CMAKE_CURRENT_SOURCE_DIR})
zephyr_library_include_directories(${MTB_STL_BASE}/stl)
zephyr_library_include_directories(${MTB_STL_BASE}/export)

# Include component directories
zephyr_library_include_directories(${MTB_STL_BASE}/stl/cpu)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/apsr)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/control)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/primask)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/ram)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/stack)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/flash)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/clock)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/wdt)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/fpu)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/analog)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/scb)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/regs)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/crc)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/io)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/dmac)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/dma_dw)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/intr)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/pwm)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/pwm_gatekill)
zephyr_library_include_directories(${MTB_STL_BASE}/stl/timer_counter)

# Define linker sections for CPU tests
zephyr_linker_sources_ifdef(CONFIG_POST_MTB_STL_CPU_PC
  ROM_START SORT_KEY z_mtb_stl_pc
  ${CMAKE_CURRENT_SOURCE_DIR}/cpu_test_sections.ld
)

if(CONFIG_POST_MTB_STL_FLASH)
  if(CONFIG_BOOTLOADER_MCUBOOT OR CONFIG_BUILD_WITH_TFM OR
     CONFIG_TRUSTED_EXECUTION_NONSECURE OR CONFIG_USE_DT_CODE_PARTITION OR
     CONFIG_FLASH_LOAD_OFFSET GREATER 0 OR CONFIG_ROM_START_OFFSET GREATER 0)
    message(FATAL_ERROR
      "CONFIG_POST_MTB_STL_FLASH requires a standalone image at the zephyr,flash base. "
      "MCUboot, TF-M, non-secure, code-partition, and offset images are unsupported. "
      "Disable CONFIG_POST_MTB_STL_FLASH for these configurations.")
  endif()

  dt_chosen(mtb_stl_flash_node PROPERTY "zephyr,flash")
  dt_reg_addr(mtb_stl_flash_start PATH "${mtb_stl_flash_node}")
  dt_reg_size(mtb_stl_flash_size PATH "${mtb_stl_flash_node}")
  set(mtb_stl_checksum_script ${CMAKE_CURRENT_SOURCE_DIR}/scripts/patch_flash_checksum.py)
  set(mtb_stl_checksum_linker ${CMAKE_CURRENT_SOURCE_DIR}/flash_checksum.ld)
  zephyr_link_libraries("-T${mtb_stl_checksum_linker}")

  set_property(TARGET zephyr_interface APPEND PROPERTY INTERFACE_LINK_DEPENDS
    ${mtb_stl_checksum_script} ${mtb_stl_checksum_linker})
  set_property(GLOBAL APPEND PROPERTY post_build_patch_elf_commands
    COMMAND ${PYTHON_EXECUTABLE} ${mtb_stl_checksum_script}
      --elf ${KERNEL_ELF_NAME}
      --objcopy ${CMAKE_OBJCOPY}
      --flash-start ${mtb_stl_flash_start}
      --flash-size ${mtb_stl_flash_size}
      --gap-fill ${CONFIG_BUILD_GAP_FILL_PATTERN})
endif()

# POST wrapper sources
zephyr_library_sources(post/common.c)
zephyr_library_sources(post/cpu/cpu_test.c)
zephyr_library_sources(post/system/startup_test.c)
zephyr_library_sources(post/memory/stack_test.c)
zephyr_library_sources(post/scb/uart_test.c)
zephyr_library_sources(post/tcpwm/pwm_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_GPIO post/gpio/gpio_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_RAM_MARCH post/memory/ram_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_FLASH post/memory/flash_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_WDT post/system/watchdog_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_DMA post/system/dma_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_INTERRUPT post/system/interrupt_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_CLOCK post/system/clock_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_COUNTER post/tcpwm/counter_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_SPI_LOOPBACK post/scb/spi_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_I2C post/scb/i2c_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_CANFD post/canfd/canfd_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_ANALOG post/analog/adc_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_COMPARATOR post/analog/comparator_test.c)
zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_DAC post/analog/dac_test.c)
zephyr_library_sources(cy_sysint_zephyr.c)

if(CONFIG_SOC_FAMILY_INFINEON_PSOC4 OR CONFIG_SOC_DIE_PSC3M6)
  function(mtb_stl_exclude_pdl_sysint)
    if(NOT TARGET modules_hal_infineon)
      message(FATAL_ERROR "MTB-STL SysInt replacement requires the modules_hal_infineon target.")
    endif()

    if(CONFIG_SOC_FAMILY_INFINEON_PSOC4)
      set(sysint_source
        "${ZEPHYR_HAL_INFINEON_MODULE_DIR}/mtb-pdl-cat2/drivers/source/cy_sysint.c")
    else()
      set(sysint_source
        "${ZEPHYR_HAL_INFINEON_MODULE_DIR}/mtb-dsl-psc3m6/pdl/drivers/source/cy_sysint_v2.c")
    endif()
    get_target_property(hal_sources modules_hal_infineon SOURCES)
    if(NOT sysint_source IN_LIST hal_sources)
      message(FATAL_ERROR
        "MTB-STL cannot replace PDL SysInt: ${sysint_source} is not in modules_hal_infineon.")
    endif()

    list(REMOVE_ITEM hal_sources "${sysint_source}")
    set_property(TARGET modules_hal_infineon PROPERTY SOURCES "${hal_sources}")
  endfunction()

  # Wait for all modules so source selection does not depend on their ordering.
  cmake_language(DEFER DIRECTORY "${ZEPHYR_BASE}" CALL mtb_stl_exclude_pdl_sysint)
endif()

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_SHARED
  ${MTB_STL_BASE}/stl/common/SelfTest_common.c
)

# MTB-STL library sources
if(CONFIG_POST_MTB_STL_CPU_REGS OR CONFIG_POST_MTB_STL_CPU_PC OR CONFIG_POST_MTB_STL_PROGRAM_FLOW)
  zephyr_library_sources(${MTB_STL_BASE}/stl/cpu/SelfTest_CPU.c)
  zephyr_library_sources(${MTB_STL_BASE}/stl/TOOLCHAIN_GCC_ARM/SelfTest_CPU_Regs_GCC.S)
endif()

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_APSR
  ${MTB_STL_BASE}/stl/apsr/SelfTest_APSR.c
  ${MTB_STL_BASE}/stl/TOOLCHAIN_GCC_ARM/SelfTest_APSR_GCC.S
)

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_CONTROL
  ${MTB_STL_BASE}/stl/control/SelfTest_CONTROL.c
  ${MTB_STL_BASE}/stl/TOOLCHAIN_GCC_ARM/SelfTest_CONTROL_GCC.S
)

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_PRIMASK
  ${MTB_STL_BASE}/stl/primask/SelfTest_PRIMASK.c
)

if(CONFIG_POST_MTB_STL_STARTUP_CFGREG OR CONFIG_POST_MTB_STL_SAVE_STARTUP_CFGREG)
  zephyr_library_sources(${MTB_STL_BASE}/stl/regs/SelfTest_ConfigRegisters.c)
  zephyr_library_sources(${MTB_STL_BASE}/stl/crc/SelfTest_CRC_calc.c)
endif()

if(CONFIG_POST_MTB_STL_RAM_MARCH OR CONFIG_POST_MTB_STL_STACK_MARCH)
  zephyr_library_sources(${MTB_STL_BASE}/stl/ram/SelfTest_RAM.c)
endif()

  if(CONFIG_POST_MTB_STL_RAM_MARCH)
    zephyr_linker_sources(RAM_SECTIONS SORT_KEY z_mtb_stl_ram
      ${CMAKE_CURRENT_SOURCE_DIR}/ram_test_regions.ld
    )
  endif()

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_STACK
  ${MTB_STL_BASE}/stl/stack/SelfTest_Stack.c
)

if(CONFIG_POST_MTB_STL_STACK)
  zephyr_link_libraries(-Wl,--wrap=arch_switch_to_main_thread)
endif()

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_FLASH
  ${MTB_STL_BASE}/stl/flash/SelfTest_Flash.c
)

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_GPIO
  ${MTB_STL_BASE}/stl/io/SelfTest_IO.c
)

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_WDT
  ${MTB_STL_BASE}/stl/wdt/SelfTest_WDT.c
)

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_FPU
  ${MTB_STL_BASE}/stl/fpu/SelfTest_FPU_Regs.c
  ${MTB_STL_BASE}/stl/TOOLCHAIN_GCC_ARM/SelfTest_FPU_Regs_GCC.S
)

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_DMA
  ${MTB_STL_BASE}/stl/dmac/SelfTest_DMAC.c
  ${MTB_STL_BASE}/stl/dma_dw/SelfTest_DMA_DW.c
)

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_INTERRUPT
  ${MTB_STL_BASE}/stl/intr/SelfTest_Interrupt.c
)

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_CLOCK
  ${MTB_STL_BASE}/stl/clock/SelfTest_Clock.c
)

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_UART_LOOPBACK
  ${MTB_STL_BASE}/stl/scb/SelfTest_UART_SCB.c
)

if(CONFIG_POST_MTB_STL_COUNTER)
  zephyr_library_sources(${MTB_STL_BASE}/stl/timer_counter/SelfTest_Timer_Counter.c)
  if(CONFIG_SOC_FAMILY_INFINEON_PSOC4 OR CONFIG_SOC_DIE_PSC3M6)
    # Keep vendor initialization calls when CY_NO_ASSERT discards CY_ASSERT arguments.
    set_property(SOURCE ${MTB_STL_BASE}/stl/timer_counter/SelfTest_Timer_Counter.c
      APPEND PROPERTY COMPILE_DEFINITIONS NDEBUG)
  endif()
endif()

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_PWM
  ${MTB_STL_BASE}/stl/pwm/SelfTest_PWM.c
)

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_PWM_GATEKILL
  ${MTB_STL_BASE}/stl/pwm_gatekill/SelfTest_PWM_GateKill.c
)

if(CONFIG_POST_MTB_STL_COMM)
  zephyr_library_sources(${MTB_STL_BASE}/stl/scb/SelfTest_UART_master_message.c)
  zephyr_library_sources(${MTB_STL_BASE}/stl/scb/SelfTest_UART_slave_message.c)
  zephyr_library_sources(${MTB_STL_BASE}/stl/crc/SelfTest_CRC_calc.c)
endif()

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_SPI_LOOPBACK
  ${MTB_STL_BASE}/stl/scb/SelfTest_SPI_SCB.c
)

zephyr_library_sources_ifdef(CONFIG_POST_MTB_STL_I2C
  ${MTB_STL_BASE}/stl/scb/SelfTest_I2C_SCB.c
)

if(CONFIG_POST_MTB_STL_CANFD)
  zephyr_library_include_directories(${MTB_STL_BASE}/stl/canfd)
  zephyr_library_sources(${MTB_STL_BASE}/stl/canfd/SelfTest_CANFD.c)

  if(CONFIG_SOC_DIE_PSC3M5)
    set(canfd_pdl_dir ${ZEPHYR_HAL_INFINEON_MODULE_DIR}/mtb-pdl-cat1)
  elseif(CONFIG_SOC_DIE_PSC3M6)
    set(canfd_pdl_dir ${ZEPHYR_HAL_INFINEON_MODULE_DIR}/mtb-dsl-psc3m6/pdl)
  else()
    message(FATAL_ERROR "MTB-STL CAN FD supports only PSC3M5 and PSC3M6.")
  endif()
  zephyr_library_sources(${canfd_pdl_dir}/drivers/source/cy_canfd.c)
endif()

if(CONFIG_POST_MTB_STL_ANALOG OR CONFIG_POST_MTB_STL_COMPARATOR OR CONFIG_POST_MTB_STL_DAC)
  zephyr_library_sources(${MTB_STL_BASE}/stl/analog/SelfTest_Analog.c)
endif()

endif()
