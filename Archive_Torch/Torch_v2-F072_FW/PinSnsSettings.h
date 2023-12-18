/*
 * PinSnsSettings.h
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

#ifndef SIMPLESENSORS_ENABLED
#define SIMPLESENSORS_ENABLED   FALSE
#endif

#if SIMPLESENSORS_ENABLED
#define SNS_POLL_PERIOD_MS      72

// Button handler
extern void ProcessButtons(PinSnsState_t *PState, uint32_t Len);
// Sensors handler
extern void ProcessUsbConnect(PinSnsState_t *PState, uint32_t Len);

#define BUTTONS_CNT     1

typedef enum {
	Touch = 0,
} BtnsID_t;

const PinSns_t PinSns[] = {
        // Buttons
        {AT_out_PIN, ProcessButtons},
        // USB
        {SNS_5V_PIN, ProcessUsbConnect},
};
#define PIN_SNS_CNT     countof(PinSns)

#endif  // if enabled
