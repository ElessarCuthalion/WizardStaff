/*
 * board.h
 *
 *  Created on: 01.02.2017
 *      Author: Kreyl
 */

#pragma once

#ifndef __ASSEMBLER__   // board.h is included asm (vectors.S → cmparams.h)
#include <stdint.h>     // required for the Bootloader version block
#endif

// ==== General ====
#define BOARD_NAME          "WizardStaff"
#define APP_NAME            "F072Boot"

// MCU type as defined in the ST header.
#define STM32F072xB     // no matter, 8 or B

// Freq of external crystal if any. Leave it here even if not used.
#define CRYSTAL_FREQ_HZ         12000000

// Flash
// In host-tests, the start of the flash memory is replaced by a host-buffer
// (via the -D flag in tests/Makefile; attempting to read absolute addresses on the host results in a segfault);
// all other addresses are derived from this base.
#ifndef FLASH_START_ADDR
#define FLASH_START_ADDR        0x08000000UL
#endif
#define FW_BOOT_SZ              0x2000UL // 8192
#define FW_START_ADDR           (FLASH_START_ADDR + FW_BOOT_SZ)
#define FW_MAX_SZ               0xD000UL // 53248, about half of (128 total - 2 settings - 8 bootloader)
#define FW_PARAMS_ADDR          (FW_START_ADDR + FW_MAX_SZ)
#define FW_PARAMS_SZ            2048UL // PageSz
#define FW_STORAGE_ADDR         (FW_PARAMS_ADDR + FW_PARAMS_SZ)
#define SETTINGS_STORAGE_ADDR   0x0801F800UL // 128k - 2k, where 2k is Flash Page size

// Bootloader version block: the application reads the bootloader version from a fixed address.
// This is duplicated in the application project (board.h); don't forget to update it there.
#define FW_BOOT_INFO_ADDR   0x08001FC0UL  // the last 64 B of the 8 KB bootloader region
#define BOOT_INFO_KEY       0x424F4F54UL  // "BOOT"
#ifndef __ASSEMBLER__ // board.h is included asm (vectors.S → cmparams.h)
typedef struct {
    uint32_t Magic;          // BOOT_INFO_MAGIC
    char     Version[16];    // XSTRINGIFY(FW_VERSION), e.g. "1.0.2"
    char     BuildTime[16];  // XSTRINGIFY(BUILD_TIME)
} BootInfo_t;                // 36 bytes ≤ 64 reserved
#endif

#if 1 // ========================== GPIO =======================================
// UART
#define UART_GPIO       GPIOA
#define UART_TX_PIN     9
#define UART_AF         AF1
#define CMD_UART        USART1

// Green LED
#define LUMOS_PIN       GPIOB, 9

#endif // GPIO
