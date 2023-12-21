/*
 * SaveSettings.h
 *
 *  Created on: 1 ����. 2021 �.
 *      Author: Bee-bee-mama
 */

#pragma once

#include "SaveToFlash.h"
#include "LED_Processor.h"
#include "LED_Config.h"

extern Backlight_t CrystalBacklight;
extern Backlight_t HeadBacklight;
extern Backlight_t StaffBacklight;

#define DefFlagVal  0x12345678
// INT_MAX          0x7fffffff
union SettingsBuff_t {
    uint32_t DWord32;
    union {
        Color8_t Color;
		struct {
			uint16_t ProcessTime_min;
			uint16_t ProcessTime_max;
		};
    };
};
SettingsBuff_t Settings[10];

void LoadLedSettings() {
    Flash::Load(&Settings[0].DWord32, sizeof(Settings));
    if (Settings[0].DWord32 != DefFlagVal) {
    	Settings[0].DWord32 = DefFlagVal;
        // Staff
        StaffBacklight.SetLEDsNumbers(0, Staff_LedCnt);
        StaffBacklight.SetColorInterval(Staff_ColorMin_def, Staff_ColorMax_def);
        StaffBacklight.SetProcessTime(Staff_ProcTimeMin_def, Staff_ProcTimeMax_def);
        // Head
        HeadBacklight.SetLEDsNumbers(Staff_LedCnt, Head_LedCnt);
        HeadBacklight.SetColorInterval(Head_ColorMin_def, Head_ColorMax_def);
        HeadBacklight.SetProcessTime(Head_ProcTimeMin_def, Head_ProcTimeMax_def);
        // Crystal
        CrystalBacklight.SetLEDsNumbers(Staff_LedCnt+Head_LedCnt, Crystal_LedCnt);
        CrystalBacklight.SetColorInterval(Crystal_ColorMin_def, Crystal_ColorMax_def);
        CrystalBacklight.SetProcessTime(Crystal_ProcTimeMin_def, Crystal_ProcTimeMax_def);
        Printf("Load default settings\r");
    } else {
        Color_t TempColor_min, TempColor_max;
    	CrystalBacklight.SetProcessTime(Settings[1].ProcessTime_min, Settings[1].ProcessTime_max);
    	TempColor_min.DWord32 = Settings[2].Color.DWord32;
    	TempColor_max.DWord32 = Settings[3].Color.DWord32;
    	CrystalBacklight.SetColorInterval(TempColor_min, TempColor_max);
        Printf("Load Crystal settings:\r");
        Printf("  ProcessTime[mS] min %u, max %u\r", Settings[1].ProcessTime_min, Settings[1].ProcessTime_max);
        Printf("  Color min [R G B] %u %u %u\r", Settings[2].Color.R, Settings[2].Color.G, Settings[2].Color.B);
        Printf("  Color max [R G B] %u %u %u\r", Settings[3].Color.R, Settings[3].Color.G, Settings[3].Color.B);

        HeadBacklight.SetProcessTime(Settings[4].ProcessTime_min, Settings[4].ProcessTime_max);
        TempColor_min.DWord32 = Settings[5].Color.DWord32;
        TempColor_max.DWord32 = Settings[6].Color.DWord32;
        HeadBacklight.SetColorInterval(TempColor_min, TempColor_max);

        StaffBacklight.SetProcessTime(Settings[7].ProcessTime_min, Settings[7].ProcessTime_max);
        TempColor_min.DWord32 = Settings[8].Color.DWord32;
        TempColor_max.DWord32 = Settings[9].Color.DWord32;
        StaffBacklight.SetColorInterval(TempColor_min, TempColor_max);
    }
}

void SaveLedSettings() {
    Color_t TempColor_min, TempColor_max;
    CrystalBacklight.GetProcessTime(&Settings[1].ProcessTime_min, &Settings[1].ProcessTime_max);
    TempColor_min.DWord32 = Settings[2].Color.DWord32;
    TempColor_max.DWord32 = Settings[3].Color.DWord32;
    CrystalBacklight.GetColorInterval(&TempColor_min, &TempColor_max);

    HeadBacklight.GetProcessTime(&Settings[4].ProcessTime_min, &Settings[4].ProcessTime_max);
    TempColor_min.DWord32 = Settings[5].Color.DWord32;
    TempColor_max.DWord32 = Settings[6].Color.DWord32;
    HeadBacklight.GetColorInterval(&TempColor_min, &TempColor_max);

    StaffBacklight.GetProcessTime(&Settings[7].ProcessTime_min, &Settings[7].ProcessTime_max);
    TempColor_min.DWord32 = Settings[8].Color.DWord32;
    TempColor_max.DWord32 = Settings[9].Color.DWord32;
    StaffBacklight.GetColorInterval(&TempColor_min, &TempColor_max);

	Flash::Save(&Settings[0].DWord32, sizeof(Settings));
    Printf("Settings saved\r");
}
