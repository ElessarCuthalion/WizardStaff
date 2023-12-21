/*
 * board.h
 *
 *  Created on: 01.02.2017
 *      Author: Kreyl
 */

#pragma once

#include <inttypes.h>

// ==== General ====
#define BOARD_NAME      "Torch+Radio v1"

// Default Settings
#define Torch_Color
#define ON_delay_MS     2200
#define OFF_delay_MS    2500
#define GestureTime_MS  700
//#define RADIO_EN

#if defined Torch_Color
#define APP_NAME        "TorchColor"
#define DEF_LEDsProf    prColor
#elif defined Torch
#define APP_NAME        "TorchWhite"
#define LEDsPWM_CNT     10  // Number of LEDs
#define LED_CNT         LEDsPWM_CNT
#define Channels_CNT    LEDsPWM_CNT
#endif

// Backup Registers
#define LEDsProf_BKP    0

// MCU type as defined in the ST header.
#define STM32F072xB     // no matter, 8 or B

// Freq of external crystal if any. Leave it here even if not used.
#define CRYSTAL_FREQ_HZ         12000000

#define SYS_TIM_CLK             (Clk.APBFreqHz)

#define SIMPLESENSORS_ENABLED   TRUE
#define BUTTONS_ENABLED         TRUE
#define ADC_REQUIRED            TRUE
#define I2C_REQUIRED            TRUE
#define USB_REQUIRED            TRUE

#if 1 // ========================== GPIO =======================================

// Wake Up
#define WKUP_pin        GPIOA, 0, pudPullDown

// Peripheral power enable
#define MP_MODE_PIN     GPIOB, 7,  omPushPull
#define PWR3V3_EN_PIN   GPIOC, 15, omOpenDrain
#define BattMeas_EN_PIN GPIOA, 10, omOpenDrain

// Vibro
#define VIBRO_TOP       22
#define VIBRO_PIN       { GPIOB, 1, TIM14, 1, invNotInverted, omPushPull, VIBRO_TOP }
//#define VIBRO_PIN       { GPIOB, 1, TIM3, 4, invNotInverted, omPushPull, VIBRO_TOP }
#define LUMOS_PIN       { GPIOB, 1, TIM3, 4, invNotInverted, omPushPull, 255 }

// Sensors
#define USER_in         GPIOB, 10, pudPullDown
// AT42QT1011
#define AT_out_PIN      GPIOB, 14, pudPullDown
#define AT_mode_PIN     GPIOB, 15, omPushPull
// Button
#define BUTTONS_CNT     1

// LEDs PWM TLC5940PWP
#define Clk12MHz_PIN    GPIOA, 8    // MC0
#define Clk12MHzTMR_PIN { GPIOA, 8, TIM1, 1, invNotInverted, omPushPull, 2 }
#define TLC_SPI         SPI1
#define TLC_GPIO        GPIOA
#define TLC_CLK         5   // SCK
#define TLC_XLAT        6   // MISO
#define TLC_SI          7   // MOSI
#define TLC_Blank       9

// WS2812
#ifdef RADIO_EN
#define LEDWS_PIN       GPIOB, 15, omPushPull, pudNone, AF0
#else
// Neopixel LEDs
#define NPX_LED_CNT     100
#define NPX_SPI         SPI1
#define NPX_DATA_PIN    GPIOA, 7, AF0
#endif
#define WS_is_EN_PIN    GPIOB, 12, pudPullUp

// Radio: SPI, PGpio, Sck, Miso, Mosi, Cs, Gdo0
#define CC_Setup        SPI1, GPIOB, 3,4,5, 6, 2
//#define CC_Setup        SPI1, GPIOB, 13,14,15, 12, 2 // AF0 for SPI2 @ GPIOB
//#define CC_Channel      0

// Accelerometer
#define LIS3D_i2C       i2c1
#define ACC_INT_PIN     GPIOC, 13, pudPullDown
// Magnetometer
#define LIS3M_i2C       i2c1
#define MAGN_INT_PIN    GPIOB, 0, pudPullDown

// EEPROM
//#define EE_I2C       	i2c1

// Hardware Config
#define Mode1_PIN       GPIOF, 0, pudPullUp     // WS2812 remap
#define Mode2_PIN       GPIOF, 1, pudPullUp

#if 0 // for WizardsStaff version
// Sensors power enable
//#define SENS_EN_PIN     GPIOA, 15, omOpenDrain
// Giroscope
//#define GIRO_INT_PIN    GPIOF, 0, pudPullDown // USER_IRQ for Torch
// I2C pull Up
//#define I2C_pull_PIN    GPIOC, 15, omPushPull // AT_out for Torch
#endif

// UART
#define UART_GPIO       GPIOA
#define UART_TX_PIN     2
#define UART_RX_PIN     3
#define CMD_UART        USART2
//#define UART_AF         AF1 // AF0 for USART1 @ GPIOB | AF1 for USART1 @ GPIOA

// USB
#define USB_DM          GPIOA, 11
#define USB_DP          GPIOA, 12
#define SNS_5V_PIN      GPIOA, 15, pudPullDown

#endif // GPIO

#if I2C_REQUIRED // ====================== I2C =================================
#define I2C_BAUDRATE_HZ 400

#define I2C1_ENABLED    TRUE
#define I2C1_GPIO       GPIOB
#define I2C1_SCL        8
#define I2C1_SDA        9
#define I2C2_ENABLED    FALSE
#define I2C2_GPIO       GPIOB
#define I2C2_SCL        10
#define I2C2_SDA        11
// I2C Alternate Function
#define I2C_AF          AF1

#define I2C_USE_SEMAPHORE       FALSE
#endif

#if 1 // =========================== SPI =======================================
#ifdef RADIO_EN
#define LEDW2S_SPI       SPI2
#endif
#endif

#if ADC_REQUIRED // ======================= Inner ADC ==========================
#define ADC_MEAS_PERIOD_MS  450
// Clock divider: clock is generated from the APB2
#define ADC_CLK_DIVIDER     adcDiv2

// ADC channels
#define ADC_BAT_CHNL        1
#define ADC_BAT_PIN         GPIOA, 1    // Battery measurement
#define ADC_RAND_CHNL       4
#define ADC_RAND_PIN        GPIOA, 4    // Antenna for Random generation

#define ADC_VREFINT_CHNL    17  // All 4xx, F072 and L151 devices. Do not change.
#define ADC_CHANNELS        { ADC_BAT_CHNL, ADC_RAND_CHNL, ADC_VREFINT_CHNL }
#define ADC_CHANNEL_CNT     3   // Do not use countof(AdcChannels) as preprocessor does not know what is countof => cannot check
#define ADC_SAMPLE_TIME     ast55d5Cycles
#define ADC_SAMPLE_CNT      4   // How many times to measure every channel

#define ADC_MAX_SEQ_LEN     16  // 1...16; Const, see ref man
#define ADC_SEQ_LEN         (ADC_SAMPLE_CNT * ADC_CHANNEL_CNT)
#if (ADC_SEQ_LEN > ADC_MAX_SEQ_LEN) || (ADC_SEQ_LEN == 0)
#error "Wrong ADC channel count and sample count"
#endif
#endif

#if 1 // ========================== USB ========================================
// CRS
#define CRS_PRESCALER   RCC_CRS_SYNC_DIV1
#define CRS_SOURCE      RCC_CRS_SYNC_SOURCE_USB
#define CRS_POLARITY    RCC_CRS_SYNC_POLARITY_RISING
#define CRS_RELOAD_VAL  ((48000000 / 1000) - 1) // Ftarget / Fsync - 1
#define CRS_ERROR_LIMIT 34
#define HSI48_CALIBRATN 32
#endif

#if 1 // =========================== DMA =======================================
#define STM32_DMA_REQUIRED  TRUE
// ==== Uart ====
#define UART_DMA_TX_MODE(Chnl) (STM32_DMA_CR_CHSEL(Chnl) | DMA_PRIORITY_LOW | STM32_DMA_CR_MSIZE_BYTE | STM32_DMA_CR_PSIZE_BYTE | STM32_DMA_CR_MINC | STM32_DMA_CR_DIR_M2P | STM32_DMA_CR_TCIE)
#define UART_DMA_RX_MODE(Chnl) (STM32_DMA_CR_CHSEL(Chnl) | DMA_PRIORITY_MEDIUM | STM32_DMA_CR_MSIZE_BYTE | STM32_DMA_CR_PSIZE_BYTE | STM32_DMA_CR_MINC | STM32_DMA_CR_DIR_P2M | STM32_DMA_CR_CIRC)
#define UART_DMA_TX     STM32_DMA1_STREAM7
#define UART_DMA_RX     STM32_DMA1_STREAM6
#define UART_DMA_CHNL   0   // Dummy

#if I2C1_ENABLED
// ==== I2C1 ====
#define I2C1_DMA_TX     STM32_DMA1_STREAM2
#define I2C1_DMA_RX     STM32_DMA1_STREAM3
#define I2C1_DMA_CHNL   0   // Dummy
#endif
#if I2C2_ENABLED
// ==== I2C2 ====
#define I2C2_DMA_TX     STM32_DMA1_STREAM4
#define I2C2_DMA_RX     STM32_DMA1_STREAM5
#define I2C2_DMA_CHNL   0   // Dummy
#endif

#ifndef RADIO_EN
// ==== SPI1 ====
#define NPX_DMA         STM32_DMA1_STREAM3  // SPI1 TX (MOSI)
#define NPX_DMA_CHNL    0   // Dummy
#else
// ==== SPI2 ====
#define LEDWS_DMA       STM32_DMA1_STREAM5  // SPI2 TX (MOSI)
#endif

#if ADC_REQUIRED
/* DMA request mapped on this DMA channel only if the corresponding remapping bit is cleared in the SYSCFG_CFGR1
 * register. For more details, please refer to Section10.1.1: SYSCFG configuration register 1 (SYSCFG_CFGR1) on
 * page173 */
#define ADC_DMA         STM32_DMA1_STREAM1
#define ADC_DMA_MODE    STM32_DMA_CR_CHSEL(0) |   /* dummy */ \
                        DMA_PRIORITY_LOW | \
                        STM32_DMA_CR_MSIZE_HWORD | \
                        STM32_DMA_CR_PSIZE_HWORD | \
                        STM32_DMA_CR_MINC |       /* Memory pointer increase */ \
                        STM32_DMA_CR_DIR_P2M |    /* Direction is peripheral to memory */ \
                        STM32_DMA_CR_TCIE         /* Enable Transmission Complete IRQ */
#endif // ADC

#endif // DMA

#if 1 // ========================== USART ======================================
#define PRINTF_FLOAT_EN FALSE
#define UART_TXBUF_SZ   256
#define UART_RXBUF_SZ   99

#define UARTS_CNT       1

#define CMD_UART_PARAMS \
    CMD_UART, UART_GPIO, UART_TX_PIN, UART_GPIO, UART_RX_PIN, \
    UART_DMA_TX, UART_DMA_RX, UART_DMA_TX_MODE(UART_DMA_CHNL), UART_DMA_RX_MODE(UART_DMA_CHNL), \
    true // independent clock

#endif
