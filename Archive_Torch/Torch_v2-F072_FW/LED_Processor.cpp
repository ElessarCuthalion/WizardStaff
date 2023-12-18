/*
 * LED_Processor.cpp
 *
 *  Created on: 10 ���. 2019 �.
 *      Author: Elessar
 */

#include "LED_Processor.h"

// Events
EvtMsgQ_t<LedMsg_t, MAIN_EVT_Q_LEN> EvtQLed;

// VirtualTimer callback
void TmrLed_t::IIrqHandler() {    // Call it inside callback
//    EvtMsg_t Msg(EvtId);
    EvtQLed.SendNowOrExitI(LedMsg_t(EvtId));
    if(TmrType == tktPeriodic) StartI();
}

IntelLeds_t LedWs;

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
static THD_WORKING_AREA(waLED_ProcessorThread, 256);
__attribute__((noreturn))
//static void LED_ProcessorThread(void *arg) {
static THD_FUNCTION(LED_ProcessorThread, arg) {
    chRegSetThreadName("LED_Processor");
    LED_Processor.ITask();
}

__attribute__((noreturn))
void LED_Processor_t::ITask() {
	static bool StatusWasDone = false;
    while(true) {
    	LedMsg_t Msg = EvtQLed.Fetch(TIME_INFINITE);
        switch(Msg.ID) {
            case evtIdLedProcessHandler: {
				uint8_t Status = 0;
				for (uint8_t i=0; i<Enabled_LEDs; i++) {
					Status |= ProcessHandler(Cluster[i].R.PCurrent_LUM, &Cluster[i].R.Desired_LUM, &Cluster[i].R.CounterIntensity, &Cluster[i].R.StepIntensity);
					Status |= ProcessHandler(Cluster[i].G.PCurrent_LUM, &Cluster[i].G.Desired_LUM, &Cluster[i].G.CounterIntensity, &Cluster[i].G.StepIntensity);
					Status |= ProcessHandler(Cluster[i].B.PCurrent_LUM, &Cluster[i].B.Desired_LUM, &Cluster[i].B.CounterIntensity, &Cluster[i].B.StepIntensity);
	//                if (i == CurrNum.R and )
						// если при текущем номере яаркость сравнялись:
	//                    TmrPause.StartIfNotRunning();
				}
				if (Status & psReady) { // если значение на хотя-бы одном из каналов изменилось
					LedWs.SetCurrentColors();
				}
				if ((Status == psDone) and !StatusWasDone) { // если текущая и заданная яркости всех каналов сравнялись
					StatusWasDone = true;
					EndSequence();
//	                TmrProcessHandler.Stop();
//	                TmrPause.Stop();
				} else if ((Status != psDone) and StatusWasDone)
					StatusWasDone = false;
            } break;

            case evtIdLedPauseTimeOut:
            	DoneSequence();
            	break;

            default: break;
        } // switch
    } // while true
}

void LED_Processor_t::SetColorByNumber(uint8_t AClusterNumber, ColorWS_t AColor, uint16_t AProcessTime) {
    Cluster[AClusterNumber].R.Desired_LUM = Attenuations(AColor.R, Attenuation);
    Cluster[AClusterNumber].G.Desired_LUM = Attenuations(AColor.G, Attenuation);
    Cluster[AClusterNumber].B.Desired_LUM = Attenuations(AColor.B, Attenuation);

    Cluster[AClusterNumber].R.StepIntensity = CalculateStepIntensity(*Cluster[AClusterNumber].R.PCurrent_LUM, Cluster[AClusterNumber].R.Desired_LUM, AProcessTime);
    Cluster[AClusterNumber].G.StepIntensity = CalculateStepIntensity(*Cluster[AClusterNumber].R.PCurrent_LUM, Cluster[AClusterNumber].G.Desired_LUM, AProcessTime);
    Cluster[AClusterNumber].B.StepIntensity = CalculateStepIntensity(*Cluster[AClusterNumber].R.PCurrent_LUM, Cluster[AClusterNumber].B.Desired_LUM, AProcessTime);
//        Uart.PrintfNow("Cluster %u CLR: R=%u, G=%u, B=%u\r", AClusterNumber, Cluster[AClusterNumber].R.Desired_LUM, Cluster[AClusterNumber].G.Desired_LUM, Cluster[AClusterNumber].B.Desired_LUM);
//        Uart.PrintfNow("Cluster %u CLR: R=%u, G=%u, B=%u; Step %u\r", AClusterNumber, Cluster[AClusterNumber].R.Desired_LUM, Cluster[AClusterNumber].G.Desired_LUM, Cluster[AClusterNumber].B.Desired_LUM, Cluster[AClusterNumber].R.StepIntensity);
}
void LED_Processor_t::SetClusterWhite(uint8_t AClusterNumber, uint16_t ALuminance, uint16_t AProcessTime) {
    Cluster[AClusterNumber].R.Desired_LUM = ALuminance;
    Cluster[AClusterNumber].R.StepIntensity = CalculateStepIntensity(*Cluster[AClusterNumber].R.PCurrent_LUM, ALuminance, AProcessTime);

    Cluster[AClusterNumber].G.Desired_LUM = ALuminance;
    Cluster[AClusterNumber].G.StepIntensity = CalculateStepIntensity(*Cluster[AClusterNumber].G.PCurrent_LUM, ALuminance, AProcessTime);

    Cluster[AClusterNumber].B.Desired_LUM = ALuminance;
    Cluster[AClusterNumber].B.StepIntensity = CalculateStepIntensity(*Cluster[AClusterNumber].B.PCurrent_LUM, ALuminance, AProcessTime);
}
void LED_Processor_t::SetAllWhite(uint16_t AIntensity, uint16_t AProcessTime, systime_t APause) {
//    TmrProcessHandler.StartIfNotRunning();
    for (uint8_t i=0; i<Enabled_LEDs; i++)
        SetClusterWhite(i, AIntensity, AProcessTime);
    SetPause(APause);
}

void LED_Processor_t::GenerateMinimumColors() {
    ColorWS_t NewColor;
    for (uint8_t i=0; i<Enabled_LEDs; i++) {
        NewColor.R = Attenuations(Random::Generate(0, Color_min.R), Attenuation);
        NewColor.G = Attenuations(Random::Generate(0, Color_min.G), Attenuation);
        NewColor.B = Attenuations(Random::Generate(0, Color_min.B), Attenuation);
        SetColorByNumber(i, NewColor, ProcessTime_min);
    }
    GeneratePause();
}
void LED_Processor_t::GanariteDistributedColor() {
    static Color8_t CurrNum;  // Current Number & Previous Number
    Color8_t PrevNum = CurrNum;
    switch(Profile) {
		case prWhite: {
		    uint16_t Val;
		    CurrNum.W = ExcludingRandom(0, Enabled_LEDs-1, PrevNum.W);

            Val = Attenuations(Random::Generate(0, Color_min.R), Attenuation);
			Cluster[PrevNum.W].R.Desired_LUM = Val;
			Cluster[PrevNum.W].G.Desired_LUM = Val;
			Cluster[PrevNum.W].B.Desired_LUM = Val;

			Val = Attenuations(Random::Generate(Color_min.R, Color_max.R), Attenuation);
			Cluster[CurrNum.W].R.Desired_LUM = Val;
			Cluster[CurrNum.W].G.Desired_LUM = Val;
			Cluster[CurrNum.W].B.Desired_LUM = Val;

			Val = CalculateStepIntensity(*Cluster[CurrNum.W].R.PCurrent_LUM, Cluster[CurrNum.W].R.Desired_LUM, Random::Generate(ProcessTime_min, ProcessTime_max));
			Cluster[CurrNum.W].R.StepIntensity = Val;
			Cluster[CurrNum.W].G.StepIntensity = Val;
			Cluster[CurrNum.W].B.StepIntensity = Val;
		} break;
		case prColor:
			CurrNum.R = ExcludingRandom(0, Enabled_LEDs-1, PrevNum.R);
			CurrNum.G = ExcludingRandom(0, Enabled_LEDs-1, PrevNum.G);
			CurrNum.B = ExcludingRandom(0, Enabled_LEDs-1, PrevNum.B);

			Cluster[PrevNum.R].R.Desired_LUM = Attenuations(Random::Generate(0, Color_min.R), Attenuation);
			Cluster[PrevNum.G].G.Desired_LUM = Attenuations(Random::Generate(0, Color_min.G), Attenuation);
			Cluster[PrevNum.B].B.Desired_LUM = Attenuations(Random::Generate(0, Color_min.B), Attenuation);

			Cluster[CurrNum.R].R.Desired_LUM = Attenuations(Random::Generate(Color_min.R, Color_max.R), Attenuation);
			Cluster[CurrNum.G].G.Desired_LUM = Attenuations(Random::Generate(Color_min.G, Color_max.G), Attenuation);
			Cluster[CurrNum.B].B.Desired_LUM = Attenuations(Random::Generate(Color_min.B, Color_max.B), Attenuation);

			Cluster[CurrNum.R].R.StepIntensity = CalculateStepIntensity(*Cluster[CurrNum.R].R.PCurrent_LUM, Cluster[CurrNum.R].R.Desired_LUM, Random::Generate(ProcessTime_min, ProcessTime_max));
			Cluster[CurrNum.G].G.StepIntensity = CalculateStepIntensity(*Cluster[CurrNum.G].G.PCurrent_LUM, Cluster[CurrNum.G].G.Desired_LUM, Random::Generate(ProcessTime_min, ProcessTime_max));
			Cluster[CurrNum.B].B.StepIntensity = CalculateStepIntensity(*Cluster[CurrNum.B].B.PCurrent_LUM, Cluster[CurrNum.B].B.Desired_LUM, Random::Generate(ProcessTime_min, ProcessTime_max));
	//            Uart.PrintfNow("DesiredClrPrev R%u G%u B%u\r", DesiredClr[PrevNum.R].R, DesiredClr[PrevNum.G].G, DesiredClr[PrevNum.B].B);
	//            Uart.PrintfNow("DesiredClr R%u G%u B%u\r", DesiredClr[CurrNum.R].R, DesiredClr[CurrNum.G].G, DesiredClr[CurrNum.B].B);
	//            Uart.PrintfNow("StepIntensity R%u G%u B%u\r", StepIntensity[CurrNum.R].R, StepIntensity[CurrNum.G].G, StepIntensity[CurrNum.B].B);
	//            Uart.PrintfNow("  IntensProcT R%u G%u B%u\r", StepIntensity[CurrNum.R].R*DesiredClr[CurrNum.R].R, StepIntensity[CurrNum.G].G*DesiredClr[CurrNum.G].G, StepIntensity[CurrNum.B].B*DesiredClr[CurrNum.B].B);
            break;
        default: break;
    }
    GeneratePause();
}
void LED_Processor_t::GenerateProcessTimes() {
//    if (!SettingsIncorrect)
    	for (uint8_t i=0; i<Enabled_LEDs; i++) {
            uint16_t ProcessTime_MS = Random::Generate(ProcessTime_min, ProcessTime_max);
            LED_Processor.Cluster[i].R.StepIntensity = CalculateStepIntensity(*Cluster[i].R.PCurrent_LUM, Cluster[i].R.Desired_LUM, ProcessTime_MS);
            LED_Processor.Cluster[i].G.StepIntensity = CalculateStepIntensity(*Cluster[i].G.PCurrent_LUM, Cluster[i].G.Desired_LUM, ProcessTime_MS);
            LED_Processor.Cluster[i].B.StepIntensity = CalculateStepIntensity(*Cluster[i].B.PCurrent_LUM, Cluster[i].B.Desired_LUM, ProcessTime_MS);
        }
}


// ================================ Inner use ==================================

void LED_Processor_t::Init(uint8_t AEnabled_LEDs) {
    LedWs.Init();
    Enabled_LEDs = AEnabled_LEDs;
    for (uint8_t i=0; i<Enabled_LEDs; i++) {
        Cluster[i].R.PCurrent_LUM = &LedWs.ICurrentClr[i].R;
        Cluster[i].G.PCurrent_LUM = &LedWs.ICurrentClr[i].G;
        Cluster[i].B.PCurrent_LUM = &LedWs.ICurrentClr[i].B;
    }

    // ==== GPIO init ====
    // ==== Timers ====

    // ==== Events ====
    EvtQLed.Init();
    // ==== Thread ====
//    PThread = chThdCreateStatic(waLED_ProcessorThread, sizeof(waLED_ProcessorThread), NORMALPRIO, (tfunc_t)LED_ProcessorThread, NULL);
    PThread = chThdCreateStatic(waLED_ProcessorThread, sizeof(waLED_ProcessorThread), NORMALPRIO, LED_ProcessorThread, NULL);
}


