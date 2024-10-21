/*
 * SnsPins.h
 *
 *  Created on: 17 ���. 2015 �.
 *      Author: Kreyl
 */

/* ================ Documentation =================
 * There are several (may be 1) groups of sensors (say, buttons and USB connection).
 *
 */

#pragma once

#include "SimpleSensors.h"
#include "board.h"

#ifndef SIMPLESENSORS_ENABLED
#define SIMPLESENSORS_ENABLED   FALSE
#endif

#if SIMPLESENSORS_ENABLED
#define SNS_POLL_PERIOD_MS      72

// Button handler
extern void ProcessButtons(PinSnsState_t *PState, uint32_t Len);
// Sensors handler
extern void ProcessUsbConnect(PinSnsState_t *PState, uint32_t Len);
extern void ProcessCharging(PinSnsState_t *PState, uint32_t Len);

#define BUTTONS_CNT     1

typedef enum {
    Touch1 = 0,
//    Touch2,
} BtnsID_t;

const PinSns_t PinSns[] = {
        // Buttons
        {TOUCH1_PIN, ProcessButtons},
//        {TOUCH2_PIN, ProcessButtons},
        // USB
        {USB_CONN_PIN, ProcessUsbConnect},
        // Charging
        {IS_CHARGING_PIN, ProcessCharging}
};
#define PIN_SNS_CNT     countof(PinSns)

#endif  // if enabled
