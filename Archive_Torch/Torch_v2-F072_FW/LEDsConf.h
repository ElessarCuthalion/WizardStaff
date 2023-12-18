/*
 * LEDsConf.h
 *
 *  Created on: 28 ���. 2017 �.
 *      Author: Elessar
 */

#pragma once

#include "board.h"

#if defined Torch_Color
// Оттенок свечения (Цветной)
#define Color_max_def   ((ColorWS_t){255,  255,  255})
#define Color_min_def   ((ColorWS_t){5,  5,  5})
// Яркость (Цветной вар.2 и Прогулочный)
#define MINintensity    2
#define MAXintensity    255
#define Bright_Val      255
#elif defined Torch_White
#define MINintensity    2
#define MAXintensity    255
#define Bright_Val      170 // 180 мах
#endif
// Параметры динамики
#define ProcessTime_min_def 500      // Скорость изменения яркости
#define ProcessTime_max_def 1600
// ====== Параметры для начальной яркости ======
// начльная вспышка
#define FlashIntensity      255
#define FlashProcessTime    300
#define FlashPause          100
// затухание вспышки, переход в рабочий режим
#define StartIntensity      15
#define StartProcessTime    700
#define StartPause          100
// переключние профилей
#define SwitchProcessTime   500
#define SwitchPause         700
// плавное затухаение перед выключением
#define FadingIntensity     0
#define FadingProcessTime   700
#define FadingPause         100

