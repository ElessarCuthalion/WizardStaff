/*
 * lis3dh.h
 *
 *  Created on: 4 февр. 2017 г.
 *      Author: Kreyl
 */

#pragma once

#include "kl_i2c.h"
#include "uart.h"
#include "board.h"

#ifndef LIS3D_I2C_ADDR
#define LIS3D_I2C_ADDR      0x19
#endif
#ifndef LIS3D_i2C
#define LIS3D_i2C           i2c1
#endif

#define LIS3D_FIFO_LEVELS   10
//#define LIS3D_IRQ_EN        TRUE

//#define LIS3D_DEBUG_PINS

#ifdef LIS3D_DEBUG_PINS
#define LIS3D_DBG_PIN         GPIOA, 3
#define DBG1_SET()          PinSetHi(LIS3D_DBG_PIN)
#define DBG1_CLR()          PinSetLo(LIS3D_DBG_PIN)
#else
#define DBG1_SET()
#define DBG1_CLR()
#endif

// Reg addresses (do not change)
#define LIS3D_RA_WHO_AM_I   0x0F
#define LIS3D_RA_CTRL_REG1  0x20
#define LIS3D_RA_CTRL_REG2  0x21
#define LIS3D_RA_CTRL_REG3  0x22
#define LIS3D_RA_CTRL_REG4  0x23
#define LIS3D_RA_CTRL_REG5  0x24
#define LIS3D_RA_CTRL_REG6  0x25
#define LIS3D_RA_FIFO_CTRL  0x2E
#define LIS3D_RA_OUT_X_L    0x28

// Reg values (do not change)
#define LIS3D_I_AM          0x33
#define LIS3D_SCALE_2G      0x00
#define LIS3D_SCALE_4G      0x10
#define LIS3D_SCALE_8G      0x20
#define LIS3D_SCALE_16G     0x30

#define LIS3D_HIRES_EN      0x08


typedef struct {
    int16_t X, Y, Z;
} Accelerations_t;

#if LIS3D_IRQ_EN
class Lis3d_t : public IrqHandler_t {
#else
class Lis3d_t {
#endif
private:
    uint8_t ReadReg(uint8_t RegAddr, uint8_t *Value) {
        return LIS3D_i2C.WriteRead(LIS3D_I2C_ADDR, &RegAddr, 1, Value, 1);
    }
    uint8_t WriteReg(uint8_t RegAddr, uint8_t Value) {
        uint8_t arr[2];
        arr[0] = RegAddr;
        arr[1] = Value;
        return LIS3D_i2C.Write(LIS3D_I2C_ADDR, arr, 2);
    }
public:
    Accelerations_t a[LIS3D_FIFO_LEVELS];
    bool IsOk = false;
    uint8_t Init() {
//        Uart.Printf("Lis3D Init\r");
#ifdef LIS3D_DEBUG_PINS
        PinSetupOut(LIS3D_DBG_PIN, omPushPull);
#endif
        IsOk = false;
        // Check if Lis connected
        uint8_t b = 0, rslt;
        rslt = ReadReg(LIS3D_RA_WHO_AM_I, &b);
        if(rslt != retvOk) {
            Printf("Lis3D ReadReg fail\r");
            return retvFail;
        }
        if(b != LIS3D_I_AM) {
            Printf("Lis3D fail: %02X\r", b);
            return retvFail;
        }
        // CFG1: Output data rate = 100Hz, normal mode, XYZ enable
        rslt |= WriteReg(LIS3D_RA_CTRL_REG1, 0b01010111);
        // CFG1: Output data rate = 200Hz, normal mode, XYZ enable
//        rslt |= WriteReg(LIS3D_RA_CTRL_REG1, 0b01100111);
        // CFG2: HPF normal mode, filter bypassed
        rslt |= WriteReg(LIS3D_RA_CTRL_REG2, 0b10000000);
        // CFG3: Watermark interrupt on INT1
        rslt |= WriteReg(LIS3D_RA_CTRL_REG3, 0b00000100);
        // CFG4: continuos update, LSB, FullScale=2g, HighRes, no selftest
        rslt |= WriteReg(LIS3D_RA_CTRL_REG4, (LIS3D_SCALE_2G + LIS3D_HIRES_EN));
        // CFG5: no reboot, FIFO en, no IRQ latch
        rslt |= WriteReg(LIS3D_RA_CTRL_REG5, 0b01000000);
        // FIFO Ctrl: stream mode (replace older values), FIFO thr = 20
        rslt |= WriteReg(LIS3D_RA_FIFO_CTRL, 0b10010100);
        if(rslt != retvOk) return retvFail;
        IsOk = true;
        return retvOk;
    }
    void ReadSingle() {
        uint8_t RegAddr = LIS3D_RA_OUT_X_L | 0x80;
        if(LIS3D_i2C.WriteRead(LIS3D_I2C_ADDR, &RegAddr, 1, (uint8_t*)a, 6) != retvOk) IsOk = false;
    }
    void ReadFIFO() {
        DBG1_SET();
        uint8_t RegAddr = LIS3D_RA_OUT_X_L | 0x80;
        if(LIS3D_i2C.WriteRead(LIS3D_I2C_ADDR, &RegAddr, 1, (uint8_t*)a, (6 * LIS3D_FIFO_LEVELS)) != retvOk) IsOk = false;
        DBG1_CLR();
    }
#if LIS3D_IRQ_EN
    void IIrqHandler();
#endif
};

/*
 Put this in right place:
Lis3d_t Lis;
PinIrq_t LisIrq(ACC_INT_PIN, &Lis);
...
LisIrq.EnableIrq(IRQ_PRIO_MEDIUM);
*/
