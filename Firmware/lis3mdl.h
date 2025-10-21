/*
 * lis3mdl.h
 *
 *  Created on: 30 ���. 2019 �.
 *      Author: Elessar
 */

#pragma once

#include "kl_i2c.h"
#include "uart.h"
#include "board.h"

#ifndef LIS3M_I2C_ADDR
#define LIS3M_I2C_ADDR        0x1E
#endif
#ifndef LIS3M_I2C
#define LIS3M_I2C             i2c1
#endif

// Reg addresses (do not change)
#define LIS3M_RA_WHO_AM_I   0x0F

// Reg values (do not change)
#define LIS3M_I_AM          0x3D

class Lis3m_t {
private:
    uint8_t ReadReg(uint8_t RegAddr, uint8_t *Value) {
        return LIS3M_I2C.WriteRead(LIS3M_I2C_ADDR, &RegAddr, 1, Value, 1);
    }
public:
    uint8_t Init() {
        uint8_t b = 0, rslt;
        rslt = ReadReg(LIS3M_RA_WHO_AM_I, &b);
        if(rslt != retvOk) {
            Printf("Lis3M ReadReg fail\r");
            return retvFail;
        }
        if(b != LIS3M_I_AM) {
            Printf("Lis3M fail: %02X\r", b);
            return retvFail;
        }
        return retvOk;
    }
};
