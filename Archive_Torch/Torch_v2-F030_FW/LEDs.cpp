/*
 * LEDs.cpp
 *
 *  Created on: 26 мая 2017 г.
 *      Author: Elessar
 */

#include "LEDs.h"

IntelLeds_t LedWs;
//PWMout_t PWMout;

uint32_t ExcludingRandom(uint32_t ALowInclusive, uint32_t AHighInclusive, uint32_t AExcludingInclusive) {
    uint32_t Result = ALowInclusive;
    if (AHighInclusive-ALowInclusive == 1 and AExcludingInclusive == ALowInclusive)
        Result = AHighInclusive;
    else if (AHighInclusive-ALowInclusive > 1)
        do {
            Result = Random(ALowInclusive, AHighInclusive);
        } while (Result == AExcludingInclusive);
    return Result;
}


void LEDs_t::Init() {
#if defined Torch_Color
    LedWs.Init();
    PCurrentClr = &LedWs.ICurrentClr[0].R;
    Intensity_MIN.R = MINintensityR;
    Intensity_MIN.G = MINintensityG;
    Intensity_MIN.B = MINintensityB;
    Intensity_MAX.R = MAXintensityR;
    Intensity_MAX.G = MAXintensityG;
    Intensity_MAX.B = MAXintensityB;
#elif defined Torch_White
    PWMout.Init();
    PCurrentClr = &PWMout.ICurrentIntensity[0];
    Intensity_MIN.W = MINintensity;
    Intensity_MAX.W = MAXintensity;
#endif
    PDesiredClr = &DesiredClr[0].R;
    PPauseCounter = &PauseCounter[0].R;
    PIntensityCounter = &IntensityCounter[0].R;
    PStepIntensity = &StepIntensity[0].R;
}

// ==== Process sequence ====
void LEDs_t::IProcessSequenceI() {
    chVTSetI(&ITmr, MS2ST(1), TmrKLCallback, this);
    bool UpdData = false;

    for (uint8_t i=0; i<Channels_CNT; i++) {
        if (PCurrentClr[i] != PDesiredClr[i]) {
            if (PIntensityCounter[i] == 0) {
                PIntensityCounter[i] = PStepIntensity[i];
                if (PCurrentClr[i] < PDesiredClr[i])
                    PCurrentClr[i] ++;
                else
                    PCurrentClr[i] --;
                UpdData = true;
            } else
                PIntensityCounter[i] --;
        } else if (PPauseCounter[i] != 0) {
            PPauseCounter[i] --;
//            Uart.PrintfI("PPC[%u] = %u\r", i, PPauseCounter[i]);
//            Uart.PrintfI("R%u=%u G%u=%u B%u=%u\r", i, PauseCounter[CurrNum.R].R,CurrNum.R, PauseCounter[CurrNum.G].G,CurrNum.G, PauseCounter[CurrNum.B].B,CurrNum.B);
            if ( (PauseCounter[CurrNum.R].R+PauseCounter[CurrNum.G].G+PauseCounter[CurrNum.B].B)==0 )
                IEndSequence();
        }
    }
    if (UpdData)
#if defined Torch_Color
        LedWs.ISetCurrentColors();
#elif defined Torch_White
        PWMout.ISetCurrentIntensity();
#endif
}

void LEDs_t::GenerationParam() {
//    Uart.Printf("GenerationParam\r");
    chSysLock();
    PrevNum = CurrNum;
#if defined Torch_Color
    uint16_t Val;
    switch(Profile) {
        case prWhite:
            CurrNum.WhiteCh = ExcludingRandom(0, LED_CNT-1, PrevNum.WhiteCh);
            Val = Attenuations(Intensity_MIN.R, Attenuation.W);
            DesiredClr[PrevNum.WhiteCh].R = Val;
            DesiredClr[PrevNum.WhiteCh].G = Val;
            DesiredClr[PrevNum.WhiteCh].B = Val;

            Val = Attenuations(Random(Intensity_MIN.R, Intensity_MAX.WhiteCh), Attenuation.W);
            DesiredClr[CurrNum.WhiteCh].R = Val;
            DesiredClr[CurrNum.WhiteCh].G = Val;
            DesiredClr[CurrNum.WhiteCh].B = Val;

            Val = CalculateStepIntensity(LedWs.ICurrentClr[CurrNum.WhiteCh].WhiteCh, Val, Random(MINproc_time, MAXproc_time));
            StepIntensity[CurrNum.WhiteCh].R = Val;
            StepIntensity[CurrNum.WhiteCh].G = Val;
            StepIntensity[CurrNum.WhiteCh].B = Val;

            Val = Random(MINpause, MAXpause);
            PauseCounter[CurrNum.WhiteCh].R = Val;
            PauseCounter[CurrNum.WhiteCh].G = Val;
            PauseCounter[CurrNum.WhiteCh].B = Val;
            break;
        case prColor:
            CurrNum.R = ExcludingRandom(0, LED_CNT-1, PrevNum.R);
            CurrNum.G = ExcludingRandom(0, LED_CNT-1, PrevNum.G);
            CurrNum.B = ExcludingRandom(0, LED_CNT-1, PrevNum.B);

            DesiredClr[PrevNum.R].R = Attenuations(Intensity_MIN.R, Attenuation.R);
            DesiredClr[PrevNum.G].G = Attenuations(Intensity_MIN.G, Attenuation.G);
            DesiredClr[PrevNum.B].B = Attenuations(Intensity_MIN.B, Attenuation.B);
//            Uart.PrintfNow("DesiredClrPrev_R %u Intensity %u Attenuation %u\r", DesiredClr[PrevNum.R].R, Intensity_MIN.R, Attenuation.R);

            DesiredClr[CurrNum.R].R = Attenuations(Random(Intensity_MIN.R, Intensity_MAX.R), Attenuation.R);
            DesiredClr[CurrNum.G].G = Attenuations(Random(Intensity_MIN.G, Intensity_MAX.G), Attenuation.G);
            DesiredClr[CurrNum.B].B = Attenuations(Random(Intensity_MIN.B, Intensity_MAX.B), Attenuation.B);

            StepIntensity[CurrNum.R].R = CalculateStepIntensity(LedWs.ICurrentClr[CurrNum.R].R, DesiredClr[CurrNum.R].R, Random(MINproc_time, MAXproc_time));
            StepIntensity[CurrNum.G].G = CalculateStepIntensity(LedWs.ICurrentClr[CurrNum.G].G, DesiredClr[CurrNum.G].G, Random(MINproc_time, MAXproc_time));
            StepIntensity[CurrNum.B].B = CalculateStepIntensity(LedWs.ICurrentClr[CurrNum.B].B, DesiredClr[CurrNum.B].B, Random(MINproc_time, MAXproc_time));
//            Uart.PrintfNow("DesiredClrPrev R%u G%u B%u\r", DesiredClr[PrevNum.R].R, DesiredClr[PrevNum.G].G, DesiredClr[PrevNum.B].B);
//            Uart.PrintfNow("DesiredClr R%u G%u B%u\r", DesiredClr[CurrNum.R].R, DesiredClr[CurrNum.G].G, DesiredClr[CurrNum.B].B);
//            Uart.PrintfNow("StepIntensity R%u G%u B%u\r", StepIntensity[CurrNum.R].R, StepIntensity[CurrNum.G].G, StepIntensity[CurrNum.B].B);
//            Uart.PrintfNow("  IntensProcT R%u G%u B%u\r", StepIntensity[CurrNum.R].R*DesiredClr[CurrNum.R].R, StepIntensity[CurrNum.G].G*DesiredClr[CurrNum.G].G, StepIntensity[CurrNum.B].B*DesiredClr[CurrNum.B].B);

            PauseCounter[CurrNum.R].R = Random(MINpause, MAXpause);
            PauseCounter[CurrNum.G].G = Random(MINpause, MAXpause);
            PauseCounter[CurrNum.B].B = Random(MINpause, MAXpause);
            break;
        default: break;
    }
#elif defined Torch_White
    CurrNum.WhiteCh = ExcludingRandom(0, LED_CNT-1, PrevNum.WhiteCh);
    PDesiredClr[PrevNum.WhiteCh] = Attenuations(Intensity_MIN.WhiteCh, Attenuation.WhiteCh);
    PDesiredClr[CurrNum.WhiteCh] = Attenuations(Random(Intensity_MIN.WhiteCh, Intensity_MAX.WhiteCh), Attenuation.WhiteCh);
    PStepIntensity[CurrNum.WhiteCh] = CalculateStepIntensity(PCurrentClr[CurrNum.WhiteCh], PDesiredClr[CurrNum.WhiteCh], Random(MINproc_time, MAXproc_time));
    PPauseCounter[CurrNum.WhiteCh] = Random(MINpause, MAXpause);
//    Uart.PrintfNow("DesiredClr %u\r", PDesiredClr[CurrNum.WhiteCh]);
#endif
    chSysUnlock();
//    Uart.Printf("PrevNum.R: %u, CurrNum.R: %u\r", PrevNum.WhiteCh, CurrNum.WhiteCh);
}

void LEDs_t::SetAll(uint16_t AIntensity, uint16_t AProcessTime, uint16_t APause) {
    chSysLock();
    for (uint8_t i=0; i<Channels_CNT; i++) {
        PDesiredClr[i] = AIntensity;
        PStepIntensity[i] = CalculateStepIntensity(PCurrentClr[i], AIntensity, AProcessTime);
//        Uart.PrintfNow("StepIntensity[%u]: %u\r", i, PStepIntensity[i]);
        PPauseCounter[i] = APause;
    }
    chSysUnlock();
}

void LEDs_t::SetByChannelNumber(uint16_t AIntensity, uint16_t AProcessTime, uint16_t APause, uint8_t ANumber) {
    chSysLock();
    PDesiredClr[ANumber] = AIntensity;
    PStepIntensity[ANumber] = CalculateStepIntensity(PCurrentClr[ANumber], AIntensity, AProcessTime);
    PPauseCounter[ANumber] = APause;
    chSysUnlock();
}
