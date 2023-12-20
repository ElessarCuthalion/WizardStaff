/*
 * EvtMsgIDs.h
 *
 *  Created on: 21 ���. 2017 �.
 *      Author: Kreyl
 */

#pragma once

enum EvtMsgId_t {
    evtIdNone = 0, // Always

	evtIdOnTimeOut,
	evtIdOffTimeOut,

	evtIdAllLedsDone,
	evtIdLedsEnd,

    evtIdACC_DREADY,


    // Pretending to eternity
    evtIdShellCmd,
    evtIdEverySecond,
    evtIdRadioRx,
    evtIdAdcRslt,
    evtIdButtons,

    // Usb
    evtIdUsbConnect,
    evtIdUsbDisconnect,
    evtIdUsbReady,
    evtIdUsbNewCmd,
    evtIdUsbInDone,
    evtIdUsbOutDone,
};
