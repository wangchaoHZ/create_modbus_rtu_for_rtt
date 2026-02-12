/*
 * @Author: wangchao
 * @Date: 2026-02-12 12:32:40
 * @LastEditors: wangchao
 * @LastEditTime: 2026-02-12 12:32:40
 * @FilePath: \STD_BMS_MB_FW\group_a\gd_rtu_a_app_slave_example.c
 * @Description: Slave Example
 * Copyright (c) 2026 by Bingshan Guardian, All Rights Reserved.
 */

#include "gd_rtu_a_conf.h"
#include "gd_rtu_a_core.h"

extern int gd_rtu_a_init(void);
extern void gd_slave_a_thread_entry(void *p);

int gd_slave_a_start(void) {
    gd_rtu_a_init();
    #if (GD_RTU_A_STACK_ENABLE == 1)
    rt_thread_t tid = rt_thread_create(GD_RTU_A_THREAD_NAME, gd_slave_a_thread_entry, RT_NULL,
                                      GD_RTU_A_THREAD_STACK, GD_RTU_A_THREAD_PRIO, 20);
    if (tid) rt_thread_startup(tid);
    #endif
    return 0;
}
MSH_CMD_EXPORT(gd_slave_a_start, Start Modbus Slave);
