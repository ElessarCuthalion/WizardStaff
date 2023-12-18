/*
 * main.cpp
 *
 *  Created on: 30 июля 2017
 *      Author: Elessar
 */

#include "main.h"
#include "SimpleSensors.h"
#include "buttons.h"
#include "kl_adc.h"
#include "kl_i2c.h"
#include "LEDs.h"

#if 1 // ======================== Variables and defines ========================
App_t App;
PinInput_t WKUP { WKUP_pin };
PinInput_t TouchSens_Pin { AT_out_PIN };
PinInput_t Sens5V_Pin { SNS_5V_PIN };
PinOutput_t Pwr33Pin { PWR3V3_EN_PIN };
PinOutput_t BattMeasEN_Pin { BattMeas_EN_PIN };
PinOutput_t DC5VEN_Pin { MP_MODE_PIN };
PinOutput_t AT_mode { AT_mode_PIN };
TmrKL_t TmrON {MS2ST(ON_delay_MS), EVT_ON_TimeOut, tktOneShot};
TmrKL_t TmrOFF {MS2ST(OFF_delay_MS), EVT_OFF_TimeOut, tktOneShot};
LEDs_t LEDs;

//#define Debug

enum AppState_t {
    asOff, asInitRand, asFlash, asLEDwork, asLEDbright, asFading
};
AppState_t State = asOff;

bool AdcFirstConv = true;

void BtnHandler(BtnEvt_t BtnEvt);
void WakeUp();
void ShutDown();
#endif


int main(void) {
    // ==== Init Clock system ====
    Clk.UpdateFreqValues();

    // === Init OS ===
    halInit();
    chSysInit();
    App.InitThread();

    // ==== Init hardware ====
    Uart.Init(115200, UART_GPIO, UART_TX_PIN, UART_GPIO, UART_RX_PIN);
//    Uart.Init(115200, UART_GPIO, UART_TX_PIN);
    Uart.Printf("\r%S %S\r", APP_NAME, BUILD_TIME);
    Uart.Printf("LEDs CNT %u; Channels CNT %u\r", LED_CNT, Channels_CNT);
    Clk.PrintFreqs();

#ifndef Debug // Lock firmware
    if(Flash::FirmwareIsLocked()) {
        Uart.Printf("Not locked, locking\r");
        chThdSleepMilliseconds(450);
        Flash::LockFirmware();
    }
#endif

    // Buttons
    SimpleSensors::Init();

    // Adc
    BattMeasEN_Pin.Init();
    BattMeasEN_Pin.SetLo();     // Battery measurement enadled
    PinSetupAnalog(ADC_BAT_PIN);
    PinSetupAnalog(ADC_RAND_PIN);
    Adc.Init();
    Adc.EnableVRef();
//    TmrAdc.InitAndStart();
    Adc.StartMeasurement();

    // Timers
    TmrON.Init();
    TmrOFF.Init();

    // LEDs
    LEDs.Init();
    LEDs.SetupSeqEndEvt(EVT_LED_DONE);

    // Power pin
    Pwr33Pin.Init();
    Pwr33Pin.SetLo();    // Peripheral 3V3 power ON
    if (!Sens5V_Pin.IsHi()) {
        DC5VEN_Pin.Init();
        DC5VEN_Pin.SetHi();  // DC/DC 5V mode enadled
    }
#ifndef Debug
    else ShutDown();     // при активации USB не устанавливать DC5VEN_Pin (режим заряда)
#endif
    chThdSleepMilliseconds(100);    // Let power to stabilize

    if(Sleep::WasInStandby()) {
        Uart.Printf("WakeUp\r");
        Sleep::DisableWakeup1Pin();
        Sleep::ClearStandbyFlag();
        LEDs.SetProfile((LEDsProfile_t)BackupSpc::ReadBackupRegister(LEDsProf_BKP));
        Uart.Printf("Load: %u\r", BackupSpc::ReadBackupRegister(LEDsProf_BKP));
        BackupSpc::DisableAccess();
    }
    else {
        Uart.Printf("PowerON\r");
        LEDs.SetProfile(DEF_LEDsProf);
    }
#ifdef Debug
    WakeUp();
#else
    if (TouchSens_Pin.IsHi())
        TmrON.StartOrRestart();
    else ShutDown();
#endif

    // Sensor
    AT_mode.Init();
    AT_mode.SetHi(); // AT mode = 1

    // Main cycle
    App.ITask();
}

__noreturn
void App_t::ITask() {
    while(true) {
        eventmask_t Evt = chEvtWaitAny(ALL_EVENTS);

        if(Evt & EVT_BUTTONS) {
            BtnEvtInfo_t EInfo;
            while(BtnGetEvt(&EInfo) == retvOk) BtnHandler(EInfo.Type);
        }

        if(Evt & EVT_ON_TimeOut)  {
            WakeUp();
            TmrOFF.StartOrRestart(); // на случай ложного срабатывания
        }
        if(Evt & EVT_OFF_TimeOut) {
            State = asFading;
            LEDs.SetAll(FadingIntensity, FadingProcessTime, FadingPause);
        }

        if(Evt & EVT_LED_DONE) {
//            Uart.Printf("EVT_LED_DONE\r");
            switch(State) {
                case asFlash:
                    LEDs.SetAll(StartIntensity, StartProcessTime, StartPause);
                    LEDs.GenerationParam();
                    State = asLEDwork;
                    break;
                case asLEDwork:
                    LEDs.GenerationParam();
                    break;
                case asFading:
                    Uart.Printf("asFading1\r");
                    while(LEDs.IsProcessing()) chThdSleepMilliseconds(100);
                    Uart.Printf("asFading2\r");
                    ShutDown();
                    break;
            default: break;
            }
        }

#if ADC_REQUIRED
        if(Evt & EVT_SAMPLING) {
            Adc.StartMeasurement();
        }
        if(Evt & EVT_ADC_DONE) {
            if(AdcFirstConv) { AdcFirstConv = false; Adc.StartMeasurement(); }
            else {
                uint16_t Vrand_adc = Adc.GetResult(ADC_RAND_CHNL, noFilt) & 0b111111;
                Uart.Printf("Start RAND vaule: %u\r", Vrand_adc);
                RandomSeed(Vrand_adc);
            } // if not big diff
        } // evt
#endif

#if UART_RX_ENABLED
        if(Evt & EVT_UART_NEW_CMD) {
            OnCmd((Shell_t*)&Uart);
            Uart.SignalCmdProcessed();
        }
#endif
    } // while true
} // App_t::ITask()

void BtnHandler(BtnEvt_t BtnEvt) {
    if(BtnEvt == beShortPress) Uart.Printf("Btn Short\r");
    if(BtnEvt == beLongPress)  Uart.Printf("Btn Long\r");
    if(BtnEvt == beRelease)    Uart.Printf("Btn Release\r");
    if(BtnEvt == beClick)      Uart.Printf("Btn Click\r");
    if(BtnEvt == beDoubleClick)Uart.Printf("Btn DoubleClick\r");

    if (BtnEvt == beShortPress)
        TmrOFF.StartOrRestart();
    if (BtnEvt == beRelease or BtnEvt == beClick)
        TmrOFF.Stop();

    switch(State) {
        case asOff:
            if (BtnEvt == beRelease or BtnEvt == beClick) {
                TmrON.Stop();
                ShutDown();
            }
            break;

        case asLEDwork:
            if (BtnEvt == beClick) {
                LEDs.SetAll(Bright_Val, MAXproc_time, MINpause);
                State = asLEDbright;
            }
#if defined Torch_Color
            if (BtnEvt == beDoubleClick) {
                LEDs.SetAll(MINintensity, SwitchProcessTime, MAXpause);
                LEDs.ProfToggle();
                State = asLEDwork;
            }
#endif
            break;

        case asLEDbright:
            if (BtnEvt == beClick) {
                LEDs.SetAll(MINintensity, MAXproc_time, MINpause);
                LEDs.GenerationParam();
                State = asLEDwork;
            }
#if defined Torch_Color
            if (BtnEvt == beDoubleClick) {
                LEDs.SetAll(MINintensity, SwitchProcessTime, MAXpause);
                LEDs.ProfToggle();
                State = asLEDwork;
            }
#endif
            break;

        default: break;
    } // switch
}

void WakeUp() {
    LEDs.SetAll(FlashIntensity, FlashProcessTime, FlashPause);
    LEDs.Start();
    Uart.Printf("Start\r");
    State = asFlash;
}
void ShutDown() {
    Uart.PrintfNow("Sleep\r");
    chSysLock();
    BackupSpc::EnableAccess();
    BackupSpc::WriteBackupRegister(LEDsProf_BKP, LEDs.GetProfile());
    Sleep::EnableWakeup1Pin();
    Sleep::EnterStandby();
    chSysUnlock();
}

// 5v Sns
void Process5VSns(PinSnsState_t *PState, uint32_t Len) {
//    if(PState[0] == pssRising) App.SignalEvt(EVT_USB_CONNECTED);
//    else if(PState[0] == pssFalling) App.SignalEvt(EVT_USB_DISCONNECTED);
}

#if UART_RX_ENABLED // ================= Command processing ====================
void App_t::OnCmd(Shell_t *PShell) {
	Cmd_t *PCmd = &PShell->Cmd;
    __attribute__((unused)) int32_t Data = 0, Data2 = 0, Data3 = 0;  // May be unused in some configurations
//    Uart.Printf("%S\r", PCmd->Name);
    // Handle command
    if(PCmd->NameIs("Ping")) {
        PShell->Ack(retvOk);
    }
    else if(PCmd->NameIs("Version")) {
        PShell->Printf("%S %S\r", APP_NAME, BUILD_TIME);
        Uart.Printf("LEDs CNT %u; Channels CNT %u\r", LED_CNT, Channels_CNT);
    }

    else if(PCmd->NameIs("SetLEDs")) {
        if(PCmd->GetNext(&Data) != retvOk) return;
        if(PCmd->GetNext(&Data2) != retvOk) return;
        if(PCmd->GetNext(&Data3) != retvOk) return;
        LEDs.SetAll(Data, Data2, Data3);      // Intensity, ProcessTime, Pause
        PShell->Ack(retvOk);
    }

    else PShell->Ack(retvCmdUnknown);
}
#endif
