/*
 * @Author: wangchao
 * @Date: 2026-02-25 08:50:32
 * @LastEditors: wangchao
 * @LastEditTime: 2026-02-25 08:50:32
 * @FilePath: \STD_BMS_MB_FW\group_eth2\gd_rtu_eth2_port.c
 * @Description: 驱动层 (Tick Send + Robust Recv)
 * Copyright (c) 2026 by Bingshan Guardian, All Rights Reserved.
 */

#include "gd_rtu_eth2_core.h"
#include "gd_rtu_eth2_virtual_io.h"
#include <rtdevice.h>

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

static rt_device_t s_dev = RT_NULL;
static rt_sem_t    s_sem = RT_NULL;
static rt_mutex_t  s_lock = RT_NULL;

/* Buffer Separation */
static rt_uint8_t  s_master_rx_buf[GD_RTU_ETH2_BUF_SIZE];
static rt_uint8_t  s_master_tx_buf[GD_RTU_ETH2_BUF_SIZE];
static rt_uint8_t  s_slave_rx_buf[GD_RTU_ETH2_BUF_SIZE];
static rt_uint8_t  s_slave_tx_buf[GD_RTU_ETH2_BUF_SIZE];

#if (GD_RTU_ETH2_STACK_ENABLE == 1)
static rt_uint8_t  s_slave_err_cnt[GD_MASTER_ETH2_MAX_SLAVES + 1];
static rt_uint8_t  s_slave_offline[GD_MASTER_ETH2_MAX_SLAVES + 1];
static rt_uint8_t  s_slave_succ_cnt[GD_MASTER_ETH2_MAX_SLAVES + 1];
#endif

static void _rs485(int tx) {
#ifdef GD_RTU_ETH2_RS485_PIN
    rt_pin_write(GD_RTU_ETH2_RS485_PIN, tx ? PIN_HIGH : PIN_LOW);
#endif
}

static rt_err_t _rx_ind(rt_device_t dev, rt_size_t size) {
    if (s_sem) rt_sem_release(s_sem);
    return RT_EOK;
}

static void _flush_rx_buffer(rt_uint8_t *buf) {
    rt_size_t len;
    do {
        len = rt_device_read(s_dev, 0, buf, GD_RTU_ETH2_BUF_SIZE);
        if (len > 0) LOG_D("Flush: %d bytes", len);
    } while (len > 0);
    rt_sem_control(s_sem, RT_IPC_CMD_RESET, RT_NULL);
}

/* 🟢 发送：OS Tick 延时，确保 FIFO 排空 */
static void _send_frame(rt_uint8_t *buf, rt_uint16_t len) {
    _rs485(1);
    rt_device_write(s_dev, 0, buf, len);
    rt_thread_mdelay(GD_RTU_ETH2_RS485_TX_WAIT_TICK);
    _rs485(0);
}

/* 🟢 接收：信号量 + Tick延时判断 (通用逻辑) */
static rt_size_t _recv_frame(rt_uint8_t *buf, rt_uint16_t max_len, rt_int32_t timeout_ms) {
    rt_size_t total_len = 0;

    /* 1. 等待首字节 */
    if (rt_sem_take(s_sem, rt_tick_from_millisecond(timeout_ms)) != RT_EOK) {
        return 0;
    }

    /* 2. 收到首字节后，只要有数据来就一直等，直到断帧超时 */
    while (1) {
        /* 如果收到数据，就继续等 T3.5，直到收不到为止 */
        if (rt_sem_take(s_sem, GD_RTU_ETH2_T35_TICK) != RT_EOK) {
            /* 超时未收到新数据，认为帧结束 */
            break;
        }
    }

    /* 3. 一次性读出所有数据 */
    total_len = rt_device_read(s_dev, 0, buf, max_len);
    return total_len;
}

static rt_int32_t _validate_response(rt_uint8_t *resp, rt_uint16_t len, rt_uint8_t slave, rt_uint8_t fc, 
                                     rt_uint16_t req_addr, rt_uint16_t req_val) 
{
    if (len < 4) return GD_ERR_ETH2_PDU_LEN;

    rt_uint16_t crc_calc = gd_rtu_eth2_crc16(resp, len - 2);
    rt_uint16_t crc_rcv  = resp[len - 2] | (resp[len - 1] << 8);
    if (crc_calc != crc_rcv) return GD_ERR_ETH2_CRC;

    if (resp[0] != slave) return GD_ERR_ETH2_ADDR_MISMATCH;

    if (resp[1] & 0x80) return GD_ERR_ETH2_EXCEPTION_BASE - resp[2];

    if (resp[1] != fc) return GD_ERR_ETH2_FC_MISMATCH;

    switch (fc) {
        case GD_FC_ETH2_READ_COILS:
        case GD_FC_ETH2_READ_DISCRETE:
        case GD_FC_ETH2_READ_HOLDING:
        case GD_FC_ETH2_READ_INPUT: {
            if (len < 5) return GD_ERR_ETH2_PDU_LEN;
            if (len != (3 + resp[2] + 2)) return GD_ERR_ETH2_BYTE_CNT;
            break;
        }
        case GD_FC_ETH2_WRITE_COIL:
        case GD_FC_ETH2_WRITE_REG: {
            if (len != 8) return GD_ERR_ETH2_PDU_LEN;
            rt_uint16_t r_addr = (resp[2]<<8)|resp[3];
            rt_uint16_t r_val  = (resp[4]<<8)|resp[5];
            if (r_addr != req_addr || r_val != req_val) return GD_ERR_ETH2_DATA_ECHO;
            break;
        }
        case GD_FC_ETH2_WRITE_MULTI_COIL:
        case GD_FC_ETH2_WRITE_MULTI_REG: {
            if (len != 8) return GD_ERR_ETH2_PDU_LEN;
            rt_uint16_t r_addr = (resp[2]<<8)|resp[3];
            rt_uint16_t r_quant = (resp[4]<<8)|resp[5];
            if (r_addr != req_addr || r_quant != req_val) return GD_ERR_ETH2_DATA_ECHO;
            break;
        }
        default: break; 
    }
    return GD_EX_ETH2_NONE;
}

static rt_err_t _master_req(rt_uint8_t slave, rt_uint8_t fc, rt_uint16_t addr, rt_uint16_t val, 
                            const void* data, rt_uint8_t dlen) 
{
#if (GD_RTU_ETH2_STACK_ENABLE == 0)
    return -RT_ERROR;
#endif
    rt_err_t ret = RT_EOK;
    rt_int32_t val_ret = GD_EX_ETH2_NONE;
    rt_size_t rlen = 0;

    if (!s_dev) return -RT_EIO;
    if (slave > GD_MASTER_ETH2_MAX_SLAVES) return -RT_EINVAL;

    rt_mutex_take(s_lock, RT_WAITING_FOREVER);
    _flush_rx_buffer(s_master_rx_buf);

    s_master_tx_buf[0]=slave; s_master_tx_buf[1]=fc; s_master_tx_buf[2]=addr>>8; s_master_tx_buf[3]=addr&0xFF;

    rt_uint16_t len = 0;
    if (fc == GD_FC_ETH2_WRITE_MULTI_COIL || fc == GD_FC_ETH2_WRITE_MULTI_REG) {
        s_master_tx_buf[4]=val>>8; s_master_tx_buf[5]=val&0xFF; s_master_tx_buf[6]=dlen;
        if ((7 + dlen + 2) > GD_RTU_ETH2_BUF_SIZE) { ret = -RT_ENOMEM; goto __exit; }
        rt_memcpy(&s_master_tx_buf[7], data, dlen);
        len = 7 + dlen;
    } else {
        s_master_tx_buf[4]=val>>8; s_master_tx_buf[5]=val&0xFF;
        len = 6;
    }

    rt_uint16_t crc = gd_rtu_eth2_crc16(s_master_tx_buf, len);
    s_master_tx_buf[len++]=crc&0xFF; s_master_tx_buf[len++]=crc>>8;

    LOG_D("M-TX S:%d FC:%02X", slave, fc);

    _send_frame(s_master_tx_buf, len);

    if (slave == 0) {
        rt_mutex_release(s_lock);
        return RT_EOK;
    }

    /* Master Receive */
    rlen = _recv_frame(s_master_rx_buf, GD_RTU_ETH2_BUF_SIZE, GD_MASTER_ETH2_TIMEOUT);

    if (rlen == 0) {
        ret = -RT_ETIMEOUT;
        LOG_W("M-TimeOut S:%d", slave);
        goto __update_offline;
    }

    val_ret = _validate_response(s_master_rx_buf, rlen, slave, fc, addr, val);

    if (val_ret != GD_EX_ETH2_NONE) {
        if (val_ret <= GD_ERR_ETH2_EXCEPTION_BASE) {
            LOG_W("RX EX: %s (%d)", gd_rtu_eth2_strerror(val_ret), GD_ERR_ETH2_EXCEPTION_BASE - val_ret);
            ret = val_ret; 
            s_slave_err_cnt[slave] = 0; 
            s_slave_succ_cnt[slave] = GD_MASTER_ETH2_ONLINE_THR; 
            goto __exit;
        } else {
            ret = -RT_ERROR; 
            LOG_W("Val Err: %s", gd_rtu_eth2_strerror(val_ret));
            goto __update_offline;
        }
    }

__update_offline:
    if (slave < GD_MASTER_ETH2_MAX_SLAVES) {
        if (ret == RT_EOK) {
            s_slave_err_cnt[slave] = 0;
            if (s_slave_offline[slave]) {
                s_slave_succ_cnt[slave]++;
                if (s_slave_succ_cnt[slave] >= GD_MASTER_ETH2_ONLINE_THR) {
                    s_slave_offline[slave] = 0;
                    s_slave_succ_cnt[slave] = 0;
                    LOG_I("S:%d Online", slave);
                }
            }
        } else {
            s_slave_succ_cnt[slave] = 0;
            if (s_slave_err_cnt[slave] < 255) s_slave_err_cnt[slave]++;
            if (s_slave_err_cnt[slave] >= GD_MASTER_ETH2_LOST_CNT && !s_slave_offline[slave]) {
                s_slave_offline[slave] = 1;
                LOG_W("S:%d Offline", slave);
            }
        }
    }

__exit:
    rt_mutex_release(s_lock);
    return ret;
}

/* --- API Wrappers --- */
rt_err_t gd_master_eth2_read_coils(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint8_t *out) {
    if (_master_req(slave, GD_FC_ETH2_READ_COILS, addr, cnt, NULL, 0) == RT_EOK) {
        rt_memcpy(out, &s_master_rx_buf[3], s_master_rx_buf[2]); return RT_EOK;
    } return -RT_ERROR;
}
rt_err_t gd_master_eth2_read_discrete(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint8_t *out) {
    if (_master_req(slave, GD_FC_ETH2_READ_DISCRETE, addr, cnt, NULL, 0) == RT_EOK) {
        rt_memcpy(out, &s_master_rx_buf[3], s_master_rx_buf[2]); return RT_EOK;
    } return -RT_ERROR;
}
rt_err_t gd_master_eth2_read_holding(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint16_t *out) {
    if (_master_req(slave, GD_FC_ETH2_READ_HOLDING, addr, cnt, NULL, 0) == RT_EOK) {
        rt_uint16_t i;
        for(i=0; i<cnt; i++) out[i]=(s_master_rx_buf[3+i*2]<<8)|s_master_rx_buf[4+i*2]; return RT_EOK;
    } return -RT_ERROR;
}
rt_err_t gd_master_eth2_read_input(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint16_t *out) {
    if (_master_req(slave, GD_FC_ETH2_READ_INPUT, addr, cnt, NULL, 0) == RT_EOK) {
        rt_uint16_t i;
        for(i=0; i<cnt; i++) out[i]=(s_master_rx_buf[3+i*2]<<8)|s_master_rx_buf[4+i*2]; return RT_EOK;
    } return -RT_ERROR;
}
rt_err_t gd_master_eth2_write_single_coil(rt_uint8_t slave, rt_uint16_t addr, rt_uint8_t state) {
    return _master_req(slave, GD_FC_ETH2_WRITE_COIL, addr, state?0xFF00:0x0000, NULL, 0);
}
rt_err_t gd_master_eth2_write_single_reg(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t val) {
    return _master_req(slave, GD_FC_ETH2_WRITE_REG, addr, val, NULL, 0);
}
rt_err_t gd_master_eth2_write_multi_coils(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, const rt_uint8_t *data) {
    return _master_req(slave, GD_FC_ETH2_WRITE_MULTI_COIL, addr, cnt, data, (cnt+7)/8);
}
rt_err_t gd_master_eth2_write_multi_regs(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, const rt_uint16_t *data) {
    rt_uint8_t tmp[250];
    rt_uint16_t i;
    for(i=0; i<cnt; i++) { tmp[i*2]=data[i]>>8; tmp[i*2+1]=data[i]&0xFF; }
    return _master_req(slave, GD_FC_ETH2_WRITE_MULTI_REG, addr, cnt, tmp, cnt*2);
}

rt_bool_t gd_master_eth2_is_offline(rt_uint8_t slave_id) {
#if (GD_RTU_ETH2_STACK_ENABLE == 1)
    if (slave_id >= GD_MASTER_ETH2_MAX_SLAVES) return RT_TRUE;
    return s_slave_offline[slave_id] ? RT_TRUE : RT_FALSE;
#else
    return RT_FALSE;
#endif
}
void gd_master_eth2_reset_slave(rt_uint8_t slave_id) {
#if (GD_RTU_ETH2_STACK_ENABLE == 1)
    if (slave_id < GD_MASTER_ETH2_MAX_SLAVES) { s_slave_err_cnt[slave_id]=0; s_slave_offline[slave_id]=0; }
#endif
}

void gd_slave_eth2_thread_entry(void *p) {
#if (GD_RTU_ETH2_STACK_ENABLE == 1)
    /* 上电净化 */
    rt_thread_mdelay(200);
    _flush_rx_buffer(s_slave_rx_buf);
    LOG_I("Slave Ready.");

    while(1) {
        /* 🟢 修复：从站必须等待完整帧，不能只等一次信号量 */
        /* 1. 等待第一个字节 */
        if (rt_sem_take(s_sem, RT_WAITING_FOREVER) == RT_EOK) {

            /* 2. 循环等待后续字节，直到 T3.5 断帧 */
            /* 即使是大包数据 (256Bytes)，只要字符连续，就会在此循环保持 */
            while(rt_sem_take(s_sem, GD_RTU_ETH2_T35_TICK) == RT_EOK) {
                /* Keep waiting */
            }

            /* 3. 断帧后一次性读出 */
            rt_size_t len = rt_device_read(s_dev, 0, s_slave_rx_buf, GD_RTU_ETH2_BUF_SIZE);

            if (len > 0) {
                rt_uint16_t tlen = gd_rtu_eth2_core_process(GD_RTU_ETH2_SLAVE_ID, s_slave_tx_buf, s_slave_rx_buf, len, &g_virtual_io_eth2_cb);
                if (tlen > 0) {
                    _send_frame(s_slave_tx_buf, tlen);
                    LOG_D("Slave TX: %d", tlen);
                } else {
                    _flush_rx_buffer(s_slave_rx_buf);
                }
            }
            /* 重置信号量 */
            rt_sem_control(s_sem, RT_IPC_CMD_RESET, RT_NULL);
        }
    }
#endif
}

int gd_rtu_eth2_init(void) {
#if (GD_RTU_ETH2_STACK_ENABLE == 0)
    return 0;
#endif
#ifdef GD_RTU_ETH2_RS485_PIN
    rt_pin_mode(GD_RTU_ETH2_RS485_PIN, PIN_MODE_OUTPUT); _rs485(0);
#endif
    s_dev = rt_device_find(GD_RTU_ETH2_SERIAL_NAME);
    if (!s_dev) { LOG_E("Dev Err"); return -1; }
    struct serial_configure cfg = RT_SERIAL_CONFIG_DEFAULT;
    cfg.baud_rate = GD_RTU_ETH2_BAUD_RATE;
    cfg.bufsz     = GD_RTU_ETH2_BUF_SIZE;
    rt_device_control(s_dev, RT_DEVICE_CTRL_CONFIG, &cfg);
    s_sem = rt_sem_create("gs_eth2", 0, RT_IPC_FLAG_FIFO);
    s_lock = rt_mutex_create("gl_eth2", RT_IPC_FLAG_FIFO);
    rt_device_open(s_dev, RT_DEVICE_FLAG_INT_RX | RT_DEVICE_OFLAG_RDWR);
    rt_device_set_rx_indicate(s_dev, _rx_ind);
    LOG_I("Init OK %s", GD_RTU_ETH2_SERIAL_NAME);
    return 0;
}
