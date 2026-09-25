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
#include "usb_cdc.h"
#include "board.h"
#include "lis3dh.h"
#include "lis3mdl.h"
#include "LPF_int.h"
#include "LED_Processor.h"
#include "Settings.h"
//#include "radio_lvl1.h"

//#define Debug


#if 1 // ======================== Variables and defines ========================
// Forever
EvtMsgQ_t <EvtMsg_t, MAIN_EVT_Q_LEN> EvtQMain;
// Hoard of UARTs
static const UartParams_t CmdUartParams(115200, CMD_UART_PARAMS);
// Control
CmdUart_t Uart{CmdUartParams};

PinInput_t WKUP {COMMON_WKUP_PIN};
PinInput_t Touch1_Pin {TOUCH1_PIN};
PinInput_t UsbConn_Pin {USB_CONN_PIN};
PinOutput_t PowerEnPin {PERIPHY_EN_PIN};
PinOutput_t FastChgEnPin {FAST_CHG_EN_PIN};
PinOutput_t Touch1RstPin {TOUCH1_RST_PIN};

TmrKL_t TmrOneS {TIME_MS2I(1000), evtIdEverySecond, tktPeriodic};
TmrKL_t TmrON {TIME_MS2I(ON_DELAY_MS), evtIdOnTimeOut, tktOneShot};
TmrKL_t TmrOFF {TIME_MS2I(OFF_DELAY_MS), evtIdOffTimeOut, tktOneShot};
TmrKL_t TmrAutoOff {TIME_S2I(AUTO_OFF_DELAY_S), evtIdOffTimeOut, tktOneShot};
TmrKL_t TmrGanariteCrystalClr   {evtIdCrystalDone, tktOneShot};

Settings_t Settings;
LedSmooth_t Lumos {LUMOS_PWM_PIN, 500};
LedBlinker_t ProcessLed{READY_LED_PIN};
LED_Processor_t LED_Processor;
Backlight_t CrystalBacklight;
Vibro_t Vibro{VIBRO_PIN};

Lis3d_t Acc;
void IAccIrqHandler();
const PinIrq_t AccIrq(ACC_INT_PIN, IAccIrqHandler);
LPFs_t LpfAccX(30);
LPFs_t LpfAccY(30);
LPFs_t LpfAccZ(30);

Lis3m_t Magn;

void OnCmd(Shell_t *PShell);
void ITask();
static void Touch1Handler(BtnEvt_t Evt);
static void Touch2Handler(BtnEvt_t Evt);
void ShutDown();
void PowerMonitor();
void Touch1Rst() {
    Touch1RstPin.SetHi();
    chThdSleepMilliseconds(100);
    Touch1RstPin.SetLo();
}

// Variables
systime_t StartTimePoint;
static bool IsCharging = false;
static bool LowPowerMode = false;
static bool LowBattSignal = false;
static bool IsTilted = false;
enum ChargeLevelStatus_t {
    clUnknown, clLow, clHigh, clFull //+clMiddle
};
ChargeLevelStatus_t ChgLvlStatus = clUnknown;
enum ChargeMode_t {
    cmNoCharge, cmSlow, cmFast
};
ChargeMode_t ChargeMode = cmNoCharge;

#if 1// State machine
enum AppState_t {
    asInit, asFlash, asWork, asBright, asUvMode, asMute, asFading, asUSB
};
AppState_t State = asInit;
AppState_t PrevState = asInit;
static void SetState(AppState_t ANewState);
#endif

void IAccIrqHandler() {
//void Lis3d_t::IIrqHandler() {
//    PrintfI("AccIRQ\r");
    EvtQMain.SendNowOrExitI(EvtMsg_t(evtIdAccReady));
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
PinOutput_t BattMeasEnPin {BATT_MEAS_EN_PIN};
#endif


int main(void) {
#if FROM_BOOT
    MoveVectorTable();
#endif
    // ==== Init Clock system ====
    Clk.EnablePrefetch();
    Clk.SetupFlashLatency(48000000);
    Clk.SwitchTo(csHSI48);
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

    BackupSpc::EnableAccess();
    Rtc::EnableClk();
    Rtc::DisableWriteProtection();
    if(Sleep::WasInStandby()) {
        Printf("WakeUp\r");
        Sleep::DisableWakeup1Pin();
        Sleep::DisableWakeup2Pin();
        Sleep::ClearStandbyFlag();
//        LED_Processor.SetProfile((LEDsProfile_t)BackupSpc::ReadRegister(LEDsProf_BKP));
//        BackupSpc::DisableAccess();
    }
    else Printf("PowerON\r");

    // Init ADC and start battery measurement
#if ADC_REQUIRED
    Adc.Init();
#ifdef ADC_TIM
    Adc.StartPeriodicMeasurement(ADC_MEAS_FREQ_Hz);
#endif
    BattMeasEnPin.Init();
    BattMeasEnPin.SetLo();
#endif // ADC

    // Power pin
    FastChgEnPin.Init();
    Touch1RstPin.Init();
    PowerEnPin.Init();
    PowerEnPin.SetLo();    // Peripheral 3V3 power ON
    chThdSleepMilliseconds(100);    // Let power to stabilize

    LIS3D_I2C.Init();
#if 1 // ACC
    if (Acc.Init() == retvOk) {
        Printf("Acc Ok\r");
        AccIrq.Init(ttRising);
        AccIrq.EnableIrq(IRQ_PRIO_LOW);
    }
#endif
#if 1 // Magn
    if (Magn.Init() == retvOk) {
        Printf("Magn Ok\r");
    }
#endif

    // LEDs
    Lumos.Init();
    LED_Processor.Init(Tota_LedCnt);
    LED_Processor.Start();
    ProcessLed.Init();

    Settings.Load();
    CrystalBacklight.SetLEDsNumbers(0, Crystal_LedCnt);
    CrystalBacklight.SetSettings(Settings.GetCurrent());

    Vibro.Init();

#if USB_REQUIRED
    UsbCDC.Init();
#endif
#ifndef Debug
    if (Touch1_Pin.IsHi())
        TmrON.StartOrRestart();
    else
        TmrOFF.StartOrRestart();
#else
    SetState(asFlash); // WakeUp
#endif
    TmrOneS.StartOrRestart();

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
//                Printf("On TimeOut\r");
                // Start Watchdog
//                Iwdg::InitAndStart(4500);
//                Iwdg::DisableInDebug();
                SetState(asFlash);
                TmrOFF.StartOrRestart(); // in case of accidentally turned on
                break;
            case evtIdOffTimeOut:
                Printf("Off TimeOut\r");
                if (ANY_OF_2(State, asInit, asMute))
                    ShutDown();
                else
                    SetState(asFading);
                break;
            case evtIdCrystalDone: {
//                Printf("Crystal Done\r");
                switch(State) {
                    case asWork:
                        CrystalBacklight.GanarateDistributedColor();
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
                Printf("Leds End\r");
                break;
            case evtIdAllLedsDone: {
                Printf("All Leds Done\r");
                switch(State) {
                    case asFlash:
                        SetState(asWork);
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
            case evtIdAccReady: {
                Acc.ReadFIFO();
                Accelerations_t ai;
                int16_t Buff[LIS3D_FIFO_LEVELS];
                for (uint8_t i=0; i<LIS3D_FIFO_LEVELS; i++)
                    Buff[i] = Acc.a[i].X;
                ai.X = FindMediana(&Buff[0], LIS3D_FIFO_LEVELS);
                for (uint8_t i=0; i<LIS3D_FIFO_LEVELS; i++)
                    Buff[i] = Acc.a[i].Y;
                ai.Y = FindMediana(&Buff[0], LIS3D_FIFO_LEVELS);
                for (uint8_t i=0; i<LIS3D_FIFO_LEVELS; i++)
                    Buff[i] = Acc.a[i].Z;
                ai.Z = FindMediana(&Buff[0], LIS3D_FIFO_LEVELS);
//                Printf("Acc X %d, Y %d, Z %d\r\n", a.X, a.Y, a.Z);
                Accelerations_t af;
                af.X = LpfAccX.Update(ai.X);
                af.Y = LpfAccY.Update(ai.Y);
                af.Z = LpfAccZ.Update(ai.Z);
//                Printf("%uMS Acc X %d, Y %d, Z %d\r\n", TIME_I2MS(chVTTimeElapsedSinceX(StartTimePoint)), af.X, af.Y, af.Z);

                static bool LpfWasStarted = false;
                if (TIME_I2MS(chVTTimeElapsedSinceX(StartTimePoint)) > 3500 and !LpfWasStarted)
                        LpfWasStarted = true;
                if (LpfWasStarted and !ANY_OF_3(PrevState, asInit, asUSB, asMute)) {
                    if (af.X < 2500 and !IsTilted) {
                        IsTilted = true;
                        Vibro.StartOrContinue(vsqBrr);
                    }
                    else if (af.X > 3000 and IsTilted) {
                        IsTilted = false;
                        if (State == asUvMode)
                            SetState(PrevState);
                    }
                }

//                static Accelerations_t prev_a = a, dA;
//                dA.X = prev_a.X-a.X;
//                dA.Y = prev_a.Y-a.Y;
//                dA.Z = prev_a.Z-a.Z;
//                if (ABS(dA.X) < 300) dA.X = 0;
////                else Printf(" dX %d \r\n", dA.X);
//                if (ABS(dA.Y) < 300) dA.Y = 0;
////                else Printf(" dY %d \r\n", dA.Y);
//                if (ABS(dA.Z) < 300) dA.Z = 0;
////                else Printf(" dZ %d \r\n", dA.Z);
//                prev_a = a;
//                Printf("Acc X%u Y%u Z%u\r", a.X, a.Y, a.Z);
            } break;
            case evtIdButtons:
                switch(Msg.BtnEvtInfo.BtnID) {
                    case Touch1:
                        Touch1Handler(Msg.BtnEvtInfo.Type);
                        break;
                    case Touch2:
                        Touch2Handler(Msg.BtnEvtInfo.Type);
                        break;
                }
                break;

#if ADC_REQUIRED
            case evtIdAdcRslt: OnMeasurementDone(); break;
#endif // ADC
#if USB_REQUIRED  // ======= USB =======
            case evtIdUsbCmdRcvd:
//                Printf("USB CmdRcvd\r");
                OnCmd((Shell_t*)&UsbCDC);
                UsbCDC.SignalCmdProcessed();
                break;
            case evtIdUsbConnect:
                Printf("USB connect\r");
                Clk.EnableCRS();
                Clk.SelectUSBClock_HSI48();
                UsbCDC.Connect();
                SetState(asUSB);
                break;
            case evtIdUsbDisconnect:
                Printf("USB disconnect\r");
                UsbCDC.Disconnect();
                Clk.DisableCRS();
                SetState(asFading);
                break;
            case evtIdUsbReady:
                Printf("USB ready\r");
                break;
#endif
            default: Printf("Unhandled Msg %u\r", Msg.ID); break;
        } // switch
    } // while true
}

void Touch1Handler(BtnEvt_t Evt) {
    if(Evt == beShortPress) Printf("Tch1 Short\r");
    if(Evt == beLongPress)  Printf("Tch1 Long\r");
    if(Evt == beRelease)    Printf("Tch1 Release\r");
    if(Evt == beClick)      Printf("Tch1 Click\r");
    if(Evt == beDoubleClick)Printf("Tch1 DoubleClick\r");

    if (!ANY_OF_3(State, asInit, asUSB, asMute)) {
        if (Evt == beShortPress)
            TmrOFF.StartOrRestart();
        if (Evt == beRelease or Evt == beClick)
            TmrOFF.Stop();
    }
    else if (State == asInit) {
        if (Evt == beRelease or Evt == beClick) {
            TmrON.Stop();
            ShutDown();
        }
    }

    switch(State) {
        case asWork:
            if (!IsTilted) {
                if (Evt == beClick)
                    SetState(asBright);
                else if (Evt == beDoubleClick) {
                    if (LowBattSignal)
                        LowBattSignal = false;
//                    else {
//                        LED_Processor.SetAllWhite(StartIntensity, SwitchProcessTime, SwitchPause);
//                        LED_Processor.ProfToggle();
//                    }
                }
            } else if (Evt == beShortPress)
                SetState(asUvMode);
            break;
        case asBright:
            if (!IsTilted) {
                if (Evt == beClick)
                    SetState(asWork);
                else if (Evt == beDoubleClick) {
                    if (LowBattSignal)
                        LowBattSignal = false;
    //                else {
    //                    LED_Processor.SetAllWhite(StartIntensity, SwitchProcessTime, SwitchPause);
    //                    LED_Processor.ProfToggle();
    //                    SetState(asWork);
    //                }
                }
            } else if (Evt == beShortPress)
                SetState(asUvMode);
            break;
        case asUvMode:
            if (Evt == beShortPress and !ANY_OF_2(PrevState, asInit, asUSB))
                SetState(PrevState);
            break;
        default: break;
    } // switch
}
void Touch2Handler(BtnEvt_t Evt) {
    if(Evt == beShortPress) Printf("Tch2 Short\r");
//    if(Evt == beLongPress)  Printf("Tch2 Long\r");
//    if(Evt == beRelease)    Printf("Tch2 Release\r");
//    if(Evt == beClick)      Printf("Tch2 Click\r");
//    if(Evt == beDoubleClick)Printf("Tch2 DoubleClick\r");

    if (Evt == beShortPress) {
        if (!ANY_OF_2(PrevState, asInit, asUSB)) {
            if (State != asMute)
                SetState(asMute);
            else {
                if (!IsTilted and PrevState == asUvMode)
                    PrevState = asWork;
                SetState(PrevState);
            }
        }
    }
}
#if 1 // ======= State machine =======
void SetState(AppState_t ANewState) {
    if (State != ANewState) {
        // execute when exiting previous state:
        switch(State) {
            case asFlash:
                StartTimePoint = chVTGetSystemTimeX();
                CrystalBacklight.SetColorForAll(clBlack);
            break;
            case asBright:
                CrystalBacklight.GenerateMinimumColorForAll();
            break;
            case asUvMode:
                Lumos.StartOrRestart(lsqBrightOff);
            break;
            case asMute:
                TmrAutoOff.Stop();
                break;
            case asUSB:
                ProcessLed.Stop();
                ProcessLed.Off();
                CrystalBacklight.SetColorForAll(clBlack);
            break;
        default: break;
        }
        PrevState = State;
        // execute when entering a new state:
        switch(ANewState) {
            case asUSB:
                TmrON.Stop();
                TmrOFF.Stop();
                LED_Processor.SetAllWhite(FadingIntensity, FadingProcessTime, FadingPause);
//                CrystalBacklight.SetColorForAll(FullChargiringClr);
                break;

            case asFlash: // WakeUp
                LED_Processor.SetAllWhite(FlashIntensity, FlashProcessTime, FlashPause);
//                Lumos.StartOrRestart(lsqStartFlash);
                Printf("Start\r");
                break;
            case asWork:
                CrystalBacklight.GanarateDistributedColor();
                TmrGanariteCrystalClr.StartOrRestart(TIME_MS2I(Random::Generate(Crystal_ProcTimeMin_def, Crystal_ProcTimeMax_def)));
                break;
            case asBright:
                TmrGanariteCrystalClr.Stop();
                CrystalBacklight.SetColorForAll(Crystal_BrightClr);
//                if (LowPowerMode)
//                    Lumos.StartOrRestart(lsqBrightLow);
//                else
//                    Lumos.StartOrRestart(lsqBrightHigh);
                break;
            case asUvMode:
                TmrGanariteCrystalClr.Stop();
                CrystalBacklight.SetColorForAll(Crystal_UvAddtnClr);
                Lumos.StartOrRestart(lsqUvHigh);
                break;
            case asMute:
                TmrGanariteCrystalClr.Stop();
                LED_Processor.SetAllWhite(FadingIntensity, FadingProcessTime, FadingPause);
                TmrAutoOff.StartOrRestart();
                break;
            case asFading:
                LED_Processor.SetAllWhite(FadingIntensity, FadingProcessTime, FadingPause);
                Lumos.SetupSeqEndEvt(evtIdAllLedsDone);
                break;
            default: break;
        }
        State = ANewState;
//        Printf("NewState=%u (Prev=%u)\r", State, PrevState);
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
    static bool FirstConversion = true;
    if (!FirstConversion) {
        // Battery level indication
        uint8_t BattPercent = mV2PercentLiIon(VBat);
        if (IsCharging) {
//            Printf("Charging: VPwr=%u VBat=%u\r", VPwr, VBat);
            // Fast Charging indication
            if (VPwr > 7000 and ChargeMode != cmFast) {
                Printf("Fast Charging\r");
                FastChgEnPin.SetHi();
                ChargeMode = cmFast;
                ProcessLed.StartOrContinue(lbsqFastCharging);
                CrystalBacklight.SetColorForAll(FastChargiringClr);
            } else if (VPwr < 6000 and ChargeMode != cmSlow) {
                Printf("Slow Charging\r");
                FastChgEnPin.SetLo();
                ChargeMode = cmSlow;
                ProcessLed.StartOrContinue(lbsqCharging);
                CrystalBacklight.SetColorForAll(SlowChargiringClr);
            }
//            if (ChargeMode == cmSlow) {
                if (BattPercent < 100 and ChgLvlStatus != clLow) {
                    ChgLvlStatus = clLow;
                }
                else if (BattPercent == 100 and ChgLvlStatus != clHigh) {
                    ChgLvlStatus = clHigh;
                    CrystalBacklight.SetColorForAll(HighChargiringClr);
                }
//            }
        }
        else {
//            Printf("VBat=%u (%u prcnt)\r", VBat, BattPercent);
            if (BattPercent <= 1 and !LowPowerMode) { // Low Power Mode
                LowPowerMode = true;
                LowBattSignal = true;
                Printf("Low Power Mode\r");
    //            if (State == asBright)
    //                Lumos.StartOrRestart(lsqBrightLow);
            }
            if (ANY_OF_2 (State, asWork, asBright)) { // is Working
                if (BattPercent <= 1 and LowBattSignal)
                    Vibro.StartOrContinue(vsqBrrBrr);
    //            else if (BattPercent < 10 and State != asBright)
    //                    Vibro.StartOrContinue(vsqBrr);
            }
            if (BattPercent == 0 and State != asUSB) { // Low batt -> turn off
                Vibro.StartOrContinue(vsqBrrrr);
                chThdSleepMilliseconds(2000);
                ShutDown();
            }
        }
    }
    else {
        FirstConversion = false;
        Random::Seed(VRand);
        Printf("Rand<-%u\r", VRand);
    }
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
void ProcessCharging(PinSnsState_t *PState, uint32_t Len) {
    if((*PState == pssRising or *PState == pssHi) and !IsCharging) {
        IsCharging = true;
        Printf("Charging\r");
    }
    else if((*PState == pssFalling or *PState == pssLo) and IsCharging) {
        IsCharging = false;
        ChargeMode = cmNoCharge;
        ChgLvlStatus = clFull;
        ProcessLed.Stop();
        ProcessLed.On();
        CrystalBacklight.SetColorForAll(FullChargiringClr);
    }
}

void ShutDown() {
    Printf("Sleep\r");
//    if (Touch1_Pin.IsHi())
//        Touch1Rst();
    Acc.Standby();
    chThdSleepMilliseconds(100);
    chSysLock();
//    BackupSpc::WriteRegister(LEDsProf_BKP, LED_Processor.GetProfile());
    Sleep::EnableWakeup1Pin(); // USB
    Sleep::EnableWakeup2Pin(); // ACC & TouchSens1
    Sleep::EnterStandby();
    chSysUnlock();
}

#if 1 // ======================= Command processing ============================
uint8_t GetSetup(Cmd_t *PCmd, StaffSettings_t &FSett) {
    if(     PCmd->GetNextU8(&FSett.ClrMin.R) == retvOk and
            PCmd->GetNextU8(&FSett.ClrMin.G) == retvOk and
            PCmd->GetNextU8(&FSett.ClrMin.B) == retvOk and
            PCmd->GetNextU8(&FSett.ClrMax.R) == retvOk and
            PCmd->GetNextU8(&FSett.ClrMax.G) == retvOk and
            PCmd->GetNextU8(&FSett.ClrMax.B) == retvOk and
            PCmd->GetNextU16(&FSett.ProcTimeMin) == retvOk and
            PCmd->GetNextU16(&FSett.ProcTimeMax) == retvOk
        ) return retvOk;
    else return retvFail;
}
void PrintSetup(Shell_t *PShell, StaffSettings_t &Stp) {
    PShell->Print("%u %u %u   %u %u %u   %u %u\r",
        Stp.ClrMin.R, Stp.ClrMin.G, Stp.ClrMin.B,
        Stp.ClrMax.R, Stp.ClrMax.G, Stp.ClrMax.B,
        Stp.ProcTimeMin, Stp.ProcTimeMax
        );
}
void OnCmd(Shell_t *PShell) {
    Cmd_t *PCmd = &PShell->Cmd;
    // Handle command
    if(PCmd->NameIs("Ping")) PShell->Ok();
    else if(PCmd->NameIs("Version")) PShell->Print("%S %S\r\n", APP_NAME, XSTRINGIFY(BUILD_TIME));
    else if(PCmd->NameIs("mem")) PrintMemoryInfo();

    else if(PCmd->NameIs("ScanI2C")) {
//        i2c1.ScanBus(PShell);
        PShell->Ok();
    }
    else if(PCmd->NameIs("Touch1Rst")) {
        Touch1Rst();
        PShell->Ok();
    }
    else if(PCmd->NameIs("VibroTest")) {
        Vibro.StartOrContinue(vsqBrrBrr);
        PShell->Ok();
    }
    else if(PCmd->NameIs("PrintVoltage")) {
        PShell->Print("VPwr=%umV VBat=%umV(%uPrcnt)\r", VPwr, VBat, mV2PercentLiIon(VBat));
    }
    else if(PCmd->NameIs("GetState")) {
        PShell->Print("AppState=%u\r", State);
    }

    else if(PCmd->NameIs("SetAccFilt")) {
        uint8_t k = 0;
        if (PCmd->GetNextU8(&k) == retvOk) {
            LpfAccX.Reset();
            LpfAccY.Reset();
            LpfAccZ.Reset();
            LpfAccX.SetCoeff(k);
            LpfAccY.SetCoeff(k);
            LpfAccZ.SetCoeff(k);
            PShell->Ok();
        } else PShell->Print("BadParam\r");
    }

    else if(PCmd->NameIs("SetLumos")) {
        uint32_t ALumos = 0;
        if (PCmd->GetNext<uint32_t>(&ALumos) == retvOk) {
            Lumos.Set(ALumos);
            PShell->Ok();
        } else PShell->Print("BadParam\r");
    }
#if 1
    else if(PCmd->NameIs("SetAllColor")) {
        Color_t Clr;
        uint16_t ProcessTime = 0;
        uint8_t Result = retvOk;
        Result |= PCmd->GetClrRGB(&Clr);
        PCmd->GetNext<uint16_t>(&ProcessTime);
        if (Result == retvOk) {
            TmrGanariteCrystalClr.Stop();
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

    else if(PCmd->NameIs("NextSetup")) {
        PrintSetup(PShell, Settings.GetNext());
    }
    else if(PCmd->NameIs("PrevSetup")) {
        PrintSetup(PShell, Settings.GetPrev());
    }
    else if(PCmd->NameIs("AddSetup")) {
        StaffSettings_t FSett;
        if(GetSetup(PCmd, FSett) == retvOk and FSett.IsOk()) {
            if(Settings.Add(FSett) == retvOk) PShell->Ok();
            else PShell->Overflow();
        }
        else PShell->BadParam();
    }
    else if(PCmd->NameIs("ClearSetups")) {
        Settings.Clear();
        PShell->Ok();
    }
    else if(PCmd->NameIs("GetSetups")) {
        uint32_t Cnt = Settings.Cnt();
        for(uint32_t i=0; i<Cnt; i++) {
            StaffSettings_t &Stp = Settings[i];
            PrintSetup(PShell, Stp);
        }
    }
    else if(PCmd->NameIs("SaveSetups")) {
        if(Settings.Save() == retvOk) PShell->Ok();
        else PShell->Failure();
    }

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
    else if(PCmd->NameIs("GetLedsCnt")) {
        PShell->Print("Total LEDs Cnt %u\r", Tota_LedCnt);
    }

#if 1 // ==== FW Update ====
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
    else PShell->Print("CmdUnknown '%S'\r", PCmd->Name);
}
#endif
