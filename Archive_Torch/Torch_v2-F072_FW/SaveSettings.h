/*
 * SaveSettings.h
 *
 *  Created on: 1 февр. 2021 г.
 *      Author: Bee-bee-mama
 */

#pragma once

#include "SaveToFlash.h"
#include "LED_Processor.h"


#define DefFlagVal  0x12345678
// INT_MAX          0x7fffffff
union Settings_t {
    uint32_t DWord32;
    union {
    	ColorWS_t Color;
		struct {
			uint16_t ProcessTime_min;
			uint16_t ProcessTime_max;
		};
    };
};
Settings_t Settings[4];

void LoadLedSettings() {
    Flash::Load(&Settings[0].DWord32, sizeof(Settings));
    if (Settings[0].DWord32 != DefFlagVal) {
    	Settings[0].DWord32 = DefFlagVal;
    	LED_Processor.SetProcessTime(ProcessTime_min_def, ProcessTime_max_def);
    	LED_Processor.SetColorInterval(Color_min_def, Color_max_def);
        Printf("Load default settings\r");
    } else {
    	LED_Processor.SetProcessTime(Settings[1].ProcessTime_min, Settings[1].ProcessTime_max);
    	LED_Processor.SetColorInterval(Settings[2].Color, Settings[3].Color);
        Printf("Load settings:\r");
        Printf("  ProcessTime[mS] min %u, max %u\r", Settings[1].ProcessTime_min, Settings[1].ProcessTime_max);
        Printf("  Color min [R G B] %u %u %u\r", Settings[2].Color.R, Settings[2].Color.G, Settings[2].Color.B);
        Printf("  Color max [R G B] %u %u %u\r", Settings[3].Color.R, Settings[3].Color.G, Settings[3].Color.B);
    }
}
void SaveLedSettings() {
	LED_Processor.GetProcessTime(&Settings[1].ProcessTime_min, &Settings[1].ProcessTime_max);
	LED_Processor.GetColorInterval(&Settings[2].Color, &Settings[3].Color);
	Flash::Save(&Settings[0].DWord32, sizeof(Settings));
    Printf("Settings saved\r");
}
