/*
 * LED_Config.h
 *
 *  Created on: 28 ���. 2017 �.
 *      Author: Elessar
 */

#pragma once

#include "board.h"


#define DEF_LEDsProf    prColor

#define Crystal_LedCnt  16
#define Head_LedCnt     64 //16*4 = 64
#define Staff_LedCnt    1

#define Crystal_ColorMin_def   ((Color_t){10, 10, 15})
#define Crystal_ColorMax_def   ((Color_t){200, 255, 255})
#define Crystal_ProcTimeMin_def 300
#define Crystal_ProcTimeMax_def 500

#define Head_ColorMin_def   ((Color_t){5, 10, 20})
#define Head_ColorMax_def   ((Color_t){200, 255, 255})
#define Head_ProcTimeMin_def 4000
#define Head_ProcTimeMax_def 45000

#define Staff_ColorMin_def   ((Color_t){5, 20, 10})
#define Staff_ColorMax_def   ((Color_t){50, 70, 80})
#define Staff_ProcTimeMin_def 500
#define Staff_ProcTimeMax_def 2000

// Время, отведённое на изменение яркости




#if defined Torch_Color
// Оттенок свечения (Цветной)
#define Color_max_def   ((Color8_t){255,  255,  255})
#define Color_min_def   ((Color8_t){5,  5,  5})
// Яркость (Цветной вар.2 и Прогулочный)
#define MINintensity    2
#define MAXintensity    255
#define Bright_Val      255
#elif defined Torch_White
#define MINintensity    2
#define MAXintensity    255
#define Bright_Val      170 // 180 мах
#endif



// ====== Параметры для начальной яркости ======
#define ProcessTime_min_def 500
#define ProcessTime_max_def 1600
// начльная вспышка
#define FlashIntensity      255
#define FlashProcessTime    100//300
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

