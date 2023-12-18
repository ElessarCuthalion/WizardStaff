/*
 * LEDsConf.h
 *
 *  Created on: 28 окт. 2017 г.
 *      Author: Elessar
 */

#pragma once

#include "board.h"

#if defined Torch_Color
// ќттенок свечени€ (÷ветной)
#define MAXintensityR   255     // яркость [LBS]
#define MAXintensityG   255
#define MAXintensityB   255
#define MINintensityR   5
#define MINintensityG   5
#define MINintensityB   5
// яркость (÷ветной вар.2 и ѕрогулочный)
#define MINintensity    2
#define MAXintensity    255
#define Bright_Val      255
#elif defined Torch_White
#define MINintensity    2
#define MAXintensity    255
#define Bright_Val      170 // 180 мах
#endif
// ѕараметры динамики
#define MINpause        250       // ѕуза межву изменени€ми €ркости [mS]
#define MAXpause        900
#define MINproc_time    50      // —корость изменени€ €ркости
#define MAXproc_time    600
// ====== ѕараметры дл€ начальной €ркости ======
// начльна€ вспышка
#define FlashIntensity      255
#define FlashProcessTime    300
#define FlashPause          100
// затухание вспышки, переход в рабочий режим
#define StartIntensity      15
#define StartProcessTime    700
#define StartPause          500
// переключние профилей
#define SwitchProcessTime   500
// плавное затухаение перед выключением
#define FadingIntensity     0
#define FadingProcessTime   700
#define FadingPause         1

