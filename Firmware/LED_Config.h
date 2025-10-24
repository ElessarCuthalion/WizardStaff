/*
 * LED_Config.h
 *
 *  Created on: 28 ���. 2017 �.
 *      Author: Elessar
 */

#pragma once

#include "board.h"


#define DEF_LEDsProf    prColor

#define Crystal_LedCnt  8
//#define Head_LedCnt     64 //16*4 = 64
//#define Staff_LedCnt    1
#define Tota_LedCnt     Crystal_LedCnt//+Staff_LedCnt+Head_LedCnt

#define Crystal_ColorMin_def    50, 50, 50
#define Crystal_ColorMax_def    255, 255, 255
#define Crystal_ProcTimeMin_def 700
#define Crystal_ProcTimeMax_def 2500
#define Crystal_ProcTimeLim     10000

#define Crystal_BrightClr       ((Color_t){100, 100, 100})
#define Crystal_UvAddtnClr      ((Color_t){1, 1, 1})

#define FastChargiringClr       ((Color_t){20, 0, 0})
#define SlowChargiringClr       ((Color_t){15, 10, 0})
#define HighChargiringClr       ((Color_t){10, 10, 0})
#define FullChargiringClr       ((Color_t){0, 40, 0})

#if 0
#define Head_ColorMin_def   ((Color_t){80, 80, 150})
#define Head_ColorMax_def   ((Color_t){200, 255, 255})
#define Head_ProcTimeMin_def 300
#define Head_ProcTimeMax_def 800

#define Staff_ColorMin_def   ((Color_t){5, 20, 10})
#define Staff_ColorMax_def   ((Color_t){50, 70, 80})
#define Staff_ProcTimeMin_def 500
#define Staff_ProcTimeMax_def 2000
#endif

// ====== Параметры для начальной яркости ======
#define ProcessTime_min_def 500
#define ProcessTime_max_def 1600
// начльная вспышка
#define FlashIntensity      200
#define FlashProcessTime    1000
#define FlashPause          100
// затухание вспышки, переход в рабочий режим
#define StartIntensity      15
#define StartProcessTime    300
#define StartPause          100
// переключние профилей
#define SwitchProcessTime   500
#define SwitchPause         700
// плавное затухаение перед выключением
#define FadingIntensity     0
#define FadingProcessTime   500
#define FadingPause         100

