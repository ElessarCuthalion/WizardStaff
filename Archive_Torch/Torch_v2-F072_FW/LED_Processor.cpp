/*
 * LED_Processor.cpp
 *
 *  Created on: 10 ���. 2019 �.
 *      Author: Elessar
 */

#include "LED_Processor.h"


static const NeopixelParams_t NpxParams {NPX_SPI, NPX_DATA_PIN, NPX_DMA, NPX_DMA_MODE(NPX_DMA_CHNL)};
Neopixels_t NpxLEDs{&NpxParams};

// ==== Messages ====
enum BklightMsgID {
    evtBklightIdNone = 0, // Always
    evtBklightIdTask,
    evtBklightIdSendData,
};
struct BklightMsg_t {
    BklightMsgID ID;
    BklightMsg_t() : ID((BklightMsgID)0) {}
    BklightMsg_t(BklightMsgID AID) : ID(AID) {}
    BklightMsg_t& operator = (const BklightMsg_t &Right) {
        ID = Right.ID;
        return *this;
    }
} __attribute__((__packed__));
static EvtMsgQ_t<BklightMsg_t, MAIN_EVT_Q_LEN> EvtQBacklight;

// ==== Callbacks ====
static void INpxLedTmrCallback(void *p) {
    chSysLockFromISR();
    ((LED_Processor_t*)p)->NpxLedTickI();
    chSysUnlockFromISR();
}
static void ISemdLedDataCallback(void *p) {
    chSysLockFromISR();
    EvtQBacklight.SendNowOrExitI(BklightMsg_t(evtBklightIdSendData));
    chSysUnlockFromISR();
}

uint32_t ExcludingRandom(uint32_t ALowInclusive, uint32_t AHighInclusive, uint32_t AExcludingInclusive) {
    uint32_t Result = ALowInclusive;
    if (AHighInclusive-ALowInclusive == 1 and AExcludingInclusive == ALowInclusive)
        Result = AHighInclusive;
    else if (AHighInclusive-ALowInclusive > 1)
        do {
            Result = Random::Generate(ALowInclusive, AHighInclusive);
        } while (Result == AExcludingInclusive);
    return Result;
}

// =========================== Implementation ==================================
static THD_WORKING_AREA(waBacklightThread, 2048);
__noreturn
static void BacklightThread(void *arg) {
    chRegSetThreadName("Backlight");
    while(true) LED_Processor.ITask();
}

void LED_Processor_t::NpxLedTickI() {
    chVTSetI(&ITmrNpxLedTask, MS2ST(LED_TASK_POLLING_MS), INpxLedTmrCallback, this);
    EvtQBacklight.SendNowOrExitI(BklightMsg_t(evtBklightIdTask));
}

void LED_Processor_t::ITask() {
    BklightMsg_t Msg = EvtQBacklight.Fetch(TIME_INFINITE);
    switch(Msg.ID) {
        case evtBklightIdTask: {
            chSysLock();
            uint8_t Status = 0;
            for (uint8_t i=0; i<Enabled_LEDs; i++) {
                uint8_t CurrentStatus = 0;
                CurrentStatus |= LEDProcessHandler(Cluster[i].R.PCurrent_LUM, &Cluster[i].R.Desired_LUM, &Cluster[i].R.CounterIntensity, &Cluster[i].R.StepIntensity);
                CurrentStatus |= LEDProcessHandler(Cluster[i].G.PCurrent_LUM, &Cluster[i].G.Desired_LUM, &Cluster[i].G.CounterIntensity, &Cluster[i].G.StepIntensity);
                CurrentStatus |= LEDProcessHandler(Cluster[i].B.PCurrent_LUM, &Cluster[i].B.Desired_LUM, &Cluster[i].B.CounterIntensity, &Cluster[i].B.StepIntensity);
                Status |= CurrentStatus;
            }
            if (Status & psReady) { // если значение на хотя-бы одном из клестеров изменилось
                if(!chVTIsArmedI(&TmrSemdLedData))
                    chVTSetI(&TmrSemdLedData, MS2ST(LED_SEND_DATA_INTERVAL_MS), ISemdLedDataCallback, this);    // обновляем данные на свеодиодах не чаще чем раз в 50mS
            }
            if (Status == psDone) { // если текущая и заданная яркости всех клестеров сравнялись
                IEndSequence();
                chVTResetI(&ITmrNpxLedTask);
//                PrintfI("Done\r");
//                TmrPause.Stop();
            }
            chSysUnlock();
        } break;

        case evtBklightIdSendData:
            NpxLEDs.SetCurrentColors();
            break;

        default: break;
    } // Msg.ID
}

void LED_Processor_t::Stop() {
    chVTReset(&ITmrNpxLedTask);
    chVTReset(&TmrSemdLedData);
    for (uint8_t i=0; i<Enabled_LEDs; i++)
        NpxLEDs.ClrBuf[i] = clBlack;
    NpxLEDs.SetCurrentColors();
//        chThdSleepMilliseconds(100);
}

void LED_Processor_t::SetClusterByNumber(uint8_t AClusterNumber, Color_t AColor, uint16_t AProcessTime) {
    SetByNumber(AClusterNumber, AColor, AProcessTime);
    StartIfNotRunning();
}
void LED_Processor_t::SetClusterWhite(uint8_t AClusterNumber, uint8_t ALuminance, uint16_t AProcessTime) {
    SetByNumber(AClusterNumber, Color_t{ALuminance, ALuminance, ALuminance}, AProcessTime);
    StartIfNotRunning();
}
void LED_Processor_t::SetAllColor(Color_t AColor, uint16_t AProcessTime, uint32_t APause) {
    for (uint8_t i=0; i<Enabled_LEDs; i++)
        SetByNumber(i, AColor, AProcessTime);
    StartIfNotRunning();
}
void LED_Processor_t::SetAllWhite(uint8_t ALuminance, uint16_t AProcessTime, uint32_t APause) {
    for (uint8_t i=0; i<Enabled_LEDs; i++)
        SetByNumber(i, Color_t{ALuminance, ALuminance, ALuminance}, AProcessTime);
    StartIfNotRunning();
}


// ================================ Inner use ==================================

void LED_Processor_t::Init() {
    // ==== LEDs ====
    NpxLEDs.Init();
    NpxLEDs.SetCurrentColors();
    for (uint8_t i=0; i<NPX_LED_CNT; i++) {
        Cluster[i].R.PCurrent_LUM = &NpxLEDs.ClrBuf[i].R;
        Cluster[i].G.PCurrent_LUM = &NpxLEDs.ClrBuf[i].G;
        Cluster[i].B.PCurrent_LUM = &NpxLEDs.ClrBuf[i].B;
    }
    // ==== GPIO init ====
    // ==== Events ====
    EvtQBacklight.Init();
    // ==== Thread ====
    chThdCreateStatic(waBacklightThread, sizeof(waBacklightThread), HIGHPRIO, (tfunc_t)BacklightThread, nullptr);
}

void LED_Processor_t::StartIfNotRunning() {
    if(!chVTIsArmed(&ITmrNpxLedTask))
        chVTSet(&ITmrNpxLedTask, MS2ST(LED_TASK_POLLING_MS), INpxLedTmrCallback, this);
}

