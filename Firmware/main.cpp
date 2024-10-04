#include "uart.h"
#include "ch.h"
#include "hal.h"
#include "MsgQ.h"
#include "shell.h"
#include "kl_crc.h"
#include "kl_lib.h"
#include "SimpleSensors.h"
#include "buttons.h"
#include "Sequences.h"
#include "adcF072.h"
#include "battery_consts.h"
#include "led.h"
#include "vibro.h"
#include "FwUpdateF072.h"
#include "ee_i2c.h"
#include "usb_cdc.h"
#include "board.h"
//#include "lis3dh.h"
//#include "lis3mdl.h"
//#include "radio_lvl1.h"
#include "LED_Processor.h"

#define Debug


#if 1 // ======================== Variables and defines ========================
// Forever
EvtMsgQ_t <EvtMsg_t, MAIN_EVT_Q_LEN> EvtQMain;
// Hoard of UARTs
static const UartParams_t CmdUartParams(115200, CMD_UART_PARAMS);
// Control
CmdUart_t Uart{CmdUartParams};

PinInput_t WKUP {COMMON_WKUP_PIN};
PinInput_t Touch1_Pin {TOUCH1_PIN};
PinOutput_t PowerEnPin {PERIPHY_EN_PIN};
PinOutput_t FastChgEnPin {FAST_CHG_EN_PIN};
PinOutput_t Touch1RstPin {TOUCH1_RST_PIN};

TmrKL_t TmrOneS {TIME_MS2I(1000), evtIdEverySecond, tktPeriodic};
TmrKL_t TmrON {TIME_MS2I(ON_delay_MS), evtIdOnTimeOut, tktOneShot};
TmrKL_t TmrOFF {TIME_MS2I(OFF_delay_MS), evtIdOffTimeOut, tktOneShot};
TmrKL_t TmrGanariteCrystalClr   {evtIdCrystalDone, tktOneShot};

LedSmooth_t Lumos {LUMOS_PWM_PIN, 500};
LedBlinker_t ProcessLed{READY_LED_PIN};
LED_Processor_t LED_Processor;
Backlight_t CrystalBacklight;
Vibro_t Vibro{VIBRO_PIN};

//Lis3d_t Acc;
//Lis3m_t Magnet;
void IIrqHandler();
const PinIrq_t LisIrq(ACC_INT_PIN, IIrqHandler);

void OnCmd(Shell_t *PShell);
void ITask();
static void BtnHandler(BtnEvt_t Evt);
//static void BtnHandler(BtnsID_t Btn, BtnEvt_t Evt);
void WakeUp();
void ShutDown();
void PowerMonitor();
void Touch1Rst() {
    Touch1RstPin.SetHi();
    chThdSleepMilliseconds(100);
    Touch1RstPin.SetLo();
}

// Variables
static bool FastCharging = false;
static bool IsCharging = false;

#if 1// State machine
enum AppState_t {
    asOff, asInitRand, asUSB, asFlash, asLEDwork, asLEDbright, asFading
};
AppState_t State = asOff;
//static void SetState(AppState_t ANewState);
#endif

void IIrqHandler() {
//void Lis3d_t::IIrqHandler() {
    PrintfI("AccIRQ\r");
//    chThdResumeI(&PMainThd, evtIdACC_DREADY);
}

// === Vector table moving to SRAM ==
#if FROM_BOOT
static inline void MoveVectorTable() {
    __disable_irq();
    // Copy table
    volatile uint32_t *VTable = (volatile uint32_t*)0x20000000; // Start of RAM
    for(uint32_t i=0; i<48; i++) VTable[i] = *(volatile uint32_t*)((uint32_t)FW_START_ADDR + (i << 2));
    // Reset all
    rccResetAHB(0x017E0000);
    rccResetAPB1(0x7AEE4933);
    rccResetAPB2(0x00475A01);
    // En Syscfg clk and do remap
    rccEnableAPB2(RCC_APB2ENR_SYSCFGEN, 0);
    SYSCFG->CFGR1 = 0b11UL; // Embedded SRAM mapped at 0x00000000
}
#endif
#endif

#if ADC_REQUIRED // ==== ADC ====
void OnAdcDoneI() { EvtQMain.SendNowOrExitI(EvtMsg_t(evtIdAdcRslt)); }
void OnMeasurementDone();
static uint32_t VBat, VPwr, VRand;
const AdcSetup_t AdcSetup = {
        .SampleTime = ast55d5Cycles,
        .Oversampling = AdcSetup_t::oversmp8,
        .DoneCallback = OnAdcDoneI,
        .Channels = {
                {nullptr, 0, ADC_VREFINT_CHNL},
                {ADC_BATT_PIN},
                {ADC_PWR_PIN},
                {ADC_RAND_PIN},
        }
        #define ADC_CHANNEL_CNT     4
        #define ADC_MEAS_FREQ_Hz    2
};
#endif


int main(void) {
#if FROM_BOOT
    MoveVectorTable();
#endif
    // ==== Init Clock system ====
    Clk.EnablePrefetch();
    Clk.UpdateFreqValues();

    // === Init OS ===
    halInit();
    chSysInit();
    EvtQMain.Init();

    // ==== Init hardware ====
    SYSCFG->CFGR1 |= SYSCFG_CFGR1_I2C1_DMA_RMP;     // for I2C1_DMA_TX STREAM6, I2C1_DMA_RX STREAM7
    Uart.Init();
    Printf("\r%S %S\r\n", APP_NAME, XSTRINGIFY(BUILD_TIME));
    Clk.PrintFreqs();

    // CRC
//    Crc::InitHWDMA();

    SimpleSensors::Init(); // Buttons

    TmrOneS.StartOrRestart();

    // Init ADC and start battery measurement
#if ADC_REQUIRED
    Adc.Init();
    Adc.StartPeriodicMeasurement(ADC_MEAS_FREQ_Hz);
#endif // ADC

    // Power pin
    FastChgEnPin.Init();
    Touch1RstPin.Init();
    PowerEnPin.Init();
    PowerEnPin.SetLo();    // Peripheral 3V3 power ON
#ifndef Debug
    if (Touch1_Pin.IsHi())
        TmrON.StartOrRestart();
    else ShutDown();
#endif
    chThdSleepMilliseconds(100);    // Let power to stabilize

    // LEDs
    Lumos.Init();
    LED_Processor.Init();
    if(Sleep::WasInStandby()) {
        Printf("WakeUp\r");
        Sleep::DisableWakeup1Pin();
        Sleep::DisableWakeup2Pin();
        Sleep::ClearStandbyFlag();
        LED_Processor.SetProfile((LEDsProfile_t)BackupSpc::ReadRegister(LEDsProf_BKP));
        BackupSpc::DisableAccess();
    }
    else {
        Printf("PowerON\r");
        LED_Processor.SetProfile(DEF_LEDsProf);
    }
    LED_Processor.SetLedsQuantity(Crystal_LedCnt); // Staff_LedCnt+Head_LedCnt+Crystal_LedCnt
//    Printf("Total LED CNT %u\r", Staff_LedCnt+Head_LedCnt+Crystal_LedCnt);

//    LoadLedSettings();
    CrystalBacklight.SetLEDsNumbers(0, Crystal_LedCnt);
    CrystalBacklight.SetColorInterval(Crystal_ColorMin_def, Crystal_ColorMax_def);
    CrystalBacklight.SetProcessTime(Crystal_ProcTimeMin_def, Crystal_ProcTimeMax_def);

    Vibro.Init();

#if USB_REQUIRED
    UsbCDC.Init();
#endif
#ifdef Debug
    WakeUp();
#endif
    ITask(); // Main cycle
}


__noreturn
void ITask() {
    while(true) {
        EvtMsg_t Msg = EvtQMain.Fetch(TIME_INFINITE);
        switch(Msg.ID) {

			case evtIdEverySecond: {
				Iwdg::Reload();
			} break;

            case evtIdOnTimeOut:
                WakeUp();
                TmrOFF.StartOrRestart(); // на случай ложного срабатывания
                break;
            case evtIdOffTimeOut:
                State = asFading;
                LED_Processor.SetAllWhite(FadingIntensity, FadingProcessTime, FadingPause);
                Lumos.StartOrRestart(lsqBrightOff);
                break;
            case evtIdCrystalDone: {
//                Printf("CrystalDone\r");
                switch(State) {
                    case asLEDwork:
                    case asLEDbright:
//                        CrystalBacklight.GenerateMinimumColor();
                        CrystalBacklight.GanariteDistributedColor();
                        CrystalBacklight.GanariteDistributedColor();
                        CrystalBacklight.GanariteDistributedColor();
                        CrystalBacklight.GenerateProcessTimes();
                        uint16_t ProcessTime_min, ProcessTime_max;
                        CrystalBacklight.GetProcessTime(&ProcessTime_min, &ProcessTime_max);
                        TmrGanariteCrystalClr.StartOrRestart(TIME_MS2I((ProcessTime_min+ProcessTime_max)/2));
                        break;
                    default: break;
                    }
                }
                break;

            case evtIdLedsEnd:
                Printf("LedsEnd\r");
                break;
            case evtIdAllLedsDone: {
//                Printf("LedsDone\r");
                switch(State) {
                    case asFlash:
//                      LED_Processor.SetAllWhite(StartIntensity, StartProcessTime, StartPause);
                        TmrGanariteCrystalClr.StartOrRestart(TIME_MS2I(Random::Generate(Crystal_ProcTimeMin_def, Crystal_ProcTimeMax_def)));
                        State = asLEDwork;
                        break;

                    case asFading:
                        ShutDown();
                        break;
                default: break;
                }
            } break;

            case evtIdRadioCmd: {
                Printf("Rx: %d\r", Msg.Value);
            } break;

            // ======= Commands =======
            case evtIdUsbNewCmd:
            case evtIdShellCmdRcvd:
                while(((CmdUart_t*)Msg.Ptr)->TryParseRxBuff() == retvOk) OnCmd((Shell_t*)((CmdUart_t*)Msg.Ptr));
                break;

            case evtIdButtons:
//              BtnHandler((BtnsID_t)Msg.BtnEvtInfo.BtnID, Msg.BtnEvtInfo.Type);
                BtnHandler(Msg.BtnEvtInfo.Type);
                break;
#if ADC_REQUIRED
            case evtIdAdcRslt: OnMeasurementDone(); break;
#endif // ADC
#if USB_REQUIRED  // ======= USB =======
            case evtIdUsbConnect:
                Printf("USB connect\r");
                State = asUSB;
                LED_Processor.Stop();
                TmrON.Stop();
                TmrOFF.Stop();
                chThdSleepMilliseconds(100);
                Clk.SetupFlashLatency(48000000);
                Clk.SwitchTo(csHSI48);
                Clk.UpdateFreqValues();

                // Start Watchdog.
//                Iwdg::InitAndStart(1500);
//                Iwdg::DisableInDebug();
//                TmrOneSecond.StartOrRestart();

                Clk.EnableCRS();
                Clk.SelectUSBClock_HSI48();
                UsbCDC.Connect();
                break;
            case evtIdUsbDisconnect:
                Printf("USB disconnect\r");
                State = asOff;
                UsbCDC.Disconnect();
                Clk.DisableCRS();
                ShutDown();
                break;
            case evtIdUsbReady:
                Printf("USB ready\r");
                break;
#endif
            default: Printf("Unhandled Msg %u\r", Msg.ID); break;
        } // switch
    } // while true
}

//void BtnHandler(BtnsID_t Btn, BtnEvt_t Evt) {
void BtnHandler(BtnEvt_t Evt) {
    if(Evt == beShortPress) Printf("Btn Short\r");
    if(Evt == beLongPress)  Printf("Btn Long\r");
    if(Evt == beRelease)    Printf("Btn Release\r");
    if(Evt == beClick)      Printf("Btn Click\r");
    if(Evt == beDoubleClick)Printf("Btn DoubleClick\r");

    if (State != asUSB) {
        if (Evt == beShortPress)
            TmrOFF.StartOrRestart();
        if (Evt == beRelease or Evt == beClick)
            TmrOFF.Stop();
    }

    switch(State) {
        case asOff:
            if (Evt == beRelease or Evt == beClick) {
                TmrON.Stop();
                ShutDown();
            }
            break;

        case asLEDwork:
            if (Evt == beClick) {
//              LED_Processor.SetAllWhite(Bright_Val, ProcessTime_max_def);
                Lumos.StartOrRestart(lsqBrightOn);
                State = asLEDbright;
            }
            if (Evt == beDoubleClick) {
                LED_Processor.SetAllWhite(StartIntensity, SwitchProcessTime, SwitchPause);
                LED_Processor.ProfToggle();
                State = asLEDwork;
            }
            break;

        case asLEDbright:
            if (Evt == beClick) {
//              LED_Processor.SetAllWhite(MINintensity, ProcessTime_max_def);
//              CrystalBacklight.GanariteDistributedColor();
                Lumos.StartOrRestart(lsqBrightOff);
                State = asLEDwork;
            }
            if (Evt == beDoubleClick) {
                LED_Processor.SetAllWhite(StartIntensity, SwitchProcessTime, SwitchPause);
                LED_Processor.ProfToggle();
                State = asLEDwork;
            }
            break;

        default: break;
    } // switch
}

void WakeUp() {
    LED_Processor.SetAllWhite(FlashIntensity, FlashProcessTime, FlashPause);
    LED_Processor.Start();
    Lumos.StartOrRestart(lsqStartFlash);
    Printf("Start\r");
    State = asFlash;
}
void ShutDown() {
    Printf("Sleep\r");
//    if (Touch1_Pin.IsHi())
//        Touch1Rst();
    chThdSleepMilliseconds(500);
    chSysLock();
    BackupSpc::EnableAccess();
    BackupSpc::WriteRegister(LEDsProf_BKP, LED_Processor.GetProfile());
    Sleep::EnableWakeup1Pin(); // USB
    Sleep::EnableWakeup2Pin(); // ACC & TouchSens1
    Sleep::EnterStandby();
    chSysUnlock();
}

#if 0
void SetState(AppState_t ANewState) {
    if (State != ANewState) {
        switch(ANewState) {
//            case asWorking:
//                Printf("  Set Working State\r");
//                break;
            default: break;
        }
        State = ANewState;
    }
}
#endif
#if ADC_REQUIRED
void OnMeasurementDone() {
    AdcBuf_t &FBuf = Adc.GetBuf();
    // Calculate averaged value
    uint32_t N = FBuf.size() / ADC_CHANNEL_CNT;
    uint32_t VRef=0, VBatAdc=0, VPwrAdc = 0;
    uint16_t *p = FBuf.data();
    for(uint32_t i=0; i<N; i++) {
        VRef += *p++;
        VBatAdc += *p++;
        VPwrAdc += *p++;
        VRand = *p++;
    }
    VRef = VRef / AdcSetup.Oversampling;
    VBatAdc = VBatAdc / AdcSetup.Oversampling;
    VPwrAdc = VPwrAdc / AdcSetup.Oversampling;
    VRand = VRand&0b111111;
    VBat = 2 * Adc.Adc2mV(VBatAdc, VRef); // *2 due to res divider
    VPwr = 3 * Adc.Adc2mV(VPwrAdc, VRef); // *3 due to res divider
//    Printf("VRef=%u VBat=%u|%u VPwr=%u|%u VRand=%u\r",
//            VRef, VBatAdc, VBat, VPwrAdc, VPwr, VRand);
    PowerMonitor();
}
#endif // ADC

void PowerMonitor() {
    static bool RandIsInit = false;
    if (!RandIsInit) {
        Random::Seed(VRand);
        RandIsInit = true;
        Printf("Rand<-%u\r", VRand);
    }

    // Fast Charging indication
    if (IsCharging) {
        if (VPwr > 8000 and !FastCharging) {
            FastChgEnPin.SetHi();
            ProcessLed.StartOrContinue(lbsqFastCharging);
            CrystalBacklight.SetColorForAll(FastChargiringClr);
            FastCharging = true;
        } else if (VPwr < 6000 and FastCharging) {
            FastChgEnPin.SetLo();
            ProcessLed.StartOrContinue(lbsqCharging);
            CrystalBacklight.SetColorForAll(SlowChargiringClr);
            FastCharging = false;
        }
    }
    // Battery level indication
    uint8_t BattPercent = mV2PercentLiIon(VBat);
    if (State == asUSB) {
        if (BattPercent < 100 and !IsCharging)
            IsCharging = true;
        else if (BattPercent == 100 and IsCharging) {
            ProcessLed.Stop();
            CrystalBacklight.SetColorForAll(FullChargiringClr);
            IsCharging = false;
        }
    } else { // is Working
        if (BattPercent < 5)
            Vibro.StartOrContinue(vsqBrrBrr);
        else if (BattPercent <= 20)
                Vibro.StartOrContinue(vsqBrr);
    }
//    Printf("VBat=%u\r", BattPercent);
}

// 5V Sens
void ProcessUsbConnect(PinSnsState_t *PState, uint32_t Len) {
#if USB_REQUIRED
    static bool UsbIsConnected = false;
    if((*PState == pssRising or *PState == pssHi) and !UsbIsConnected) {
        UsbIsConnected = true;
        EvtQMain.SendNowOrExit(EvtMsg_t(evtIdUsbConnect));
    }
    else if((*PState == pssFalling or *PState == pssLo) and UsbIsConnected) {
        UsbIsConnected = false;
        EvtQMain.SendNowOrExit(EvtMsg_t(evtIdUsbDisconnect));
    }
#endif
}


#if 1 // ======================= Command processing ============================
void OnCmd(Shell_t *PShell) {
    Cmd_t *PCmd = &PShell->Cmd;
    // Handle command
    if(PCmd->NameIs("Ping")) PShell->Ok();
    else if(PCmd->NameIs("Version")) PShell->Print("Version: %S %S\r\n", APP_NAME, XSTRINGIFY(BUILD_TIME));
    else if(PCmd->NameIs("mem")) PrintMemoryInfo();

    else if(PCmd->NameIs("ScanI2C")) {
//        i2c1.ScanBus(PShell);
        PShell->Ok();
    }

    else if(PCmd->NameIs("Touch1Rst")) {
        Touch1Rst();
        PShell->Ok();
    }

    else if(PCmd->NameIs("SetLumos")) {
        uint32_t ALumos = 0;
        if (PCmd->GetNext<uint32_t>(&ALumos) == retvOk) {
            Lumos.Set(ALumos);
            PShell->Ok();
        } else PShell->Print("BadParam\r");
    }
#if 0
    else if(PCmd->NameIs("SetAllColor")) {
        Color_t Clr;
        uint16_t ProcessTime = 0;
        uint8_t Result = retvOk;
        Result |= PCmd->GetClrRGB(&Clr);
        PCmd->GetNext<uint16_t>(&ProcessTime);
        if (Result == retvOk) {
            LED_Processor.SetAllColor(Clr, ProcessTime);
            PShell->Ok();
        } else PShell->Print("BadParam\r");
    }
    else if(PCmd->NameIs("SetColorByNumber")) {
        Color_t Clr;
        uint16_t ProcessTime = 0;
        uint8_t Number = 0;
        uint8_t Result = retvOk;
        Result |= PCmd->GetNext<uint8_t>(&Number);
        Result |= PCmd->GetClrRGB(&Clr);
        PCmd->GetNext<uint16_t>(&ProcessTime);
        if (Result == retvOk) {
            LED_Processor.SetClusterByNumber(Number-1, Clr, ProcessTime);
            PShell->Ok();
        } else PShell->Print("BadParam\r");
    }
#endif
    else if(PCmd->NameIs("SetCrystalColor")) {
        Color_t Clr_min, Clr_max;
        uint8_t Result = retvOk;
        Result |= PCmd->GetClrRGB(&Clr_min);
        Result |= PCmd->GetClrRGB(&Clr_max);
        if (Result == retvOk) {
            CrystalBacklight.SetColorForAll(clBlack);
            CrystalBacklight.SetColorInterval(Clr_min, Clr_max);
            PShell->Ok();
        } else PShell->Print("BadParam\r");
    }
    else if(PCmd->NameIs("SetCrystalProcessTime")) {
        uint8_t Result = retvOk;
        uint16_t ProcessTime_min, ProcessTime_max;
        Result |= PCmd->GetNext<uint16_t>(&ProcessTime_min);
        Result |= PCmd->GetNext<uint16_t>(&ProcessTime_max);
        if (Result == retvOk) {
            CrystalBacklight.SetProcessTime(ProcessTime_min, ProcessTime_max);
            PShell->Ok();
        } else PShell->Print("BadParam\r");
    }

#if 0 // ==== FW Update ====
    else if(PCmd->NameIs("UpdateFwRestart")) {
        FwUpdater.Restart();
        PShell->Ok();
    }

    else if(PCmd->NameIs("UpdateFwWrite")) {
        Iwdg::Reload();
        int32_t Sz;
        if(PCmd->GetNext<int32_t>(&Sz) != retvOk or Sz < 1 or Sz > FW_UPD_BUF_SZ) { PShell->BadParam(); return; }
        uint32_t crc32;
        if(PCmd->GetNext<uint32_t>(&crc32) != retvOk) { PShell->BadParam(); return; }
        if(PShell->ReceiveBinaryToBuf(FwUpdater.Buf, Sz, 4500) == retvOk) {
            Iwdg::Reload();
            uint16_t crc16 = crc32;
            switch(FwUpdater.WriteBuf(Sz, &crc16)) {
                case retvOk:       PShell->Ok(); break;
                case retvTimeout:  PShell->Timeout(); break;
                case retvCRCError: PShell->CRCError(); break;
                default: PShell->Failure(); break;
            }
        }
        else PShell->Failure();
    }
    else if(PCmd->NameIs("UpdateFwCheckAndRun")) {
        Iwdg::Reload();
        uint32_t crc32;
        if(PCmd->GetNext<uint32_t>(&crc32) != retvOk) { PShell->BadParam(); return; }
        uint16_t crc16 = crc32;
        switch(FwUpdater.CheckItAll(&crc16)) {
            case retvOk:
                PShell->Ok();
                chThdSleepMilliseconds(45);
                FwUpdater.JumpToBootloader();
                break;
            case retvCRCError: PShell->CRCError(); break;
            default: PShell->Failure(); break;
        }
    }
#endif
    else Printf("CmdUnknown '%S'\r", PCmd->Name);
}
#endif
