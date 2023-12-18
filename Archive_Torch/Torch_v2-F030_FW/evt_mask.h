/*
 * evt_mask.h
 *
 *  Created on: Apr 12, 2013
 *      Author: g.kruglov
 */

#pragma once

// ==== Event masks ====
// Eternal
#define EVT_UART_NEW_CMD        EVENT_MASK(1)
// Periphery and may-be's
#define EVT_BUTTONS             EVENT_MASK(2)
// ADC
#define EVT_SAMPLING            EVENT_MASK(3)
#define EVT_ADC_DONE            EVENT_MASK(4)
#define EVT_BATTERY_LOW         EVENT_MASK(5)
// Timers
#define EVT_ON_TimeOut          EVENT_MASK(11)
#define EVT_OFF_TimeOut         EVENT_MASK(12)
// Others
#define EVT_LED_DONE            EVENT_MASK(14)


