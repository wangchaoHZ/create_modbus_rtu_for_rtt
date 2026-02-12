/*
 * @Author: wangchao
 * @Date: 2026-02-12 12:32:40
 * @LastEditors: wangchao
 * @LastEditTime: 2026-02-12 12:32:40
 * @FilePath: \STD_BMS_MB_FW\group_b\gd_rtu_b_conf.h
 * @Description: 全局配置文件
 * Copyright (c) 2026 by Bingshan Guardian, All Rights Reserved.
 */

#ifndef __GD_RTU_B_CONF_H__
#define __GD_RTU_B_CONF_H__

#include <rtthread.h>

/* ================== 模块开关 ================== */
#define GD_RTU_B_STACK_ENABLE     1

/* ================== 硬件配置 ================== */
#define GD_RTU_B_SERIAL_NAME      "uart2"
#define GD_RTU_B_BAUD_RATE        115200
/* #define GD_RTU_B_RS485_PIN        GET_PIN(A, 8) */

/* ================== 关键时序 (Tick级) ================== */
/* 1. 接收断帧时间 (T3.5) */
/* 建议值: 5~10 (单位: OS Tick) */
#define GD_RTU_B_T35_TICK         5 

/* 2. 发送完成等待时间 (RS485 Toggle Delay) */
/* 作用: 延时等待硬件FIFO数据完全移出到总线 (丝滑方案) */
/* 建议值: 2~5 ticks */
#define GD_RTU_B_RS485_TX_WAIT_TICK  5

/* ================== 协议栈参数 ================== */
#define GD_RTU_B_SLAVE_ID         1
#define GD_RTU_B_BUF_SIZE         512 

/* ================== OS 资源配置 ================== */
#define GD_RTU_B_THREAD_NAME      "rtus_b" 
#define GD_RTU_B_THREAD_STACK     2048
#define GD_RTU_B_THREAD_PRIO      12
#define GD_RTU_B_THREAD_TICK      10 

/* ================== 限制配置 ================== */
#define GD_RTU_B_MAX_REG_CNT      125  
#define GD_RTU_B_MAX_COIL_CNT     2000 

#define GD_RTU_B_MAX_HOLDING_ADDR  10000 
#define GD_RTU_B_MAX_INPUT_ADDR    10000 
#define GD_RTU_B_MAX_COIL_ADDR     10000 
#define GD_RTU_B_MAX_DISCRETE_ADDR 10000 

/* ================== 主站高级配置 ================== */
#define GD_MASTER_B_TIMEOUT       1000 
#define GD_MASTER_B_LOST_CNT      10   
#define GD_MASTER_B_ONLINE_THR    3    
#define GD_MASTER_B_MAX_SLAVES    32   

/* ================== 调试开关 ================== */
#define GD_RTU_B_LOG_ENABLE       1

#endif
