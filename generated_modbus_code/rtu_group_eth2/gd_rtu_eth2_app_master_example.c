/*
 * @Author: wangchao
 * @Date: 2026-02-25 08:50:32
 * @LastEditors: wangchao
 * @LastEditTime: 2026-02-25 08:50:32
 * @FilePath: \STD_BMS_MB_FW\group_eth2\gd_rtu_eth2_app_master_example.c
 * @Description: Master Example
 * Copyright (c) 2026 by Bingshan Guardian, All Rights Reserved.
 */

#include "gd_rtu_eth2_conf.h"
#include "gd_rtu_eth2_core.h"

extern int gd_rtu_eth2_init(void);

static void _master_eth2_test_thread(void *parameter) {
    gd_rtu_eth2_init();

    rt_uint16_t hold_buf[10];
    rt_uint16_t input_buf[10];
    rt_uint8_t  coil_read[2]; 
    rt_uint8_t  disc_read[2];
    rt_uint8_t  coil_write[2] = {0xFF, 0x00};
    rt_uint16_t reg_write[5]  = {11, 22, 33, 44, 55};

    while(1) {
        if (gd_master_eth2_is_offline(1)) {
            rt_kprintf("Slave 1 Offline, waiting...\n");
            rt_thread_mdelay(2000);
            continue;
        }

        if (gd_master_eth2_read_holding(1, 0, 5, hold_buf) == RT_EOK) {
            // rt_kprintf("Read Hold OK\n");
        } else {
            rt_kprintf("Read Hold Fail\n");
        }

        gd_master_eth2_read_input(1, 0, 5, input_buf);
        gd_master_eth2_read_coils(1, 0, 10, coil_read);
        gd_master_eth2_read_discrete(1, 0, 10, disc_read);
        gd_master_eth2_write_single_coil(1, 0, 1);
        gd_master_eth2_write_single_reg(1, 100, 1234);
        gd_master_eth2_write_multi_coils(1, 0, 10, coil_write);
        gd_master_eth2_write_multi_regs(1, 1000, 5, reg_write);

        rt_thread_mdelay(1000);
    }
}

int gd_master_eth2_start(void) {
    rt_thread_t tid = rt_thread_create("m_test_eth2", _master_eth2_test_thread, RT_NULL, 2048, 15, 20);
    if (tid) rt_thread_startup(tid);
    return 0;
}
MSH_CMD_EXPORT(gd_master_eth2_start, Start Modbus Master Test);
