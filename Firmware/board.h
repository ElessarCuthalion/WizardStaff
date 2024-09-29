/*
 * board.h
 *
 *  Created on: 01.02.2017
 *      Author: Eless
 */

#pragma once

// ==== General ====
#define BOARD_NAME          "WizardStaff"
#define APP_NAME            "Staff v.1"

// Default Settings
#define Torch_Color
#define ON_delay_MS     2200
#define OFF_delay_MS    2500
#define GestureTime_MS  700
//#define RADIO_EN

// Backup Registers
#define LEDsProf_BKP    0

// MCU type as defined in the ST header.
#define STM32F072xB     // no matter, 8 or B

// Freq of external crystal if any. Leave it here even if not used.
#define CRYSTAL_FREQ_HZ         12000000

// Ch timer
#define STM32_ST_IRQ_PRIORITY   2
#define STM32_ST_USE_TIMER      2 // 32 bit
#define SYS_TIM_CLK             (Clk.APBFreqHz)

#define SIMPLESENSORS_ENABLED   TRUE
#define BUTTONS_ENABLED         TRUE
#define ADC_REQUIRED            TRUE
#define I2C1_ENABLED            TRUE
#define I2C_USE_SEMAPHORE       FALSE
#define USB_REQUIRED            TRUE

// Flash
#define FLASH_START_ADDR        0x08000000UL
#define FW_BOOT_SZ              0x2000UL // 8192
#define FW_START_ADDR           (FLASH_START_ADDR + FW_BOOT_SZ)
#define FW_MAX_SZ               0xD000UL // 53248, about half of (128 total - 2 settings - 8 bootloader)
#define FW_PARAMS_ADDR          (FW_START_ADDR + FW_MAX_SZ)
#define FW_PARAMS_SZ            2048UL // PageSz
#define FW_STORAGE_ADDR         (FW_PARAMS_ADDR + FW_PARAMS_SZ)
#define SETTINGS_STORAGE_ADDR   0x0801F800UL // 128k - 2k, where 2k is Flash Page size

#if 1 // ========================== GPIO =======================================

// Wake Up
#define CommonWkup_PIN  GPIOC, 13, pudPullDown
#define USB_WKUP_PIN    GPIOA, 0, pudPullDown

// Buttons

// LEDs
#define INFO_LED		GPIOC, 13, omPushPull

// Debug UART
#define UART_GPIO       GPIOB
#define UART_TX_PIN     10
#define UART_RX_PIN     11
#define CMD_UART        USART3

#endif // GPIO

#if 1 // ========================= Timer =======================================
#endif // Timer

#if 1 // =========================== DMA =======================================
#define STM32_DMA_REQUIRED  TRUE
// ==== UART ====
#define UART_DMA_TX     STM32_DMA_STREAM_ID(1, 7)
#define UART_DMA_RX     STM32_DMA_STREAM_ID(1, 6)
#define UART_DMA_CHNL   0   // Dummy
#define RS422_DMA_TX    STM32_DMA_STREAM_ID(1, 2)
#define RS422_DMA_RX    STM32_DMA_STREAM_ID(1, 3)
#define RS422_DMA_CHNL  0   // Dummy

#define UART_DMA_TX_MODE(Chnl) (STM32_DMA_CR_CHSEL(Chnl) | DMA_PRIORITY_LOW | STM32_DMA_CR_MSIZE_BYTE | STM32_DMA_CR_PSIZE_BYTE | STM32_DMA_CR_MINC | STM32_DMA_CR_DIR_M2P | STM32_DMA_CR_TCIE)
#define UART_DMA_RX_MODE(Chnl) (STM32_DMA_CR_CHSEL(Chnl) | DMA_PRIORITY_MEDIUM | STM32_DMA_CR_MSIZE_BYTE | STM32_DMA_CR_PSIZE_BYTE | STM32_DMA_CR_MINC | STM32_DMA_CR_DIR_P2M | STM32_DMA_CR_CIRC)

#if ADC_REQUIRED
#define ADC_DMA         STM32_DMA_STREAM_ID(1, 1)
#define ADC_DMA_MODE    STM32_DMA_CR_CHSEL(0) |   /* dummy */ \
                        DMA_PRIORITY_HIGH | \
                        STM32_DMA_CR_MSIZE_HWORD | \
                        STM32_DMA_CR_PSIZE_HWORD | \
                        STM32_DMA_CR_MINC |       /* Memory pointer increase */ \
                        STM32_DMA_CR_DIR_P2M |    /* Direction is peripheral to memory */ \
                        STM32_DMA_CR_TCIE         /* Enable Transmission Complete IRQ */
#endif // ADC

#endif // DMA

#if 1 // ========================== USART ======================================
#define PRINTF_FLOAT_EN FALSE
#define UART_TXBUF_SZ   1024
#define UART_RXBUF_SZ   128
#define CMD_BUF_SZ      128

#define CMD_UART_PARAMS \
    CMD_UART, UART_GPIO, UART_TX_PIN, UART_GPIO, UART_RX_PIN, \
    UART_DMA_TX, UART_DMA_RX, UART_DMA_TX_MODE(UART_DMA_CHNL), UART_DMA_RX_MODE(UART_DMA_CHNL), \
    uartclkHSI // independent clock

#endif
