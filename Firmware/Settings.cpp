/*
 * Settings.cpp
 *
 *  Created on: 20 нояб. 2022 г.
 *      Author: layst
 */


#include "Settings.h"
#include "kl_lib.h"
#include "shell.h"
#include "board.h"

StaffSettings_t& Settings_t::operator[](const uint8_t Indx) {
    if(Indx < ISetups.size()) CurrIndx = Indx;
    else CurrIndx = ISetups.size() - 1;
    SaveCurrIndx();
    return ISetups[CurrIndx];
}

StaffSettings_t& Settings_t::GetNext() {
    if(CurrIndx >= ISetups.size() - 1) CurrIndx = 0;
    else CurrIndx++;
    SaveCurrIndx();
    return ISetups[CurrIndx];
}

StaffSettings_t& Settings_t::GetPrev() {
    if(CurrIndx == 0) CurrIndx = ISetups.size() - 1;
    else CurrIndx--;
    SaveCurrIndx();
    return ISetups[CurrIndx];
}

StaffSettings_t& Settings_t::GetCurrent() {
    return ISetups[CurrIndx];
}

void Settings_t::LoadCurrIndx() {
    uint8_t SavedValue = BackupSpc::ReadRegister(CurrSetupNum_BKP);
    if(SavedValue < ISetups.size()) CurrIndx = SavedValue;
    else CurrIndx = 0;
    Printf("LoadIndx: %u\r", SavedValue);
}

void Settings_t::SaveCurrIndx() {
    BackupSpc::WriteRegister(CurrSetupNum_BKP, CurrIndx);
}

uint8_t Settings_t::Add(StaffSettings_t &ASetup) {
    if(ISetups.size() >= SETTINGS_MAX_CNT) return retvOverflow;
    else {
        ISetups.push_back(ASetup);
        return retvOk;
    }
}

void Settings_t::Load() {
    ISetups.clear();
    uint32_t *p = (uint32_t*)SETTINGS_STORAGE_ADDR; // Pointer to storage
    uint32_t N = *p++;
    StaffSettings_t *pStp = (StaffSettings_t*)p;
    for(uint32_t i=0; i<N; i++) {
        if(pStp->IsOk()) ISetups.push_back(*pStp);
        else break;
        pStp++;
    }
    Printf("Setups loaded: %u\r", ISetups.size());
    if(ISetups.size() == 0)
        ISetups.resize(1);
    LoadCurrIndx();
}

uint8_t Settings_t::Save() {
    uint8_t Rslt = retvOk;
    uint32_t Addr = SETTINGS_STORAGE_ADDR;
    // Prepare Flash
    chSysLock();
    Flash::LockFlash();
    Flash::UnlockFlash();
    Flash::ClearPendingFlags();
    // Erase flash
    if(Flash::ErasePage(Addr) != retvOk) {
        PrintfI("\rPage Erase fail\r");
        Rslt = retvFail;
        goto End;
    }
    // ==== Write flash ====
    // Write setups count
    if(Flash::ProgramWord(Addr, ISetups.size()) != retvOk) {
        PrintfI("Write Cnt Fail\r");
        Rslt = retvFail;
        goto End;
    }
    // Write setups
    for(StaffSettings_t &fst : ISetups) {
        uint32_t *p = (uint32_t*)&fst;
        uint32_t N = (sizeof(StaffSettings_t) + 3) / 4;
        for(uint32_t i=0; i<N; i++) {
            Addr += sizeof(uint32_t);
            if(Flash::ProgramWord(Addr, *p++) != retvOk) {
                PrintfI("Write Fail\r");
                Rslt = retvFail;
                goto End;
            }
        }
    }
    Flash::WaitForLastOperation(TIME_MS2I(450));
    End:
    Flash::LockFlash();
    chSysUnlock();
    return Rslt;
}
