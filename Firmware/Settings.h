/*
 * Settings.h
 *
 *  Created on: 20 нояб. 2022 г.
 *      Author: layst
 */

#ifndef SETTINGS_H_
#define SETTINGS_H_

#include <inttypes.h>
#include "color.h"
#include "LED_Config.h"
#include <vector>


#define SETTINGS_MAX_CNT        5


typedef struct ClrMin {
     uint8_t R, G, B;
} SimpleColor_t;


struct StaffSettings_t {
    SimpleColor_t ClrMin = {Crystal_ColorMin_def};
    SimpleColor_t ClrMax = {Crystal_ColorMax_def};
    uint16_t ProcTimeMin = Crystal_ProcTimeMin_def, ProcTimeMax = Crystal_ProcTimeMax_def;
    bool IsOk() {
        return ProcTimeMax <= Crystal_ProcTimeLim and ProcTimeMin < ProcTimeMax and
                ClrMin.R <= ClrMax.R and ClrMin.G <= ClrMax.G and ClrMin.B <= ClrMax.B;
    }
} __attribute__ ((aligned));


class Settings_t {
private:
    std::vector<StaffSettings_t> ISetups;
    uint8_t CurrIndx = 0;
    void LoadCurrIndx();
    void SaveCurrIndx();
public:
    Settings_t() {
        ISetups.reserve(SETTINGS_MAX_CNT);
    }
    void Load();
    uint8_t Save();
    void Clear() { ISetups.clear(); }
    uint8_t Add(StaffSettings_t &ASetup);
    uint32_t Cnt() { return ISetups.size(); }
    StaffSettings_t& GetNext();
    StaffSettings_t& GetPrev();
    StaffSettings_t& GetCurrent();
    StaffSettings_t& operator[](const uint8_t Indx);
};

#endif // SETTINGS_H_
