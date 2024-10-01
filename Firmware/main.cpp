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
#include "FwUpdateF072.h"
#include "ee_i2c.h"
#include "board.h"
//#include "lis3dh.h"
//#include "lis3mdl.h"
//#include "radio_lvl1.h"
#include "LED_Processor.h"


#if 1 // ======================== Variables and defines ========================
// Forever
EvtMsgQ_t <EvtMsg_t, MAIN_EVT_Q_LEN> EvtQMain;
// Hoard of UARTs
static const UartParams_t CmdUartParams(115200, CMD_UART_PARAMS);
// Control
CmdUart_t Uart{CmdUartParams};

PinInput_t WKUP { COMMON_WKUP_PIN };
PinInput_t TouchSens_Pin { TOUCH1_PIN };
PinOutput_t Pwr33Pin { PWR3V3_EN_PIN };
LedSmooth_t Lumos{LUMOS_PIN, 500};

//LedBlinker_t InfoLed{INFO_LED};
TmrKL_t TmrOneS {TIME_MS2I(1000), evtIdEverySecond, tktPeriodic};
TmrKL_t TmrON {TIME_MS2I(ON_delay_MS), evtIdOnTimeOut, tktOneShot};
TmrKL_t TmrOFF {TIME_MS2I(OFF_delay_MS), evtIdOffTimeOut, tktOneShot};
TmrKL_t TmrGanariteCrystalClr   {evtIdCrystalDone, tktOneShot};
TmrKL_t TmrGanariteHeadClr      {evtIdHeadDone, tktOneShot};
TmrKL_t TmrGanariteStaffClr     {evtIdStaffDone, tktOneShot};

void OnCmd(Shell_t *PShell);
void ITask();

// Variables


#if 1// State machine
enum AppState_t {
    asOff, asInitRand, asUSB, asFlash, asLEDwork, asLEDbright, asFading
};
AppState_t State = asOff;
//static void SetState(AppState_t ANewState);
#endif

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
static uint32_t VBat;

const AdcSetup_t AdcSetup = {
        .SampleTime = ADC_SAMPLE_TIME,
        .Oversampling = (AdcSetup_t::Oversampling_t)ADC_SAMPLE_CNT,
        .DoneCallback = OnAdcDoneI,
        .Channels = {
                {ADC_BATT_PIN},
                {ADC_PWR_PIN},
                {ADC_RAND_PIN},
                {nullptr, 0, ADC_VREFINT_CHNL}
        }
};
#endif

int main(void) {
#if FROM_BOOT
    MoveVectorTable();
#endif
    // Start Watchdog. Will reset in main thread by periodic 1 sec events.
    Iwdg::InitAndStart(4500);
    // ==== Init Clock system ====

    Clk.EnablePrefetch();
//    Clk.SetupFlashLatency(20);
//    bool QuartzIsOk = false;
//    if(Clk.EnableHSE() == retvOk) {
//        Clk.SetupPLLSrc(plsHSEdivPREDIV); // 4MHz
//        if(Clk.SetupPLLDividers(3, pllMul5) == retvOk) { // 12 / 3 * 5 = 20MHz
//            Clk.SetupBusDividers(ahbDiv1, apbDiv1);
//            QuartzIsOk = (Clk.SwitchTo(csPLL) == retvOk);
//        }
//    }
    Clk.UpdateFreqValues();

    // === Init OS ===
    halInit();
    chSysInit();
    EvtQMain.Init();

    // ==== Init hardware ====
    Uart.Init();
    Printf("\r%S %S\r\n", APP_NAME, XSTRINGIFY(BUILD_TIME));
//    if (QuartzIsOk) Printf("Quartz Ok\r\n");
//    else Printf("No Quartz\r\n");
    Clk.PrintFreqs();

    // CRC
//    Crc::InitHWDMA();

//    SimpleSensors::Init(); // Buttons

    TmrOneS.StartOrRestart();

    // Init ADC and start battery measurement
#if ADC_REQUIRED
    Adc.Init();
    Adc.StartPeriodicMeasurement(2);
#endif // ADC

    ITask(); // Main cycle
}


__noreturn
void ITask() {
    while(true) {
        EvtMsg_t Msg = EvtQMain.Fetch(TIME_INFINITE);
        switch(Msg.ID) {

			case evtIdEverySecond: {
				Iwdg::Reload();

				uint8_t Percent = mV2PercentLiIon(VBat);
				Printf("VBat: %umV; Percent: %u\r", VBat, Percent);
			}break;

            case evtIdShellCmdRcvd:
                while(((CmdUart_t*)Msg.Ptr)->TryParseRxBuff() == retvOk) OnCmd((Shell_t*)((CmdUart_t*)Msg.Ptr));
                break;

            case evtIdButtons:
//                Printf("Btn %u %u\r", Msg.BtnEvtInfo.BtnID, Msg.BtnEvtInfo.Type);
                break;
#if ADC_REQUIRED
            case evtIdAdcRslt: OnMeasurementDone(); break;
#endif // ADC
            default: Printf("Unhandled Msg %u\r", Msg.ID); break;
        } // switch
    } // while true
}

#if 1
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
    uint32_t VRef=0, VBatAdc=0;
    uint16_t *p = FBuf.data();
    for(uint32_t i=0; i<N; i++) {
        VRef += *p++;
        VBatAdc += *p++;
    }
    VRef = VRef >> 4;
    VBatAdc = VBatAdc >> 4;
    VBat = 2 * Adc.Adc2mV(VBatAdc, VRef); // *2 due to res divider
//    Printf("%u %u %u %u; %u %u %u\r",
//            FBuf[0], FBuf[1], FBuf[2], FBuf[3],
//            VRef, VBatAdc, VBat);
}
#endif // ADC

#if 1 // ======================= Command processing ============================
void OnCmd(Shell_t *PShell) {
    Cmd_t *PCmd = &PShell->Cmd;
    // Handle command
    if(PCmd->NameIs("Ping")) PShell->Ok();
    else if(PCmd->NameIs("Version")) PShell->Print("Version: %S %S\r\n", APP_NAME, XSTRINGIFY(BUILD_TIME));
    else if(PCmd->NameIs("mem")) PrintMemoryInfo();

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

    else
        Printf("CmdUnknown '%S'\r", PCmd->Name);
}
#endif
