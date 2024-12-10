/*
 * LED_Processor.h
 *
 *  Created on: 10 ���. 2019 �.
 *      Author: Elessar
 */

#ifndef LED_PROCESSOR_H_
#define LED_PROCESSOR_H_

#include "LED_Config.h"
#include "MsgQ.h"
#include "ws2812b.h"
#include "board.h"
#include "Settings.h"

#define Attenuations_EN true
//#define LED_TASK_POLLING_MS    10
#define LED_SEND_DATA_INTERVAL_MS    50

#if Attenuations_EN
static uint8_t Attenuations(uint8_t ABrightness, uint8_t APercent) {
    if (ABrightness == 0) return 0;
    if (APercent < 25)
        return ABrightness - (uint16_t)(ABrightness*APercent)/(100);
    else if (APercent < 100)
        return ABrightness - (uint16_t)(ABrightness*APercent)/100 - 1;
    else
        return 0;
}
#else
#define Attenuations(brightness, percent)    (brightness)       // Dummy
#endif
uint32_t ExcludingRandom(uint32_t ALowInclusive, uint32_t AHighInclusive, uint32_t AExcludingInclusive);

enum LEDsProfile_t { prWhite, prColor, prEnd };

typedef union {
    uint32_t DWord32;
    struct {
        uint16_t R, G, B;
    };
} Color16_t;
typedef union {
    uint32_t DWord32;
    struct {
        uint8_t R, G, B;
    };
} Color8_t;

typedef
    struct {
        uint8_t *PCurrent_LUM;
        uint8_t  Desired_LUM = 0;
        uint16_t CounterIntensity = 0;
        uint16_t StepIntensity = 0;
} ColorLED_t;

typedef
    struct {
        ColorLED_t R;
        ColorLED_t G;
        ColorLED_t B;
    } Cluster_t;


//typedef enum {cpR, cpG, cpB, cpW, cpRGB} ColorParams_t;
typedef enum {psDone = 0b001, psWork = 0b010, psReady = 0b100} LEDProcessStatus_t;


class Backlight_t;

class LED_Processor_t {
    friend class Backlight_t;
private:
    Cluster_t Cluster[NPX_LED_CNT];
    virtual_timer_t TmrSemdLedData;
    uint8_t Enabled_LEDs = NPX_LED_CNT;
    uint8_t Attenuation = 0;
    Color8_t CurrNum, PrevNum;  // Current Number & Previous Number
    uint8_t Profile = prColor;
    bool IsEnabled = false;
    void IEndSequence() {
        EvtMsg_t Msg(evtIdAllLedsDone);
        EvtQMain.SendNowOrExitI(Msg);
    }

    uint16_t CalculateStepIntensity(uint8_t APCurrentVal, uint8_t ADesiredVal, uint16_t AProcessTime) {
        uint16_t Delta = ABS(ADesiredVal - APCurrentVal);
        if (AProcessTime >= Delta and Delta != 0)
            return AProcessTime/Delta;
        else return 0;
    }

    LEDProcessStatus_t LEDProcessHandler (uint8_t *APCurrent_LUM, uint8_t *APDesired_LUM, uint16_t *APCounterIntensity, uint16_t *APStepIntensity) {
        if (*APCurrent_LUM != *APDesired_LUM) {
            if (*APCounterIntensity == 0) {
                *APCounterIntensity = *APStepIntensity;
                if (*APCurrent_LUM < *APDesired_LUM)
                    (*APCurrent_LUM) ++;
                else
                    (*APCurrent_LUM) --;
                return psReady;
            } else {
                (*APCounterIntensity) --;
                return psWork;
            }
        }
        return psDone;
    }
    void SetByNumber(uint8_t AClusterNumber, Color_t AColor, uint16_t AProcessTime) {
        Cluster[AClusterNumber].R.Desired_LUM = Attenuations(AColor.R, Attenuation);
        Cluster[AClusterNumber].G.Desired_LUM = Attenuations(AColor.G, Attenuation);
        Cluster[AClusterNumber].B.Desired_LUM = Attenuations(AColor.B, Attenuation);

        Cluster[AClusterNumber].R.StepIntensity = CalculateStepIntensity(*Cluster[AClusterNumber].R.PCurrent_LUM, Cluster[AClusterNumber].R.Desired_LUM, AProcessTime);
        Cluster[AClusterNumber].G.StepIntensity = CalculateStepIntensity(*Cluster[AClusterNumber].G.PCurrent_LUM, Cluster[AClusterNumber].G.Desired_LUM, AProcessTime);
        Cluster[AClusterNumber].B.StepIntensity = CalculateStepIntensity(*Cluster[AClusterNumber].B.PCurrent_LUM, Cluster[AClusterNumber].B.Desired_LUM, AProcessTime);
//        Printf("Cluster[%u]: R=%u, G=%u, B=%u\r", AClusterNumber, Cluster[AClusterNumber].R.Desired_LUM, Cluster[AClusterNumber].G.Desired_LUM, Cluster[AClusterNumber].B.Desired_LUM);
//        Printf("Cluster[%u]: R=%u/s=%u,%tG=%u/s=%u,%tB=%u/s=%u\r", AClusterNumber,
//                Cluster[AClusterNumber].R.Desired_LUM, Cluster[AClusterNumber].R.StepIntensity,
//                Cluster[AClusterNumber].G.Desired_LUM, Cluster[AClusterNumber].G.StepIntensity,
//                Cluster[AClusterNumber].B.Desired_LUM, Cluster[AClusterNumber].B.StepIntensity);
    }

public:
    void Start() { IsEnabled = true; }
    void Stop();
    void Reinit();

    void SetProfile(LEDsProfile_t AProfile) { Profile = AProfile; }
    uint8_t GetProfile() { return Profile; }
    void ProfToggle() {
        if (Profile < prEnd-1)
            Profile ++;
        else
            Profile = 0;
    }

    void SetAttenuation(uint8_t APercent) {
        if (APercent > 100) Attenuation = 100;
        else Attenuation = APercent;
    }
    void SetClusterByNumber(uint8_t AClusterNumber, Color_t AColor, uint16_t AProcessTime);
    void SetClusterWhite(uint8_t AClusterNumber, uint8_t ALuminance, uint16_t AProcessTime);
    void SetAllWhite(uint8_t ALuminance, uint16_t AProcessTime, uint32_t APause = 0);
    void SetAllColor(Color_t AColor, uint16_t AProcessTime, uint32_t APause = 0);

    // Inner use
    void Init(uint8_t AEnabled_LEDs);
    void ITask();
//    void NpxLedTickI();
};
extern LED_Processor_t LED_Processor;



class Backlight_t {
private:
    uint8_t SartNumber, EndNumber;
    Color_t Color_min, Color_max;
    uint16_t ProcessTime_min, ProcessTime_max;
    bool SettingsIncorrect = false;
public:
    void SetLEDsNumbers(uint8_t ASartNumber, uint8_t ALedQuantity) {
        if (ALedQuantity > 0) {
            SettingsIncorrect = false;
            SartNumber = ASartNumber;
            EndNumber = ASartNumber+ALedQuantity;
        } else {
            SettingsIncorrect = true;
            Printf("LED Number error (Led​Cnt=0)\r");
        }
    }
    void SetSettings(StaffSettings_t &ASettings) {
        chSysLock();
        SettingsIncorrect = false;
        Color_min.R = ASettings.ClrMin.R;
        Color_min.G = ASettings.ClrMin.G;
        Color_min.B = ASettings.ClrMin.B;
        Color_max.R = ASettings.ClrMax.R;
        Color_max.G = ASettings.ClrMax.G;
        Color_max.B = ASettings.ClrMax.B;
        ProcessTime_min = ASettings.ProcTimeMin;
        ProcessTime_max = ASettings.ProcTimeMax;
        chSysUnlock();
        Printf("LED ProcessTime: Min=%u > Max=%u\r", ProcessTime_min, ProcessTime_max);
    }
    void SetColorInterval(Color_t AColor_min, Color_t AColor_max) {
        if (AColor_min.R <= AColor_max.R and AColor_min.G <= AColor_max.G and AColor_min.B <= AColor_max.B) {
            SettingsIncorrect = false;
            Color_min = AColor_min;
            Color_max = AColor_max;
        }  else {
            SettingsIncorrect = true;
            Printf("LED Color error: Min(%u, %u, %u) > Max(%u, %u, %u)\r", AColor_min.R, AColor_min.G, AColor_min.B, AColor_max.R, AColor_max.G, AColor_max.B);
        }
    }
    void GetColorInterval(Color_t *PColor_min, Color_t *PColor_max) {
        *PColor_min = Color_min;
        *PColor_max = Color_max;
    }
    void SetProcessTime(uint16_t AProcessTime_min, uint16_t AProcessTime_max) {
        if (AProcessTime_min <= AProcessTime_max) {
            SettingsIncorrect = false;
            ProcessTime_min = AProcessTime_min;
            ProcessTime_max = AProcessTime_max;
        } else {
            SettingsIncorrect = true;
            Printf("LED ProcessTime error: Min=%u > Max=%u\r", AProcessTime_min, AProcessTime_max);
        }
    }
    void GetProcessTime(uint16_t *PProcessTime_min, uint16_t *PProcessTime_max) {
        *PProcessTime_min = ProcessTime_min;
        *PProcessTime_max = ProcessTime_max;
    }

    void SetColorForAll(Color_t AColor) {
        if (!SettingsIncorrect) {
            for (uint8_t i=SartNumber; i<EndNumber; i++) {
                LED_Processor.Cluster[i].R.Desired_LUM = Attenuations(AColor.R, LED_Processor.Attenuation);
                LED_Processor.Cluster[i].G.Desired_LUM = Attenuations(AColor.G, LED_Processor.Attenuation);
                LED_Processor.Cluster[i].B.Desired_LUM = Attenuations(AColor.B, LED_Processor.Attenuation);
               }
        }
    }
    void SetColorByNumber(Color_t AColor, uint8_t AClusterNumber) {
        if (!SettingsIncorrect) {
            LED_Processor.Cluster[AClusterNumber].R.Desired_LUM = Attenuations(AColor.R, LED_Processor.Attenuation);
            LED_Processor.Cluster[AClusterNumber].G.Desired_LUM = Attenuations(AColor.G, LED_Processor.Attenuation);
            LED_Processor.Cluster[AClusterNumber].B.Desired_LUM = Attenuations(AColor.B, LED_Processor.Attenuation);
        }
    }
    void GenerateColorByNumber(uint8_t AClusterNumber) {
        if (!SettingsIncorrect) {
            LED_Processor.Cluster[AClusterNumber].R.Desired_LUM = Attenuations(Random::Generate(Color_min.R, Color_max.R), LED_Processor.Attenuation);
            LED_Processor.Cluster[AClusterNumber].G.Desired_LUM = Attenuations(Random::Generate(Color_min.G, Color_max.G), LED_Processor.Attenuation);
            LED_Processor.Cluster[AClusterNumber].B.Desired_LUM = Attenuations(Random::Generate(Color_min.B, Color_max.B), LED_Processor.Attenuation);
//            Printf("Generate: R[%u]=%u\r", AClusterNumber, LED_Processor.Cluster[AClusterNumber].R.Desired_LUM);
        }
    }

    void GenerateColorForAll() {
        for (uint8_t i=SartNumber; i<EndNumber; i++)
            GenerateColorByNumber(i);
    }
    void GenerateMinimumColorForAll() {
        Color_t NewColor;
        for (uint8_t i=SartNumber; i<EndNumber; i++) {
            NewColor.R = Attenuations(Random::Generate(0, Color_min.R), LED_Processor.Attenuation);
            NewColor.G = Attenuations(Random::Generate(0, Color_min.G), LED_Processor.Attenuation);
            NewColor.B = Attenuations(Random::Generate(0, Color_min.B), LED_Processor.Attenuation);
            SetColorByNumber(NewColor, i);
        }
    }
//    void GanariteSingleColor() {
//        static uint8_t CurrNum;
//        uint8_t PrevNum = CurrNum;
//        static uint8_t CurrNum = ExcludingRandom(SartNumber, EndNumber-1, PrevNum);
//        GenerateColorByNumber(CurrNum);
//        GenerateProcessTimeByNumber(CurrNum);
//
//    }
    void GanarateDistributedColor() {
        if (!SettingsIncorrect) {
            static Color8_t CurrNum;  // Current Number & Previous Number
            Color8_t PrevNum = CurrNum;
            CurrNum.R = ExcludingRandom(SartNumber, EndNumber-1, PrevNum.R);
            CurrNum.G = ExcludingRandom(SartNumber, EndNumber-1, PrevNum.G);
            CurrNum.B = ExcludingRandom(SartNumber, EndNumber-1, PrevNum.B);

            LED_Processor.Cluster[PrevNum.R].R.Desired_LUM = 0;
            LED_Processor.Cluster[PrevNum.G].G.Desired_LUM = 0;
            LED_Processor.Cluster[PrevNum.B].B.Desired_LUM = 0;

            LED_Processor.Cluster[CurrNum.R].R.Desired_LUM = Attenuations(Random::Generate(Color_min.R, Color_max.R), LED_Processor.Attenuation);
            LED_Processor.Cluster[CurrNum.G].G.Desired_LUM = Attenuations(Random::Generate(Color_min.G, Color_max.G), LED_Processor.Attenuation);
            LED_Processor.Cluster[CurrNum.B].B.Desired_LUM = Attenuations(Random::Generate(Color_min.B, Color_max.B), LED_Processor.Attenuation);

            LED_Processor.Cluster[CurrNum.R].R.StepIntensity = LED_Processor.CalculateStepIntensity(*LED_Processor.Cluster[CurrNum.R].R.PCurrent_LUM, LED_Processor.Cluster[CurrNum.R].R.Desired_LUM, Random::Generate(ProcessTime_min, ProcessTime_max));
            LED_Processor.Cluster[CurrNum.G].G.StepIntensity = LED_Processor.CalculateStepIntensity(*LED_Processor.Cluster[CurrNum.G].G.PCurrent_LUM, LED_Processor.Cluster[CurrNum.G].G.Desired_LUM, Random::Generate(ProcessTime_min, ProcessTime_max));
            LED_Processor.Cluster[CurrNum.B].B.StepIntensity = LED_Processor.CalculateStepIntensity(*LED_Processor.Cluster[CurrNum.B].B.PCurrent_LUM, LED_Processor.Cluster[CurrNum.B].B.Desired_LUM, Random::Generate(ProcessTime_min, ProcessTime_max));
//                PrintfNow("DesiredClrPrev R%u G%u B%u\r", DesiredClr[PrevNum.R].R, DesiredClr[PrevNum.G].G, DesiredClr[PrevNum.B].B);
//            Printf("DesiredClr R%u G%u B%u\r", LED_Processor.Cluster[CurrNum.R].R.Desired_LUM, LED_Processor.Cluster[CurrNum.G].G.Desired_LUM, LED_Processor.Cluster[CurrNum.B].B.Desired_LUM);
//                Uart.PrintfNow("StepIntensity R%u G%u B%u\r", StepIntensity[CurrNum.R].R, StepIntensity[CurrNum.G].G, StepIntensity[CurrNum.B].B);
//                Uart.PrintfNow("  IntensProcT R%u G%u B%u\r", StepIntensity[CurrNum.R].R*DesiredClr[CurrNum.R].R, StepIntensity[CurrNum.G].G*DesiredClr[CurrNum.G].G, StepIntensity[CurrNum.B].B*DesiredClr[CurrNum.B].B);
        }
    }

    void GenerateProcessTimeByNumber(uint8_t AClusterNumber) {
        if (!SettingsIncorrect) {
            uint16_t ProcessTime_MS = Random::Generate(ProcessTime_min, ProcessTime_max);
            LED_Processor.Cluster[AClusterNumber].R.StepIntensity = LED_Processor.CalculateStepIntensity(*LED_Processor.Cluster[AClusterNumber].R.PCurrent_LUM, LED_Processor.Cluster[AClusterNumber].R.Desired_LUM, ProcessTime_MS);
            LED_Processor.Cluster[AClusterNumber].G.StepIntensity = LED_Processor.CalculateStepIntensity(*LED_Processor.Cluster[AClusterNumber].G.PCurrent_LUM, LED_Processor.Cluster[AClusterNumber].G.Desired_LUM, ProcessTime_MS);
            LED_Processor.Cluster[AClusterNumber].B.StepIntensity = LED_Processor.CalculateStepIntensity(*LED_Processor.Cluster[AClusterNumber].B.PCurrent_LUM, LED_Processor.Cluster[AClusterNumber].B.Desired_LUM, ProcessTime_MS);
//            Printf("StepIntensity=%u %u %u %u\r", LED_Processor.Cluster[AClusterNumber].R.StepIntensity, *LED_Processor.Cluster[AClusterNumber].R.PCurrent_LUM, LED_Processor.Cluster[AClusterNumber].R.Desired_LUM, ProcessTime_MS);
        }
    }
    void GenerateProcessTimes() {
        for (uint8_t i=SartNumber; i<EndNumber; i++)
            GenerateProcessTimeByNumber(i);
    }
};

#endif // LED_PROCESSOR_H_
