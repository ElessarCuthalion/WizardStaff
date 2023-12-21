
#include "hal.h"
#include "board.h"
#include "MsgQ.h"
#include "uart.h"
#include "shell.h"
#include "kl_lib.h"
#include "led.h"
#include "Sequences.h"
#include "usb_cdc.h"
#include "buttons.h"
#include "PinSnsSettings.h"
#include "kl_adc.h"
#include "ee_i2c.h"
#include "usb_cdc.h"
//#include "radio_lvl1.h"
//#include "lis3dh.h"
//#include "lis3mdl.h"
#include "LED_Processor.h"
#include "SaveSettings.h"
#include "LED_Config.h"

#define Debug

#if 1 // ======================== Variables and defines ========================
// Forever
EvtMsgQ_t<EvtMsg_t, MAIN_EVT_Q_LEN> EvtQMain;
static const UartParams_t CmdUartParams(115200, CMD_UART_PARAMS);
CmdUart_t Uart{&CmdUartParams};

//PinInput_t WKUP { WKUP_pin };
PinInput_t TouchSens_Pin { AT_out_PIN };
PinInput_t Sens5V_Pin { SNS_5V_PIN };
PinOutput_t Pwr33Pin { PWR3V3_EN_PIN };
PinOutput_t BattMeasEN_Pin { BattMeas_EN_PIN };
PinOutput_t DC5VEN_Pin { MP_MODE_PIN };
PinOutput_t AT_mode { AT_mode_PIN };
LedSmooth_t Lumos{LUMOS_PIN, 500};

// Timers
TmrKL_t TmrON {MS2ST(ON_delay_MS), evtIdOnTimeOut, tktOneShot};
TmrKL_t TmrOFF {MS2ST(OFF_delay_MS), evtIdOffTimeOut, tktOneShot};
static TmrKL_t TmrOneSecond {MS2ST(1000), evtIdEverySecond, tktPeriodic};
TmrKL_t TmrGanariteCrystalClr   {evtIdCrystalDone, tktOneShot};
TmrKL_t TmrGanariteHeadClr      {evtIdHeadDone, tktOneShot};
TmrKL_t TmrGanariteStaffClr     {evtIdStaffDone, tktOneShot};

//Lis3d_t Acc;
//Lis3m_t Magnet;
void IIrqHandler();
const PinIrq_t LisIrq(ACC_INT_PIN, IIrqHandler);

// LED's
LED_Processor_t LED_Processor;
Backlight_t CrystalBacklight;
Backlight_t HeadBacklight;
Backlight_t StaffBacklight;

enum AppState_t {
    asOff, asInitRand, asUSB, asFlash, asLEDwork, asLEDbright, asFading
};
AppState_t State = asOff;

bool AdcFirstConv = true;

void ITask();
void OnCmd(Shell_t *PShell);
//static void BtnHandler(BtnsID_t Btn, BtnEvt_t Evt);
static void BtnHandler(BtnEvt_t Evt);
void WakeUp();
void ShutDown();
//static void SetState(AppState_t ANewState);
#endif

void IIrqHandler() {
//void Lis3d_t::IIrqHandler() {
    PrintfI("AccIRQ\r");
//    chThdResumeI(&PMainThd, evtIdACC_DREADY);
}


int main(void) {
    // Start Watchdog. Will reset in main thread by periodic 1 sec events.
//    Iwdg::InitAndStart(4500);
//    Iwdg::DisableInDebug();

    // ==== Init Clock system ====
#if USB_REQUIRED
    Clk.EnablePrefetch();
//    Clk.SetupFlashLatency(48000000);
//    Clk.SwitchTo(csHSI48);
#endif
    Clk.UpdateFreqValues();

    // === Init OS ===
    halInit();
    chSysInit();

    // ==== Init hardware ====
    EvtQMain.Init();
    SYSCFG->CFGR1 |= SYSCFG_CFGR1_USART2_DMA_RMP;   // for UART2_DMA_TX STREAM7 and UART2_DMA_RX STREAM6
//    SYSCFG->CFGR1 |= SYSCFG_CFGR1_USART1TX_DMA_RMP; // for UART1_DMA_TX STREAM4
//    SYSCFG->CFGR1 |= SYSCFG_CFGR1_USART1RX_DMA_RMP; // for UART1_DMA_RX STREAM5
//    SYSCFG->CFGR1 |= SYSCFG_CFGR1_USART3_DMA_RMP;   // for UART3_DMA_TX STREAM2
//    SYSCFG->CFGR1 |= SYSCFG_CFGR1_I2C1_DMA_RMP;     // for I2C2_DMA_TX STREAM6, I2C2_DMA_RX STREAM7
    Uart.Init();
    Printf("\r%S %S\r", APP_NAME, XSTRINGIFY(BUILD_TIME));
    Clk.PrintFreqs();
//    PMainThd = chThdGetSelfX();

#ifndef Debug // Lock firmware
    if(Flash::FirmwareIsLocked()) {
        Printf("Not locked, locking\r");
        chThdSleepMilliseconds(450);
        Flash::LockFirmware();
    }
#endif

    // Buttons, Sensors
    SimpleSensors::Init();

    // Adc
    BattMeasEN_Pin.Init();
    BattMeasEN_Pin.SetLo();     // Battery measurement enadled
    PinSetupAnalog(ADC_BAT_PIN);
    PinSetupAnalog(ADC_RAND_PIN);
    Adc.Init();
    Adc.EnableVRef();
//    TmrAdc.InitAndStart();
//    chSysLock();
    Adc.StartMeasurement();
//    chSysUnlock();

    // Power pin
    Pwr33Pin.Init();
    Pwr33Pin.SetLo();    // Peripheral 3V3 power ON
    DC5VEN_Pin.Init();
    if (!Sens5V_Pin.IsHi()) {// при активации USB не устанавливать DC5VEN_Pin (режим заряда)
        DC5VEN_Pin.SetHi();  // DC/DC 5V mode enadled
#ifndef Debug
    if (TouchSens_Pin.IsHi())
        TmrON.StartOrRestart();
    else ShutDown();
#endif
    }
    chThdSleepMilliseconds(100);    // Let power to stabilize

    // LEDs
    LED_Processor.Init();
    if(Sleep::WasInStandby()) {
        Printf("WakeUp\r");
        Sleep::DisableWakeup1Pin();
        Sleep::ClearStandbyFlag();
        LED_Processor.SetProfile((LEDsProfile_t)BackupSpc::ReadRegister(LEDsProf_BKP));
        BackupSpc::DisableAccess();
    }
    else {
        Printf("PowerON\r");
        LED_Processor.SetProfile(DEF_LEDsProf);
    }
	LoadLedSettings();

    LED_Processor.SetLedsQuantity(Staff_LedCnt+Head_LedCnt+Crystal_LedCnt);
    // Staff
    StaffBacklight.SetLEDsNumbers(0, Staff_LedCnt);
    StaffBacklight.SetColorInterval(Staff_ColorMin_def, Staff_ColorMax_def);
    StaffBacklight.SetProcessTime(Staff_ProcTimeMin_def, Staff_ProcTimeMax_def);
    // Head
    HeadBacklight.SetLEDsNumbers(Staff_LedCnt, Head_LedCnt);
    HeadBacklight.SetColorInterval(Head_ColorMin_def, Head_ColorMax_def);
    HeadBacklight.SetProcessTime(Head_ProcTimeMin_def, Head_ProcTimeMax_def);
//    HeadBacklight1.SetLEDsNumbers(Staff_LedCnt, Head_LedCnt);
//    HeadBacklight1.SetColorInterval(Head_ColorMin_def, Head_ColorMax_def);
//    HeadBacklight1.SetProcessTime(Head_ProcTimeMin_def, Head_ProcTimeMax_def);
//    HeadBacklight2.SetLEDsNumbers(Staff_LedCnt+(Head_LedCnt*1), Head_LedCnt);
//    HeadBacklight2.SetColorInterval(Head_ColorMin_def, Head_ColorMax_def);
//    HeadBacklight2.SetProcessTime(Head_ProcTimeMin_def, Head_ProcTimeMax_def);
//    HeadBacklight3.SetLEDsNumbers(Staff_LedCnt+(Head_LedCnt*2), Head_LedCnt);
//    HeadBacklight3.SetColorInterval(Head_ColorMin_def, Head_ColorMax_def);
//    HeadBacklight3.SetProcessTime(Head_ProcTimeMin_def, Head_ProcTimeMax_def);
//    HeadBacklight4.SetLEDsNumbers(Staff_LedCnt+(Head_LedCnt*3), Head_LedCnt);
//    HeadBacklight4.SetColorInterval(Head_ColorMin_def, Head_ColorMax_def);
//    HeadBacklight4.SetProcessTime(Head_ProcTimeMin_def, Head_ProcTimeMax_def);
    // Crystal
    CrystalBacklight.SetLEDsNumbers(Staff_LedCnt+Head_LedCnt, Crystal_LedCnt);
    CrystalBacklight.SetColorInterval(Crystal_ColorMin_def, Crystal_ColorMax_def);
    CrystalBacklight.SetProcessTime(Crystal_ProcTimeMin_def, Crystal_ProcTimeMax_def);

    Printf("Total LED CNT %u\r", Staff_LedCnt+Head_LedCnt+Crystal_LedCnt);

    Lumos.Init();

//    TmrOneSecond.StartOrRestart();

    // Acc
//    i2c1.Init();
//    if (Acc.Init() == retvOk) {
//        Printf("Acc Ok\r");
////        TmrACC.StartOrRestart();
//        LisIrq.Init(ttRising);
//        LisIrq.EnableIrq(IRQ_PRIO_LOW);
//    }

//    if (Magnet.Init() == retvOk) {
//        Printf("Magnet Ok\r");
//    }

//    if(Radio.Init() == retvOk) {
//        Printf("Radio Ok\r");
//    }

    // Sensor
#ifndef RADIO_EN
    AT_mode.Init();
    AT_mode.SetHi(); // AT mode = 1
#endif

#if USB_REQUIRED
    UsbCDC.Init();
#endif

#ifdef Debug
    WakeUp();
#endif

    // Main cycle
    ITask();
}

__noreturn
void ITask() {
    while(true) {
        EvtMsg_t Msg = EvtQMain.Fetch(TIME_INFINITE);
        switch(Msg.ID) {

        case evtIdEverySecond:
        		Iwdg::Reload();
				break;

        	case evtIdOnTimeOut:
				WakeUp();
				TmrOFF.StartOrRestart(); // на случай ложного срабатывания
				break;
        	case evtIdOffTimeOut:
				State = asFading;
				LED_Processor.SetAllWhite(FadingIntensity, FadingProcessTime, FadingPause);
				break;

            case evtIdCrystalDone: {
                switch(State) {
                    case asLEDwork:
                    case asLEDbright:
                        uint16_t ProcessTime_min, ProcessTime_max;
//                        CrystalBacklight.GenerateMinimumColor();
                        CrystalBacklight.GanariteDistributedColor();
                        CrystalBacklight.GanariteDistributedColor();
                        CrystalBacklight.GenerateProcessTimes();
                        CrystalBacklight.GetProcessTime(&ProcessTime_min, &ProcessTime_max);
                        TmrGanariteCrystalClr.StartOrRestart(MS2ST((ProcessTime_min+ProcessTime_max)/2));
                        break;
                    default: break;
                    }
                }
                break;
            case evtIdHeadDone: {
                switch(State) {
                    case asLEDwork:
                        uint16_t ProcessTime_min, ProcessTime_max;
                        HeadBacklight.GenerateMinimumColorForAll();
                        HeadBacklight.GanariteDistributedColor();
                        HeadBacklight.GetProcessTime(&ProcessTime_min, &ProcessTime_max);
                        TmrGanariteHeadClr.StartOrRestart(MS2ST((ProcessTime_min+ProcessTime_max)/2));
                        break;
                    default: break;
                    }
                }
                break;
            case evtIdStaffDone: {
                switch(State) {
                    case asLEDwork:
                    case asLEDbright:
                        uint16_t ProcessTime_min, ProcessTime_max;
                        StaffBacklight.GenerateColorForAll();
                        StaffBacklight.GenerateProcessTimes();
                        StaffBacklight.GetProcessTime(&ProcessTime_min, &ProcessTime_max);
                        TmrGanariteStaffClr.StartOrRestart(MS2ST((ProcessTime_min+ProcessTime_max)/2)); //ProcessTime_min+ProcessTime_max)/2
                        break;
                    default: break;
                    }
                }
                break;

        	case evtIdLedsEnd: {
        		Printf("LedsEnd\r");
	        } break;
        	case evtIdAllLedsDone: {
//        		Printf("LedsDone\r");
	            switch(State) {
	                case asFlash:
//	                	LED_Processor.SetAllWhite(StartIntensity, StartProcessTime, StartPause);
	                	TmrGanariteCrystalClr.StartOrRestart(MS2ST(Random::Generate(Crystal_ProcTimeMin_def, Crystal_ProcTimeMax_def)));
	                	TmrGanariteHeadClr.StartOrRestart(MS2ST(Random::Generate(Head_ProcTimeMin_def, Head_ProcTimeMax_def)));
	                	TmrGanariteStaffClr.StartOrRestart(MS2ST(Random::Generate(Staff_ProcTimeMin_def, Staff_ProcTimeMax_def)));
	                    State = asLEDwork;
	                    break;

	                case asFading:
	    				ShutDown();
	    	            break;
	            default: break;
	            }
	        } break;

            case evtIdRadioRx: {
                Printf("Rx: %d\r", Msg.Value);
            } break;

//            case evtIdACC_DREADY: {
//                Acc.ReadFIFO();
//                Accelerations_t a;
//                int16_t Buff[LIS3D_FIFO_LEVELS];
//                for (uint8_t i=0; i<LIS3D_FIFO_LEVELS; i++)
//                    Buff[i] = Acc.a[i].X;
//                a.X = FindMediana(&Buff[0], LIS3D_FIFO_LEVELS);
//                for (uint8_t i=0; i<LIS3D_FIFO_LEVELS; i++)
//                    Buff[i] = Acc.a[i].Y;
//                a.Y = FindMediana(&Buff[0], LIS3D_FIFO_LEVELS);
//                for (uint8_t i=0; i<LIS3D_FIFO_LEVELS; i++)
//                    Buff[i] = Acc.a[i].Z;
//                a.Z = FindMediana(&Buff[0], LIS3D_FIFO_LEVELS);
//                Printf("X %d, Y %d, Z %d\r\n", a.X, a.Y, a.Z);
//            } break;

			// ======= Commands =======
            case evtIdUsbNewCmd:
            case evtIdShellCmd:
                OnCmd((Shell_t*)Msg.Ptr);
                ((Shell_t*)Msg.Ptr)->SignalCmdProcessed();
                break;
            // ======= Buttons =======
            case evtIdButtons:
//                Printf("Btn: %u %u\r", Msg.BtnEvtInfo.BtnID, Msg.BtnEvtInfo.Type);
//            	BtnHandler((BtnsID_t)Msg.BtnEvtInfo.BtnID, Msg.BtnEvtInfo.Type);
                BtnHandler(Msg.BtnEvtInfo.Type);
                break;
#if ADC_REQUIRED
//			if(Evt & EVT_SAMPLING) {
//				Adc.StartMeasurement();
//			}
            case evtIdAdcRslt: {
				if(AdcFirstConv) { AdcFirstConv = false; Adc.StartMeasurement(); }
				else {
					uint16_t Vrand_adc = Adc.GetResult(ADC_RAND_CHNL, noFilt) & 0b111111;
					Printf("Start RAND vaule: %u\r", Vrand_adc);
					Random::Seed(Vrand_adc);
				} // if not big diff
            } break;
#endif
#if USB_REQUIRED  // ======= USB =======
            case evtIdUsbConnect:
                Printf("USB connect\r");
                State = asUSB;
                LED_Processor.Stop();
                TmrON.Stop();
                TmrOFF.Stop();
                chThdSleepMilliseconds(100);
                DC5VEN_Pin.SetLo();  // DC/DC 5V mode disadled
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
//                DC5VEN_Pin.SetHi();  // DC/DC 5V mode enadled
                UsbCDC.Disconnect();
                Clk.DisableCRS();
                ShutDown();
                break;
            case evtIdUsbReady:
                Printf("USB ready\r");
                break;
#endif
            default: break;
        } // switch
    } // while true
} // ITask()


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
//            	LED_Processor.SetAllWhite(Bright_Val, ProcessTime_max_def);
                Lumos.StartOrRestart(lsqBrightOn);
                HeadBacklight.SetColorForAll(clWhite);
                State = asLEDbright;
            }
//#if defined Torch_Color
//            if (Evt == beDoubleClick) {
//            	LED_Processor.SetAllWhite(MINintensity, SwitchProcessTime, SwitchPause);
//            	LED_Processor.ProfToggle();
//                State = asLEDwork;
//            }
//#endif
            break;

        case asLEDbright:
            if (Evt == beClick) {
//            	LED_Processor.SetAllWhite(MINintensity, ProcessTime_max_def);
//            	CrystalBacklight.GanariteDistributedColor();
                Lumos.StartOrRestart(lsqBrightOff);
//                HeadBacklight.SetColorForAll(clBlack);
                State = asLEDwork;
            }
//#if defined Torch_Color
//            if (Evt == beDoubleClick) {
//            	LED_Processor.SetAllWhite(MINintensity, SwitchProcessTime, SwitchPause);
//            	LED_Processor.ProfToggle();
//                State = asLEDwork;
//            }
//#endif
            break;

        default: break;
    } // switch
}

void WakeUp() {
//	LED_Processor.SetAllWhite(FlashIntensity, FlashProcessTime, FlashPause);
    LED_Processor.SetAllWhite(StartIntensity, StartProcessTime, StartPause);
	LED_Processor.Start();
    Lumos.StartOrRestart(lsqStartFlash);
    Printf("Start\r");
    State = asFlash;
    // Start Watchdog
    Iwdg::InitAndStart(1500);
    Iwdg::DisableInDebug();
    TmrOneSecond.StartOrRestart();
}
void ShutDown() {
    Printf("Sleep\r");
    chThdSleepMilliseconds(500);
    chSysLock();
    BackupSpc::EnableAccess();
    BackupSpc::WriteRegister(LEDsProf_BKP, LED_Processor.GetProfile());
    Sleep::EnableWakeup1Pin();
    Sleep::EnterStandby();
    chSysUnlock();
}

//void SetState(AppState_t ANewState) {
//    switch(ANewState) {
//        case asPowerOn:
//            Printf("PowerOn\r");
//            break;
//
//        default: break;
//    }
//    State = ANewState;
//}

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

#if 1 // ================= Command processing ====================
void OnCmd(Shell_t *PShell) {
	Cmd_t *PCmd = &PShell->Cmd;
    __attribute__((unused)) int32_t Data = 0;  // May be unused in some configurations
//    Printf("%S\r", PCmd->Name);
    // Handle command
    if(PCmd->NameIs("Ping")) {
        PShell->Ok();
    }
    else if(PCmd->NameIs("Version")) {
        PShell->Print("\r%S %S\r", APP_NAME, XSTRINGIFY(BUILD_TIME));
//        PShell->Print("LEDs CNT %u\r", LED_CNT);
        PShell->Ok();
    }
    else if(PCmd->NameIs("ScanI2C")) {
        i2c1.ScanBus(PShell);
        PShell->Ok();
    }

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
        uint8_t Number;
        uint8_t Result = retvOk;
        Result |= PCmd->GetNext<uint8_t>(&Number);
        Result |= PCmd->GetClrRGB(&Clr);
        PCmd->GetNext<uint16_t>(&ProcessTime);
        if (Result == retvOk) {
            LED_Processor.SetClusterByNumber(Number-1, Clr, ProcessTime);
            PShell->Ok();
        } else PShell->Print("BadParam\r");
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

    else if(PCmd->NameIs("SetHeadColor")) {
        Color_t Clr_min, Clr_max;
        uint8_t Result = retvOk;
        Result |= PCmd->GetClrRGB(&Clr_min);
        Result |= PCmd->GetClrRGB(&Clr_max);
        if (Result == retvOk) {
            HeadBacklight.SetColorForAll(clBlack);
            HeadBacklight.SetColorInterval(Clr_min, Clr_max);
//            HeadBacklight2.SetColorForAll(clBlack);
//            HeadBacklight2.SetColorInterval(Clr_min, Clr_max);
//            HeadBacklight3.SetColorForAll(clBlack);
//            HeadBacklight3.SetColorInterval(Clr_min, Clr_max);
//            HeadBacklight4.SetColorForAll(clBlack);
//            HeadBacklight4.SetColorInterval(Clr_min, Clr_max);
            PShell->Ok();
        } else PShell->Print("BadParam\r");
    }
    else if(PCmd->NameIs("SetHeadProcessTime")) {
        uint8_t Result = retvOk;
        uint16_t ProcessTime_min, ProcessTime_max;
        Result |= PCmd->GetNext<uint16_t>(&ProcessTime_min);
        Result |= PCmd->GetNext<uint16_t>(&ProcessTime_max);
        if (Result == retvOk) {
            HeadBacklight.SetProcessTime(ProcessTime_min, ProcessTime_max);
            PShell->Ok();
        } else PShell->Print("BadParam\r");
    }

    else if(PCmd->NameIs("SetStaffColor")) {
        Color_t Clr_min, Clr_max;
        uint8_t Result = retvOk;
        Result |= PCmd->GetClrRGB(&Clr_min);
        Result |= PCmd->GetClrRGB(&Clr_max);
        if (Result == retvOk) {
            StaffBacklight.SetColorForAll(clBlack);
            StaffBacklight.SetColorInterval(Clr_min, Clr_max);
            PShell->Ok();
        } else PShell->Print("BadParam\r");
    }
    else if(PCmd->NameIs("SetStaffProcessTime")) {
        uint8_t Result = retvOk;
        uint16_t ProcessTime_min, ProcessTime_max;
        Result |= PCmd->GetNext<uint16_t>(&ProcessTime_min);
        Result |= PCmd->GetNext<uint16_t>(&ProcessTime_max);
        if (Result == retvOk) {
            StaffBacklight.SetProcessTime(ProcessTime_min, ProcessTime_max);
            PShell->Ok();
        } else PShell->Print("BadParam\r");
    }

//    else if(PCmd->NameIs("SaveSettings")) {
//    	SaveLedSettings();
//        PShell->Ok();
//    }

//    else if(PCmd->NameIs("GetSettings")) {
//    	uint16_t ProcessTime_min;
//    	uint16_t ProcessTime_max;
//        ColorWS_t Color_MIN;
//        ColorWS_t Color_MAX;
//    	LED_Processor.GetProcessTime(&ProcessTime_min, &ProcessTime_max);
//    	LED_Processor.GetColorInterval(&Color_MIN, &Color_MAX);
//        PShell->Print("  ProcessTime[mS] min %u, max %u\r", ProcessTime_min, ProcessTime_max);
//        PShell->Print("  Color min [R G B] %u %u %u\r", Color_MIN.R, Color_MIN.G, Color_MIN.B);
//        PShell->Print("  Color max [R G B] %u %u %u\r", Color_MAX.R, Color_MAX.G, Color_MAX.B);
//        PShell->Ok();
//    }

    else PShell->Ack(retvCmdUnknown);
}
#endif
