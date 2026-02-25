/*
 * @Author: wangchao
 * @Date: 2026-02-25 08:50:32
 * @LastEditors: wangchao
 * @LastEditTime: 2026-02-25 08:50:32
 * @FilePath: \STD_BMS_MB_FW\group_eth3\gd_rtu_eth3_virtual_io.c
 * @Description: 业务实现 (Range Check)
 * Copyright (c) 2026 by Bingshan Guardian, All Rights Reserved.
 */

#include "gd_rtu_eth3_virtual_io.h"

/* 模拟数据源 */
static rt_uint16_t g_hold_100 = 100;
static rt_uint16_t g_hold_101 = 101;
static rt_uint16_t g_bulk_data[50]; /* 1000-1049 */
static rt_uint8_t  g_coils[100];

/* 0x03 */
static rt_uint8_t _read_holding(rt_uint16_t addr, rt_uint16_t count, rt_uint16_t *buf) {
    if (addr + count > GD_RTU_ETH3_MAX_HOLDING_ADDR) return GD_EX_ETH3_ILLEGAL_ADDR;
    rt_memset(buf, 0, count * 2);

    rt_uint16_t i;
    for (i = 0; i < count; i++) {
        rt_uint16_t curr = addr + i;
        if (curr == 100) buf[i] = g_hold_100;
        else if (curr == 101) buf[i] = g_hold_101;
        else if (curr >= 1000 && curr < 1050) buf[i] = g_bulk_data[curr - 1000];
    }
    return GD_EX_ETH3_NONE;
}

/* 0x06/0x10 */
static rt_uint8_t _write_holding(rt_uint16_t addr, rt_uint16_t count, const rt_uint16_t *buf) {
    if (addr + count > GD_RTU_ETH3_MAX_HOLDING_ADDR) return GD_EX_ETH3_ILLEGAL_ADDR;

    rt_uint16_t i;
    for (i = 0; i < count; i++) {
        rt_uint16_t curr = addr + i;
        if (curr == 100) g_hold_100 = buf[i];
        else if (curr == 101) g_hold_101 = buf[i];
        else if (curr >= 1000 && curr < 1050) g_bulk_data[curr - 1000] = buf[i];
        else return GD_EX_ETH3_ILLEGAL_ADDR;
    }
    return GD_EX_ETH3_NONE;
}

/* 0x04 */
static rt_uint8_t _read_input(rt_uint16_t addr, rt_uint16_t count, rt_uint16_t *buf) {
    if (addr + count > GD_RTU_ETH3_MAX_INPUT_ADDR) return GD_EX_ETH3_ILLEGAL_ADDR;
    rt_memset(buf, 0, count*2);
    return GD_EX_ETH3_NONE;
}

/* 0x01/0x02 */
static rt_uint8_t _read_bits(rt_uint16_t addr, rt_uint16_t count, rt_uint8_t *buf) {
    if (addr + count > GD_RTU_ETH3_MAX_COIL_ADDR) return GD_EX_ETH3_ILLEGAL_ADDR;
    rt_memset(buf, 0, (count+7)/8);
    rt_uint16_t i;
    for (i = 0; i < count; i++) {
        rt_uint16_t curr = addr + i;
        if (curr < 100 && g_coils[curr]) buf[i/8] |= (1<<(i%8));
    }
    return GD_EX_ETH3_NONE;
}

/* 0x05/0x0F */
static rt_uint8_t _write_bits(rt_uint16_t addr, rt_uint16_t count, const rt_uint8_t *buf) {
    if (addr + count > GD_RTU_ETH3_MAX_COIL_ADDR) return GD_EX_ETH3_ILLEGAL_ADDR;
    rt_uint16_t i;
    for (i = 0; i < count; i++) {
        rt_uint16_t curr = addr + i;
        if (curr < 100) g_coils[curr] = (buf[i/8] >> (i%8)) & 0x01;
        else return GD_EX_ETH3_ILLEGAL_ADDR;
    }
    return GD_EX_ETH3_NONE;
}

const gd_rtu_eth3_callbacks_t g_virtual_io_eth3_cb = {
    .read_holding  = _read_holding,
    .write_holding = _write_holding,
    .read_input    = _read_input,
    .read_coils    = _read_bits,
    .write_coils   = _write_bits,
    .read_discrete = _read_bits
};
