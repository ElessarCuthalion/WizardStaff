/*
 * EvtMsgIDs.h
 *
 *  Created on: 21 ���. 2017 �.
 *      Author: Kreyl
 */

#pragma once

enum EvtMsgId_t {
    evtIdNone = 0, // Always

    // Pretending to eternity
    evtIdEverySecond,
    evtIdButtons,
	evtIdAdcRslt,
	// UART
    evtIdShellCmdRcvd,
    // UBS
    evtIdUsbConnect,
    evtIdUsbDisconnect,
    evtIdUsbReady,
    evtIdUsbNewCmd,
    evtIdUsbInDone,
    evtIdUsbOutDone,
    evtIdUsbCmdRcvd,
    // Radio
    evtIdRadioCmd,
    // ACC
    evtIdAccReady,

	// App specific
    evtIdOnTimeOut,
    evtIdOffTimeOut,

    evtIdLedsEnd,
    evtIdAllLedsDone,
    evtIdCrystalDone,
//    evtIdHeadDone,
//    evtIdStaffDone,

};
