/*
 * board.h
 *
 *  Created on: 01.02.2017
 *      Author: Eless
 */

#ifndef BOARD_H_
#define BOARD_H_

// ==== General ====
#define BOARD_NAME          "WizardStaff"
#define APP_NAME            "Staff v.3"

// Default Settings
#define ON_DELAY_MS         2200
#define OFF_DELAY_MS        2500
#define AUTO_OFF_DELAY_S    300 // 5 min
//#define GestureTime_MS  700

// Backup Registers
#define CurrSetupNum_BKP    0

// MCU type as defined in the ST header.
#define STM32F072xB     // no matter, 8 or B

// Freq of external crystal if any. Leave it here even if not used.
#define CRYSTAL_FREQ_HZ         12000000

// Ch timer
#define STM32_ST_IRQ_PRIORITY   2
#define STM32_ST_USE_TIMER      2 //TIM2 (32 bit) or TIM14 (16 bit)
#define SYS_TIM_CLK             (Clk.APBFreqHz)

#define SIMPLESENSORS_ENABLED   true
#define BUTTONS_ENABLED         true
#define ADC_REQUIRED            true
#define I2C1_ENABLED            true
#define I2C2_ENABLED            false
#define I2C_USE_SEMAPHORE       false
#define USB_REQUIRED            true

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
#define PERIPHY_EN_PIN  GPIOB, 12, omOpenDrain
#define FAST_CHG_EN_PIN GPIOB, 13, omPushPull
#define BATT_MEAS_EN_PIN GPIOB, 11, omOpenDrain

// Vibro
#define VIBRO_TOP       100
#define VIBRO_PIN       { GPIOB, 14, TIM15, 1, invNotInverted, omPushPull, VIBRO_TOP }

// Fan
#define FAN_TOP         1000
#define FAN_PIN         { GPIOA, 3, TIM15, 2, invNotInverted, omPushPull, FAN_TOP }

// Heater
#define HEATER_TOP      1000
#define HEATER_PIN      { GPIOB, 8, TIM16, 1, invNotInverted, omPushPull, HEATER_TOP }

// Sensors
#define USER_PIN        GPIOB, 1, pudNone //pudPullDown
#define IS_CHARGING_PIN GPIOF, 0, pudPullDown
// AT42QT1011
#define TOUCH1_PIN      GPIOC, 14, pudNone
#define TOUCH2_PIN      GPIOB, 10, pudNone
#define TOUCH1_RST_PIN  GPIOC, 15, omPushPull

// LEDs
#define READY_LED_PIN	GPIOF, 1, omPushPull
#define LUMOS_PWM_PIN   { GPIOA, 8, TIM1, 1, invNotInverted, omPushPull, 255 }

// WS2812 Neopixel LEDs
#define NPX_LED_CNT     50
#define NPX_SPI         SPI2
#define NPX_DATA_PIN    GPIOB, 15, AF0

// Radio: SPI, PGpio, Sck, Miso, Mosi, Cs, Gdo0
#define CC_Setup        SPI1, GPIOB, 3,4,5, GPIOB,9, GPIOA,15
//#define CC_Channel      0

// Accelerometer
#define LIS3D_I2C       i2c1
#define ACC_INT_PIN     GPIOA, 2, pudPullDown // and ACG_INT
// Magnetometer
#define LIS3M_I2C       i2c1
#define MAGN_INT_PIN    GPIOB, 2, pudPullDown
// ACG
#define ACG_IRQ_PIN     ACC_INT_PIN
#define ACG_CS_PIN      GPIOA, 4
#define ACG_SCK_PIN     GPIOA, 5, omPushPull, pudNone, AF0
#define ACG_MISO_PIN    GPIOA, 6, omPushPull, pudNone, AF0
#define ACG_MOSI_PIN    GPIOA, 7, omPushPull, pudNone, AF0
#define ACG_SPI         SPI1

// Debug UART
#define UART_GPIO       GPIOA
#define UART_TX_PIN     9
#define UART_RX_PIN     10
#define CMD_UART        USART1

// I2C
#define I2C1_GPIO       GPIOB
#define I2C1_SCL        6
#define I2C1_SDA        7
// I2C Alternate Function
#define I2C_AF          AF1

// USB
#define USB_DM          GPIOA, 11
#define USB_DP          GPIOA, 12
#define USB_CONN_PIN    USB_WKUP_PIN

#endif // GPIO

#if 1 // ========================== Timer ======================================
#define ADC_TIM         TIM3 // Supported: TIM1, TIM2, TIM3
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
// ADC channels (GPIO, Pin, Channel)
#define ADC_BATT_PIN        GPIOA, 1, 1    // Battery measurement
#define ADC_PWR_PIN         GPIOB, 0, 8    // Power measurement
#define ADC_RAND_PIN        GPIOB, 1, 9    // Antenna for Random generation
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
#define UART_DMA_TX     STM32_DMA_STREAM_ID(1, 2) // 2 or 4
#define UART_DMA_RX     STM32_DMA_STREAM_ID(1, 3) // 3 or 5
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

#endif // BOARD_H_
