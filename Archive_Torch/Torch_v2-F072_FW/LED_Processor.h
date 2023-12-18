/*
 * LED_Processor.h
 *
 *  Created on: 10 ���. 2019 �.
 *      Author: Elessar
 */

#pragma once

#include "ws2812b_simple.h"
#include "board.h"
#include "MsgQ.h"
#include "LEDsConf.h"


union LedMsg_t {
    uint8_t ID;
    LedMsg_t& operator = (const LedMsg_t &Right) {
        ID = Right.ID;
        return *this;
    }
    LedMsg_t() : ID(0) {}
    LedMsg_t(uint8_t AID) : ID(AID) {}
} __attribute__((__packed__));

enum LedMsgID {
    evtIdLedProcessHandler = 1,
	evtIdLedPauseTimeOut,
};
extern EvtMsgQ_t<LedMsg_t, MAIN_EVT_Q_LEN> EvtQLed;

class TmrLed_t : private IrqHandler_t {
private:
    virtual_timer_t Tmr;
    void StartI() { chVTSetI(&Tmr, Period, TmrKLCallback, this); }  // Will be reset before start
    systime_t Period;
    LedMsgID EvtId;
    TmrKLType_t TmrType;
    void IIrqHandler();
public:
    void StartOrRestart() {
        chSysLock();
        StartI();
        chSysUnlock();
    }
    void StartOrRestart(systime_t NewPeriod) {
        chSysLock();
        Period = NewPeriod;
        StartI();
        chSysUnlock();
    }
    void StartIfNotRunning() {
        chSysLock();
        if(!chVTIsArmedI(&Tmr)) StartI();
        chSysUnlock();
    }
    void Stop() { chVTReset(&Tmr); }

    void SetNewPeriod_ms(uint32_t NewPeriod) { Period = MS2ST(NewPeriod); }
    void SetNewPeriod_s(uint32_t NewPeriod) { Period = S2ST(NewPeriod); }

    TmrLed_t(systime_t APeriod, LedMsgID AEvtId, TmrKLType_t AType) :
        Period(APeriod), EvtId(AEvtId), TmrType(AType) {}
    // Dummy period is set
    TmrLed_t(LedMsgID AEvtId, TmrKLType_t AType) :
            Period(S2ST(9)), EvtId(AEvtId), TmrType(AType) {}
};


#if Attenuations_EN
static uint8_t Attenuations(uint8_t ABrightness, uint8_t APercent) {
    if (APercent < 25)
        return ABrightness - (uint16_t)(ABrightness*APercent)/100;
    else if (APercent < 100)
        return ABrightness - (uint16_t)(ABrightness*APercent)/100 - 1;
    else
        return 0;
}
#else
#define Attenuations(brightness, percent)    (brightness)       // пустышка
#endif

enum LEDsProfile_t { prColor, prWhite, prEnd };

typedef union {
    uint16_t W;
    struct {
        uint16_t R, G, B;
    };
} Color16_t;
typedef union {
    uint8_t W;
    struct {
        uint8_t R, G, B;
    };
} Color8_t;

typedef
    struct {
        uint8_t *PCurrent_LUM;
        uint8_t Desired_LUM = 0;
        uint16_t CounterIntensity = 0;
        uint16_t StepIntensity = 0;
} ColorLED_t;

typedef
	struct {
		ColorLED_t R;
		ColorLED_t G;
		ColorLED_t B;
} Cluster_t;

extern IntelLeds_t LedWs;

typedef enum {cpR, cpG, cpB, cpW, cpRGB} ColorParams_t;
typedef enum {psDone = 0b001, psWork = 0b010, psReady = 0b100} ProcessStatus_t;


class LED_Processor_t {
private:
	TmrLed_t TmrProcessHandler { MS2ST(1), evtIdLedProcessHandler, tktPeriodic };
	TmrLed_t TmrPause { evtIdLedPauseTimeOut, tktOneShot };

    Cluster_t Cluster[LED_CNT];
    uint8_t Enabled_LEDs;
    Color8_t Color_min, Color_max;
    uint16_t ProcessTime_min, ProcessTime_max;
//    bool SettingsIncorrect = false;
    uint8_t Attenuation = 0;
    uint32_t Pause = 0;
    uint8_t Profile;

    void DoneSequence() { EvtQMain.SendNowOrExit(EvtMsg_t(evtIdLedsDone)); }
    void EndSequence() { EvtQMain.SendNowOrExit(EvtMsg_t(evtIdLedsEnd)); }

    uint16_t CalculateStepIntensity(uint8_t APCurrentVal, uint16_t ADesiredVal, uint16_t AProcessTime) {
        uint8_t Delta = ABS(ADesiredVal - APCurrentVal);
        if (AProcessTime >= Delta and Delta != 0)
            return AProcessTime/Delta;
        else return 0;
    }
    ProcessStatus_t ProcessHandler (uint8_t *APCurrent_LUM, uint8_t *APDesired_LUM, uint16_t *APCounterIntensity, uint16_t *APStepIntensity) {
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

public:
    void Start() { TmrProcessHandler.StartOrRestart(); }
    void Stop() {
//        TmrSemdLedData.Stop();
        TmrProcessHandler.Stop();
		TmrPause.Stop();
        for (uint8_t i=0; i<Enabled_LEDs; i++)
            LedWs.ICurrentClr[i] = sclBlack;
        LedWs.SetCurrentColors();
//        chThdSleepMilliseconds(100);
    }

    void SetProfile(LEDsProfile_t AProfile) {
        if (AProfile >= prEnd)
            Profile = 0;
        else
            Profile = AProfile;
    }
    uint8_t GetProfile() { return Profile; }
    void ProfToggle() {
        if (Profile < prEnd-1)
            Profile ++;
        else
            Profile = 0;
    }

    void SetColorByNumber(uint8_t AClusterNumber, ColorWS_t AColor, uint16_t AProcessTime);
    void SetClusterWhite(uint8_t ClusterNumber, uint16_t AIntensity, uint16_t ASpeed);
    void SetAllWhite(uint16_t AIntensity, uint16_t ASpeed, systime_t APause = ProcessTime_min_def);

    void SetColorInterval(ColorWS_t AColor_min, ColorWS_t AColor_max) {
        if (AColor_min.R <= AColor_max.R and AColor_min.G <= AColor_max.G and AColor_min.B <= AColor_max.B) {
//            SettingsIncorrect = false;
            Color_min.R = AColor_min.R;
            Color_min.G = AColor_min.G;
            Color_min.B = AColor_min.B;
            Color_max.R = AColor_max.R;
            Color_max.G = AColor_max.G;
            Color_max.B = AColor_max.B;
        }  else {
//            SettingsIncorrect = true;
            Printf("LED Color error: Min(%u, %u, %u) > Max(%u, %u, %u)\r", AColor_min.R, AColor_min.G, AColor_min.B, AColor_max.R, AColor_max.G, AColor_max.B);
        }
    }
    void GetColorInterval(ColorWS_t *PColor_min, ColorWS_t *PColor_max) {
        PColor_min->R = Color_min.R;
        PColor_min->G = Color_min.G;
        PColor_min->B = Color_min.B;
        PColor_max->R = Color_max.R;
        PColor_max->G = Color_max.G;
        PColor_max->B = Color_max.B;
    }
    void SetProcessTime(uint16_t AProcessTime_min, uint16_t AProcessTime_max) {
        if (AProcessTime_min <= AProcessTime_max) {
//            SettingsIncorrect = false;
            ProcessTime_min = AProcessTime_min;
            ProcessTime_max = AProcessTime_max;
        } else {
//            SettingsIncorrect = true;
            Printf("LED ProcessTime error: Min=%u > Max=%u\r", AProcessTime_min, AProcessTime_max);
        }
    }
    void GetProcessTime(uint16_t *PProcessTime_min, uint16_t *PProcessTime_max) {
    	*PProcessTime_min = ProcessTime_min;
    	*PProcessTime_max = ProcessTime_max;
    }
    void SetPause(systime_t APause) { TmrPause.StartOrRestart(MS2ST(ProcessTime_min+APause)); }

    void GenerateMinimumColors();
    void GanariteDistributedColor();
    void GenerateProcessTimes();
    void GeneratePause() { TmrPause.StartOrRestart( MS2ST(ProcessTime_min+Random::Generate(ProcessTime_min, ProcessTime_max)) ); }

    // Inner use
    thread_t *PThread;
    void Init(uint8_t AEnabled_LEDs = LED_CNT);
    void ITask();
};
extern LED_Processor_t LED_Processor;


