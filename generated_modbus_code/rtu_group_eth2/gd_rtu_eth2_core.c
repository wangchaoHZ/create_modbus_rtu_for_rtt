/*
 * @Author: wangchao
 * @Date: 2026-02-25 08:50:32
 * @LastEditors: wangchao
 * @LastEditTime: 2026-02-25 08:50:32
 * @FilePath: \STD_BMS_MB_FW\group_eth2\gd_rtu_eth2_core.c
 * @Description: 内核实现
 * Copyright (c) 2026 by Bingshan Guardian, All Rights Reserved.
 */

#include "gd_rtu_eth2_core.h"

#if GD_RTU_ETH2_LOG_ENABLE
#define DBG_TAG "GD_RTU_ETH2"
#define DBG_LVL DBG_LOG
#include <rtdbg.h>
#else
#define LOG_D(...)
#define LOG_I(...)
#define LOG_W(...)
#define LOG_E(...)
#endif

const char* gd_rtu_eth2_strerror(rt_int32_t err_code) {
    if (err_code == RT_EOK) return "OK";
    if (err_code == GD_ERR_ETH2_TIMEOUT) return "Timeout";
    if (err_code == GD_ERR_ETH2_CRC) return "CRC Error";
    if (err_code == GD_ERR_ETH2_PDU_LEN) return "PDU Len Error";
    if (err_code == GD_ERR_ETH2_FC_MISMATCH) return "FC Mismatch";
    if (err_code == GD_ERR_ETH2_ADDR_MISMATCH) return "Addr Mismatch";
    if (err_code == GD_ERR_ETH2_BYTE_CNT) return "Byte Count Error";
    if (err_code == GD_ERR_ETH2_DATA_ECHO) return "Data Echo Error";
    if (err_code <= GD_ERR_ETH2_EXCEPTION_BASE) return "Slave Exception";
    return "Error";
}

rt_uint16_t gd_rtu_eth2_crc16(rt_uint8_t *buf, rt_uint16_t len) {
    rt_uint16_t crc = 0xFFFF;
    while (len--) {
        crc ^= *buf++;
        rt_uint8_t i;
        for (i = 0; i < 8; i++) {
            if (crc & 0x01) crc = (crc >> 1) ^ 0xA001;
            else crc >>= 1;
        }
    }
    return crc;
}

static rt_uint16_t _resp(rt_uint8_t *tx, rt_uint16_t len) {
    if (tx[0] == 0) return 0;
    /* TX Buffer 越界保护 */
    if (len + 2 > GD_RTU_ETH2_BUF_SIZE) {
        LOG_E("Core TX Overflow! Len:%d", len);
        return 0;
    }
    rt_uint16_t crc = gd_rtu_eth2_crc16(tx, len);
    tx[len++] = crc & 0xFF; tx[len++] = crc >> 8;
    return len;
}

static rt_uint16_t _ex(rt_uint8_t slave, rt_uint8_t *tx, rt_uint8_t fc, rt_uint8_t ex) {
    if (slave == 0) return 0;
    LOG_W("Slave EX: FC=%02X Code=%02X", fc, ex);
    tx[0] = slave; tx[1] = fc | 0x80; tx[2] = ex;
    return _resp(tx, 3);
}

rt_uint16_t gd_rtu_eth2_core_process(rt_uint8_t slave_id, rt_uint8_t *tx, rt_uint8_t *rx, rt_uint16_t len, const gd_rtu_eth2_callbacks_t *cb) {
    rt_uint8_t ex = GD_EX_ETH2_NONE;

    if (len < 4) return 0;
    if (rx[0] != slave_id && rx[0] != 0) return 0;

    rt_uint16_t crc_in = rx[len-2] | (rx[len-1]<<8);
    if (gd_rtu_eth2_crc16(rx, len-2) != crc_in) {
        LOG_W("Slave CRC Err!");
        return 0;
    }

    rt_uint8_t fc = rx[1];
    rt_uint16_t addr = (rx[2]<<8)|rx[3];
    rt_uint16_t val  = (rx[4]<<8)|rx[5];

    LOG_D("Slave RX: FC=%02X Addr=%d Val=%d", fc, addr, val);

    tx[0] = rx[0]; tx[1] = fc;

    switch (fc) {
    case GD_FC_ETH2_READ_COILS:
    case GD_FC_ETH2_READ_DISCRETE: {
        if (len < 8) return 0; 
        if (val < 1 || val > GD_RTU_ETH2_MAX_COIL_CNT) { ex = GD_EX_ETH2_ILLEGAL_VAL; break; }
        if (addr + val > GD_RTU_ETH2_MAX_COIL_ADDR) { ex = GD_EX_ETH2_ILLEGAL_ADDR; break; }

        rt_uint8_t bytes = (val+7)/8;
        if (bytes > GD_RTU_ETH2_BUF_SIZE - 5) { ex = GD_EX_ETH2_SLAVE_FAIL; break; }

        /* Clear Buffer */
        rt_memset(&tx[3], 0, bytes);

        if (fc == GD_FC_ETH2_READ_COILS && cb && cb->read_coils) ex = cb->read_coils(addr, val, &tx[3]);
        else if (fc == GD_FC_ETH2_READ_DISCRETE && cb && cb->read_discrete) ex = cb->read_discrete(addr, val, &tx[3]);
        else ex = GD_EX_ETH2_ILLEGAL_FUNC;

        if (ex == 0) {
            tx[2] = bytes;
            return _resp(tx, 3 + bytes);
        }
        break;
    }

    case GD_FC_ETH2_READ_HOLDING:
    case GD_FC_ETH2_READ_INPUT: {
        if (len < 8) return 0;
        if (val < 1 || val > GD_RTU_ETH2_MAX_REG_CNT) { ex = GD_EX_ETH2_ILLEGAL_VAL; break; }
        rt_uint16_t max_addr = (fc==GD_FC_ETH2_READ_HOLDING) ? GD_RTU_ETH2_MAX_HOLDING_ADDR : GD_RTU_ETH2_MAX_INPUT_ADDR;
        if (addr + val > max_addr) { ex = GD_EX_ETH2_ILLEGAL_ADDR; break; }

        if ((val * 2) > (GD_RTU_ETH2_BUF_SIZE - 5)) { ex = GD_EX_ETH2_SLAVE_FAIL; break; }

        if (fc == GD_FC_ETH2_READ_HOLDING && cb && cb->read_holding) ex = cb->read_holding(addr, val, (rt_uint16_t*)&tx[3]);
        else if (fc == GD_FC_ETH2_READ_INPUT && cb && cb->read_input) ex = cb->read_input(addr, val, (rt_uint16_t*)&tx[3]);
        else ex = GD_EX_ETH2_ILLEGAL_FUNC;

        if (ex == 0) {
            rt_uint16_t i;
            tx[2] = val * 2;
            for(i=0; i<val; i++) {
                rt_uint16_t *p=(rt_uint16_t*)&tx[3+i*2]; *p=(*p>>8)|(*p<<8);
            }
            return _resp(tx, 3 + val * 2);
        }
        break;
    }

    case GD_FC_ETH2_WRITE_COIL: {
        if (len < 8) return 0;
        if (val!=0 && val!=0xFF00) { ex = GD_EX_ETH2_ILLEGAL_VAL; break; }
        rt_uint8_t st = (val==0xFF00);
        if (cb && cb->write_coils) ex = cb->write_coils(addr, 1, &st);
        else ex = GD_EX_ETH2_ILLEGAL_FUNC;
        if (ex == 0) { rt_memcpy(&tx[2], &rx[2], 4); return _resp(tx, 5); }
        break;
    }

    case GD_FC_ETH2_WRITE_REG: {
        if (len < 8) return 0;
        if (addr >= GD_RTU_ETH2_MAX_HOLDING_ADDR) { ex = GD_EX_ETH2_ILLEGAL_ADDR; break; }

        if (cb && cb->write_holding) ex = cb->write_holding(addr, 1, &val);
        else ex = GD_EX_ETH2_ILLEGAL_FUNC;
        if (ex == 0) { rt_memcpy(&tx[2], &rx[2], 4); return _resp(tx, 5); }
        break;
    }

    case GD_FC_ETH2_WRITE_MULTI_COIL: {
        rt_uint8_t byte_cnt = rx[6];
        if (val < 1 || val > GD_RTU_ETH2_MAX_COIL_CNT || byte_cnt != (val+7)/8) { ex = GD_EX_ETH2_ILLEGAL_VAL; break; }
        if (cb && cb->write_coils) ex = cb->write_coils(addr, val, &rx[7]);
        else ex = GD_EX_ETH2_ILLEGAL_FUNC;
        if (ex == 0) {
            tx[2]=addr>>8; tx[3]=addr&0xFF; tx[4]=val>>8; tx[5]=val&0xFF;
            return _resp(tx, 5);
        }
        break;
    }

    case GD_FC_ETH2_WRITE_MULTI_REG: {
        rt_uint8_t byte_cnt = rx[6];
        if (val < 1 || val > GD_RTU_ETH2_MAX_REG_CNT || byte_cnt != val*2) { ex = GD_EX_ETH2_ILLEGAL_VAL; break; }
        if (cb && cb->write_holding) {
            rt_uint16_t i;
            rt_uint16_t tmp_vals[125]; 
            rt_uint16_t *p_src = (rt_uint16_t*)&rx[7];
            /* 零污染：使用临时Buffer，不修改rx */
            for(i=0; i<val; i++) tmp_vals[i] = (p_src[i]>>8) | (p_src[i]<<8);
            ex = cb->write_holding(addr, val, tmp_vals);
        } else ex = GD_EX_ETH2_ILLEGAL_FUNC;

        if (ex == 0) {
            tx[2]=addr>>8; tx[3]=addr&0xFF; tx[4]=val>>8; tx[5]=val&0xFF;
            return _resp(tx, 5);
        }
        break;
    }
    default: ex = GD_EX_ETH2_ILLEGAL_FUNC; break;
    }
    return _ex(slave_id, tx, fc, ex);
}
