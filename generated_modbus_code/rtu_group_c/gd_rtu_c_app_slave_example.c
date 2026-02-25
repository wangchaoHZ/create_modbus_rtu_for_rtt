/*
 * @Author: wangchao
 * @Date: 2026-02-25 08:50:32
 * @LastEditors: wangchao
 * @LastEditTime: 2026-02-25 08:50:32
 * @FilePath: \STD_BMS_MB_FW\group_c\gd_rtu_c_app_slave_example.c
 * @Description: Slave Example
 * Copyright (c) 2026 by Bingshan Guardian, All Rights Reserved.
 */

#include "gd_rtu_c_conf.h"
#include "gd_rtu_c_core.h"

extern int gd_rtu_c_init(void);
extern void gd_slave_c_thread_entry(void *p);

int gd_slave_c_start(void) {
    gd_rtu_c_init();
    #if (GD_RTU_C_STACK_ENABLE == 1)
    rt_thread_t tid = rt_thread_create(GD_RTU_C_THREAD_NAME, gd_slave_c_thread_entry, RT_NULL,
                                      GD_RTU_C_THREAD_STACK, GD_RTU_C_THREAD_PRIO, 20);
    if (tid) rt_thread_startup(tid);
    #endif
    return 0;
}
MSH_CMD_EXPORT(gd_slave_c_start, Start Modbus Slave);
