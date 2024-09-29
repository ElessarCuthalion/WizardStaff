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
#define I2C2_ENABLED            FALSE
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
#define COMMON_WKUP_PIN GPIOC, 13, pudPullDown
#define USB_WKUP_PIN    GPIOA, 0, pudPullDown

// Peripheral control
#define PWR3V3_EN_PIN   GPIOC, 12, omOpenDrain
#define FAST_CHG_EN_PIN GPIOB, 13, omPushPull

// Vibro
#define VIBRO_TOP       22
#define VIBRO_PIN       { GPIOB, 14, TIM15, 1, invNotInverted, omPushPull, VIBRO_TOP }

// Sensors
#define USER_PIN        GPIOA, 8, pudPullDown   // and CC_GDO2
// AT42QT1011
#define TOUCH1_PIN      GPIOC, 14, pudPullDown
#define TOUCH2_PIN      GPIOA, 15, pudPullDown
#define TOUCH_RST_PIN   GPIOC, 15, omPushPull
// Button
#define BUTTONS_CNT     1

// LEDs
#define CHG_LED         GPIOF, 0, omOpenDrain
#define READY_LED		GPIOF, 1, omPushPull
#define LUMOS_PIN       { GPIOB, 6, TIM16, 1, invInverted, omPushPull, 255 }

// WS2812 Neopixel LEDs
#define NPX_LED_CNT     100
#define NPX_SPI         SPI2
#define NPX_DATA_PIN    GPIOB, 15, AF0

// Radio: SPI, PGpio, Sck, Miso, Mosi, Cs, Gdo0
#define CC_Setup        SPI1, GPIOB, 3,4,5, 7, 2
//#define CC_Channel      0

// Accelerometer
#define LIS3D_i2C       i2c1
#define ACC_INT_PIN     GPIOA, 12, pudPullDown // and ACG_INT
// Magnetometer
#define LIS3M_i2C       i2c1
#define MAGN_INT_PIN    GPIOB, 0, pudPullDown
// ACG
//#define ACG_IRQ_PIN     GPIOA, 12
#define ACG_CS_PIN      GPIOA, 14
#define ACG_SCK_PIN     GPIOA, 15, omPushPull, pudNone, AF0
#define ACG_MISO_PIN    GPIOA, 16, omPushPull, pudNone, AF0
#define ACG_MOSI_PIN    GPIOA, 17, omPushPull, pudNone, AF0
#define ACG_SPI         SPI1

// EEPROM
#define EE_I2C          i2c2

// Debug UART
#define UART_GPIO       GPIOA
#define UART_TX_PIN     9
#define UART_RX_PIN     10
#define CMD_UART        USART1

// I2C
#define I2C1_GPIO       GPIOB
#define I2C1_SCL        8
#define I2C1_SDA        9
#define I2C2_GPIO       GPIOB
#define I2C2_SCL        10
#define I2C2_SDA        11
// I2C Alternate Function
#define I2C_AF          AF1

// USB
#define USB_DM          GPIOA, 11
#define USB_DP          GPIOA, 12
#define USB_CONN_PIN    GPIOA, 0, pudPullDown

#endif // GPIO

#if 1 // ========================== Timer ======================================
#define ADC_TIM         TIM1
#endif // Timer

#if 1 // ========================== I2C ========================================
// i2cclkPCLK1, i2cclkSYSCLK, i2cclkHSI
#define I2C_CLK_SRC     i2cclkHSI
#define I2C_BAUDRATE_HZ 400000

//#define BRD_EE_I2C_ADDR 0x56 // Depends on hardware connection
#endif

#if 1 // =========================== SPI =======================================
#endif

#if ADC_REQUIRED // ======================= Inner ADC ==========================
#define ADC_MEAS_PERIOD_MS  450
// Clock divider: clock is generated from the APB2
#define ADC_CLK_DIVIDER     adcDiv2

// ADC channels
#define ADC_BATT_CHNL       1
#define ADC_BATT_PIN        GPIOA, 1    // Battery measurement
#define ADC_PWR_CHNL        3
#define ADC_PWR_PIN         GPIOA, 3    // Power measurement
#define ADC_RAND_CHNL       9
#define ADC_RAND_PIN        GPIOB, 1    // Antenna for Random generation

#define ADC_CHANNEL_CNT     4   // Do not use countof(AdcChannels) as preprocessor does not know what is countof => cannot check
#define ADC_SAMPLE_TIME     ast55d5Cycles
#define ADC_SAMPLE_CNT      4   // How many times to measure every channel (selected in AdcSetup_t::Oversampling_t)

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

#if 1 // ========================== DMA ========================================
#define STM32_DMA_REQUIRED  TRUE
// ==== UART ====
#define UART_DMA_TX     STM32_DMA_STREAM_ID(1, 4)
#define UART_DMA_RX     STM32_DMA_STREAM_ID(1, 5)
#define UART_DMA_CHNL   0   // Dummy
#define UART_DMA_TX_MODE(Chnl) (STM32_DMA_CR_CHSEL(Chnl) | DMA_PRIORITY_LOW | STM32_DMA_CR_MSIZE_BYTE | STM32_DMA_CR_PSIZE_BYTE | STM32_DMA_CR_MINC | STM32_DMA_CR_DIR_M2P | STM32_DMA_CR_TCIE)
#define UART_DMA_RX_MODE(Chnl) (STM32_DMA_CR_CHSEL(Chnl) | DMA_PRIORITY_MEDIUM | STM32_DMA_CR_MSIZE_BYTE | STM32_DMA_CR_PSIZE_BYTE | STM32_DMA_CR_MINC | STM32_DMA_CR_DIR_P2M | STM32_DMA_CR_CIRC)

#define I2C_USE_DMA     TRUE
#if I2C1_ENABLED
// ==== I2C1 ====
#define I2C1_DMA_TX     STM32_DMA_STREAM_ID(1, 6)
#define I2C1_DMA_RX     STM32_DMA_STREAM_ID(1, 7)
#define I2C1_DMA_CHNL   0   // Dummy
#endif
#if I2C2_ENABLED
// ==== I2C2 ====
#define I2C2_DMA_TX     STM32_DMA_STREAM_ID(1, 6)
#define I2C2_DMA_RX     STM32_DMA_STREAM_ID(1, 7)
#define I2C2_DMA_CHNL   0   // Dummy
#endif

// ==== SPI2 ====
#define NPX_DMA         STM32_DMA_STREAM_ID(1, 5)//STM32_DMA1_STREAM5  // SPI2 TX (MOSI)
#define NPX_DMA_CHNL    0   // Dummy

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
