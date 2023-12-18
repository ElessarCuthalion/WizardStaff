/*
 * main.h
 *
 *  Created on: 30 июля 2017
 *      Author: Elessar
 */

#pragma once

#include "ch.h"
#include "kl_lib.h"
#include "uart.h"
#include "evt_mask.h"
#include "board.h"

class App_t {
private:
    thread_t *PThread;
public:
    // Eternal
    void InitThread() { PThread = chThdGetSelfX(); }
    void SignalEvt(eventmask_t Evt) {
        chSysLock();
        chEvtSignalI(PThread, Evt);
        chSysUnlock();
    }
    void SignalEvtI(eventmask_t Evt) { chEvtSignalI(PThread, Evt); }
#if UART_RX_ENABLED
    void OnCmd(Shell_t *PShell);
#endif
    // Inner use
    void ITask();
};

extern App_t App;
