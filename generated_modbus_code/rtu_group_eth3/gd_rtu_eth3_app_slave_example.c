/*
 * @Author: wangchao
 * @Date: 2026-02-25 08:50:32
 * @LastEditors: wangchao
 * @LastEditTime: 2026-02-25 08:50:32
 * @FilePath: \STD_BMS_MB_FW\group_eth3\gd_rtu_eth3_app_slave_example.c
 * @Description: Slave Example
 * Copyright (c) 2026 by Bingshan Guardian, All Rights Reserved.
 */

#include "gd_rtu_eth3_conf.h"
#include "gd_rtu_eth3_core.h"

extern int gd_rtu_eth3_init(void);
extern void gd_slave_eth3_thread_entry(void *p);

int gd_slave_eth3_start(void) {
    gd_rtu_eth3_init();
    #if (GD_RTU_ETH3_STACK_ENABLE == 1)
    rt_thread_t tid = rt_thread_create(GD_RTU_ETH3_THREAD_NAME, gd_slave_eth3_thread_entry, RT_NULL,
                                      GD_RTU_ETH3_THREAD_STACK, GD_RTU_ETH3_THREAD_PRIO, 20);
    if (tid) rt_thread_startup(tid);
    #endif
    return 0;
}
MSH_CMD_EXPORT(gd_slave_eth3_start, Start Modbus Slave);
