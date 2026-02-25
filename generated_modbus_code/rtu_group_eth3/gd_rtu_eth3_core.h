/*
 * @Author: wangchao
 * @Date: 2026-02-25 08:50:32
 * @LastEditors: wangchao
 * @LastEditTime: 2026-02-25 08:50:32
 * @FilePath: \STD_BMS_MB_FW\group_eth3\gd_rtu_eth3_core.h
 * @Description: 核心接口定义
 * Copyright (c) 2026 by Bingshan Guardian, All Rights Reserved.
 */

#ifndef __GD_RTU_ETH3_CORE_H__
#define __GD_RTU_ETH3_CORE_H__

#include "gd_rtu_eth3_conf.h"

/* --- 功能码 --- */
#define GD_FC_ETH3_READ_COILS        0x01
#define GD_FC_ETH3_READ_DISCRETE     0x02
#define GD_FC_ETH3_READ_HOLDING      0x03
#define GD_FC_ETH3_READ_INPUT        0x04
#define GD_FC_ETH3_WRITE_COIL        0x05
#define GD_FC_ETH3_WRITE_REG         0x06
#define GD_FC_ETH3_WRITE_MULTI_COIL  0x0F
#define GD_FC_ETH3_WRITE_MULTI_REG   0x10

/* --- 异常码 --- */
#define GD_EX_ETH3_NONE              0x00
#define GD_EX_ETH3_ILLEGAL_FUNC      0x01
#define GD_EX_ETH3_ILLEGAL_ADDR      0x02
#define GD_EX_ETH3_ILLEGAL_VAL       0x03
#define GD_EX_ETH3_SLAVE_FAIL        0x04

/* --- 内部错误码 --- */
#define GD_ERR_ETH3_TIMEOUT          (-1)
#define GD_ERR_ETH3_CRC              (-2)
#define GD_ERR_ETH3_PDU_LEN          (-3)
#define GD_ERR_ETH3_FC_MISMATCH      (-4)
#define GD_ERR_ETH3_ADDR_MISMATCH    (-5)
#define GD_ERR_ETH3_BYTE_CNT         (-6)
#define GD_ERR_ETH3_DATA_ECHO        (-7) 

#define GD_ERR_ETH3_EXCEPTION_BASE   (-64) 

/* --- 回调接口 (RT类型) --- */
typedef struct {
    rt_uint8_t (*read_coils)   (rt_uint16_t addr, rt_uint16_t count, rt_uint8_t *byte_buf);
    rt_uint8_t (*read_discrete)(rt_uint16_t addr, rt_uint16_t count, rt_uint8_t *byte_buf);
    rt_uint8_t (*read_holding) (rt_uint16_t addr, rt_uint16_t count, rt_uint16_t *reg_buf);
    rt_uint8_t (*read_input)   (rt_uint16_t addr, rt_uint16_t count, rt_uint16_t *reg_buf);
    rt_uint8_t (*write_coils)  (rt_uint16_t addr, rt_uint16_t count, const rt_uint8_t *byte_buf);
    rt_uint8_t (*write_holding)(rt_uint16_t addr, rt_uint16_t count, const rt_uint16_t *reg_buf);
} gd_rtu_eth3_callbacks_t;

rt_uint16_t gd_rtu_eth3_core_process(rt_uint8_t slave_id, rt_uint8_t *tx_buf, rt_uint8_t *rx_buf, rt_uint16_t rx_len, const gd_rtu_eth3_callbacks_t *cb);
rt_uint16_t gd_rtu_eth3_crc16(rt_uint8_t *buf, rt_uint16_t len);
const char* gd_rtu_eth3_strerror(rt_int32_t err_code);

/* --- API --- */
rt_bool_t gd_master_eth3_is_offline(rt_uint8_t slave_id);
void gd_master_eth3_reset_slave(rt_uint8_t slave_id);

rt_err_t gd_master_eth3_read_coils(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint8_t *out_buf);
rt_err_t gd_master_eth3_read_discrete(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint8_t *out_buf);
rt_err_t gd_master_eth3_read_holding(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint16_t *out_reg);
rt_err_t gd_master_eth3_read_input(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint16_t *out_reg);
rt_err_t gd_master_eth3_write_single_coil(rt_uint8_t slave, rt_uint16_t addr, rt_uint8_t state);
rt_err_t gd_master_eth3_write_multi_coils(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, const rt_uint8_t *data);
rt_err_t gd_master_eth3_write_single_reg(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t val);
rt_err_t gd_master_eth3_write_multi_regs(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, const rt_uint16_t *data);

#endif
