/*
 * PWMout.h
 *
 *  Created on: 17 февр. 2018 г.
 *      Author: Elessar
 */

#pragma once

#include "kl_lib.h"
#include "board.h"

#if 0
#define OutputRWM_Cnt   8

class PWMout_t {
private:
    PinOutputPWM_t LEDs[OutputRWM_Cnt] = {          // привязка каналов к физичесским выводам
            {LED1_PIN}, {LED2_PIN}, {LED3_PIN}, {LED4_PIN},
            {LED5_PIN}, {LED6_PIN}, {LED7_PIN}, {LED8_PIN},
    };
public:
    // Eternal
    void Init() {
        for(uint8_t i=0; i < OutputRWM_Cnt; i++) {
            LEDs[i].Init();
            LEDs[i].SetFrequencyHz(PWM_FrequencyHz);
        }
    }
    // Inner use
    uint8_t ICurrentIntensity[OutputRWM_Cnt] = {0};
    void ISetCurrentIntensity() {
        for(uint8_t i=0; i < OutputRWM_Cnt; i++) {
            LEDs[i].Set(ICurrentIntensity[i]);
        }
    }
};
#endif

