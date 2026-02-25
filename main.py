import os
import datetime

# ==============================================================================
# 配置部分
# ==============================================================================
VARIANTS = ['a', 'b', 'c', 'd',"eth2","eth3"]
BASE_OUTPUT_DIR = "generated_modbus_code"
AUTHOR = "wangchao"
COPYRIGHT_YEAR = "2026"
PROJECT_ROOT = r"\STD_BMS_MB_FW"

# ==============================================================================
# 1. 源代码模板
# ==============================================================================

source_templates = {
    # --------------------------------------------------------------------------
    "gd_rtu_conf.h": ("全局配置文件", r"""
#ifndef __GD_RTU_CONF_H__
#define __GD_RTU_CONF_H__

#include <rtthread.h>

/* ================== 模块开关 ================== */
#define GD_RTU_STACK_ENABLE     1

/* ================== 硬件配置 ================== */
#define GD_RTU_SERIAL_NAME      "uart1"
#define GD_RTU_BAUD_RATE        115200
/* #define GD_RTU_RS485_PIN        GET_PIN(A, 8) */

/* ================== 关键时序 (Tick级) ================== */
/* 1. 接收断帧时间 (T3.5) */
/* 建议值: 5~10 (单位: OS Tick) */
#define GD_RTU_T35_TICK         5 

/* 2. 发送完成等待时间 (RS485 Toggle Delay) */
/* 作用: 延时等待硬件FIFO数据完全移出到总线 (丝滑方案) */
/* 建议值: 2~5 ticks */
#define GD_RTU_RS485_TX_WAIT_TICK  5

/* ================== 协议栈参数 ================== */
#define GD_RTU_SLAVE_ID         1
#define GD_RTU_BUF_SIZE         512 

/* ================== OS 资源配置 ================== */
#define GD_RTU_THREAD_NAME      "rtus" 
#define GD_RTU_THREAD_STACK     2048
#define GD_RTU_THREAD_PRIO      12
#define GD_RTU_THREAD_TICK      10 

/* ================== 限制配置 ================== */
#define GD_RTU_MAX_REG_CNT      125  
#define GD_RTU_MAX_COIL_CNT     2000 

#define GD_RTU_MAX_HOLDING_ADDR  10000 
#define GD_RTU_MAX_INPUT_ADDR    10000 
#define GD_RTU_MAX_COIL_ADDR     10000 
#define GD_RTU_MAX_DISCRETE_ADDR 10000 

/* ================== 主站高级配置 ================== */
#define GD_MASTER_TIMEOUT       1000 
#define GD_MASTER_LOST_CNT      10   
#define GD_MASTER_ONLINE_THR    3    
#define GD_MASTER_MAX_SLAVES    32   

/* ================== 调试开关 ================== */
#define GD_RTU_LOG_ENABLE       1

#endif
"""),

    # --------------------------------------------------------------------------
    "gd_rtu_core.h": ("核心接口定义", r"""
#ifndef __GD_RTU_CORE_H__
#define __GD_RTU_CORE_H__

#include "gd_rtu_conf.h"

/* --- 功能码 --- */
#define GD_FC_READ_COILS        0x01
#define GD_FC_READ_DISCRETE     0x02
#define GD_FC_READ_HOLDING      0x03
#define GD_FC_READ_INPUT        0x04
#define GD_FC_WRITE_COIL        0x05
#define GD_FC_WRITE_REG         0x06
#define GD_FC_WRITE_MULTI_COIL  0x0F
#define GD_FC_WRITE_MULTI_REG   0x10

/* --- 异常码 --- */
#define GD_EX_NONE              0x00
#define GD_EX_ILLEGAL_FUNC      0x01
#define GD_EX_ILLEGAL_ADDR      0x02
#define GD_EX_ILLEGAL_VAL       0x03
#define GD_EX_SLAVE_FAIL        0x04

/* --- 内部错误码 --- */
#define GD_ERR_TIMEOUT          (-1)
#define GD_ERR_CRC              (-2)
#define GD_ERR_PDU_LEN          (-3)
#define GD_ERR_FC_MISMATCH      (-4)
#define GD_ERR_ADDR_MISMATCH    (-5)
#define GD_ERR_BYTE_CNT         (-6)
#define GD_ERR_DATA_ECHO        (-7) 

#define GD_ERR_EXCEPTION_BASE   (-64) 

/* --- 回调接口 (RT类型) --- */
typedef struct {
    rt_uint8_t (*read_coils)   (rt_uint16_t addr, rt_uint16_t count, rt_uint8_t *byte_buf);
    rt_uint8_t (*read_discrete)(rt_uint16_t addr, rt_uint16_t count, rt_uint8_t *byte_buf);
    rt_uint8_t (*read_holding) (rt_uint16_t addr, rt_uint16_t count, rt_uint16_t *reg_buf);
    rt_uint8_t (*read_input)   (rt_uint16_t addr, rt_uint16_t count, rt_uint16_t *reg_buf);
    rt_uint8_t (*write_coils)  (rt_uint16_t addr, rt_uint16_t count, const rt_uint8_t *byte_buf);
    rt_uint8_t (*write_holding)(rt_uint16_t addr, rt_uint16_t count, const rt_uint16_t *reg_buf);
} gd_rtu_callbacks_t;

rt_uint16_t gd_rtu_core_process(rt_uint8_t slave_id, rt_uint8_t *tx_buf, rt_uint8_t *rx_buf, rt_uint16_t rx_len, const gd_rtu_callbacks_t *cb);
rt_uint16_t gd_rtu_crc16(rt_uint8_t *buf, rt_uint16_t len);
const char* gd_rtu_strerror(rt_int32_t err_code);

/* --- API --- */
rt_bool_t gd_master_is_offline(rt_uint8_t slave_id);
void gd_master_reset_slave(rt_uint8_t slave_id);

rt_err_t gd_master_read_coils(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint8_t *out_buf);
rt_err_t gd_master_read_discrete(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint8_t *out_buf);
rt_err_t gd_master_read_holding(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint16_t *out_reg);
rt_err_t gd_master_read_input(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint16_t *out_reg);
rt_err_t gd_master_write_single_coil(rt_uint8_t slave, rt_uint16_t addr, rt_uint8_t state);
rt_err_t gd_master_write_multi_coils(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, const rt_uint8_t *data);
rt_err_t gd_master_write_single_reg(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t val);
rt_err_t gd_master_write_multi_regs(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, const rt_uint16_t *data);

#endif
"""),

    # --------------------------------------------------------------------------
    "gd_rtu_core.c": ("内核实现", r"""
#include "gd_rtu_core.h"

#if GD_RTU_LOG_ENABLE
#define DBG_TAG "GD_RTU"
#define DBG_LVL DBG_LOG
#include <rtdbg.h>
#else
#define LOG_D(...)
#define LOG_I(...)
#define LOG_W(...)
#define LOG_E(...)
#endif

const char* gd_rtu_strerror(rt_int32_t err_code) {
    if (err_code == RT_EOK) return "OK";
    if (err_code == GD_ERR_TIMEOUT) return "Timeout";
    if (err_code == GD_ERR_CRC) return "CRC Error";
    if (err_code == GD_ERR_PDU_LEN) return "PDU Len Error";
    if (err_code == GD_ERR_FC_MISMATCH) return "FC Mismatch";
    if (err_code == GD_ERR_ADDR_MISMATCH) return "Addr Mismatch";
    if (err_code == GD_ERR_BYTE_CNT) return "Byte Count Error";
    if (err_code == GD_ERR_DATA_ECHO) return "Data Echo Error";
    if (err_code <= GD_ERR_EXCEPTION_BASE) return "Slave Exception";
    return "Error";
}

rt_uint16_t gd_rtu_crc16(rt_uint8_t *buf, rt_uint16_t len) {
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
    if (len + 2 > GD_RTU_BUF_SIZE) {
        LOG_E("Core TX Overflow! Len:%d", len);
        return 0;
    }
    rt_uint16_t crc = gd_rtu_crc16(tx, len);
    tx[len++] = crc & 0xFF; tx[len++] = crc >> 8;
    return len;
}

static rt_uint16_t _ex(rt_uint8_t slave, rt_uint8_t *tx, rt_uint8_t fc, rt_uint8_t ex) {
    if (slave == 0) return 0;
    LOG_W("Slave EX: FC=%02X Code=%02X", fc, ex);
    tx[0] = slave; tx[1] = fc | 0x80; tx[2] = ex;
    return _resp(tx, 3);
}

rt_uint16_t gd_rtu_core_process(rt_uint8_t slave_id, rt_uint8_t *tx, rt_uint8_t *rx, rt_uint16_t len, const gd_rtu_callbacks_t *cb) {
    rt_uint8_t ex = GD_EX_NONE;

    if (len < 4) return 0;
    if (rx[0] != slave_id && rx[0] != 0) return 0;

    rt_uint16_t crc_in = rx[len-2] | (rx[len-1]<<8);
    if (gd_rtu_crc16(rx, len-2) != crc_in) {
        LOG_W("Slave CRC Err!");
        return 0;
    }

    rt_uint8_t fc = rx[1];
    rt_uint16_t addr = (rx[2]<<8)|rx[3];
    rt_uint16_t val  = (rx[4]<<8)|rx[5];

    LOG_D("Slave RX: FC=%02X Addr=%d Val=%d", fc, addr, val);

    tx[0] = rx[0]; tx[1] = fc;

    switch (fc) {
    case GD_FC_READ_COILS:
    case GD_FC_READ_DISCRETE: {
        if (len < 8) return 0; 
        if (val < 1 || val > GD_RTU_MAX_COIL_CNT) { ex = GD_EX_ILLEGAL_VAL; break; }
        if (addr + val > GD_RTU_MAX_COIL_ADDR) { ex = GD_EX_ILLEGAL_ADDR; break; }

        rt_uint8_t bytes = (val+7)/8;
        if (bytes > GD_RTU_BUF_SIZE - 5) { ex = GD_EX_SLAVE_FAIL; break; }

        /* Clear Buffer */
        rt_memset(&tx[3], 0, bytes);

        if (fc == GD_FC_READ_COILS && cb && cb->read_coils) ex = cb->read_coils(addr, val, &tx[3]);
        else if (fc == GD_FC_READ_DISCRETE && cb && cb->read_discrete) ex = cb->read_discrete(addr, val, &tx[3]);
        else ex = GD_EX_ILLEGAL_FUNC;

        if (ex == 0) {
            tx[2] = bytes;
            return _resp(tx, 3 + bytes);
        }
        break;
    }

    case GD_FC_READ_HOLDING:
    case GD_FC_READ_INPUT: {
        if (len < 8) return 0;
        if (val < 1 || val > GD_RTU_MAX_REG_CNT) { ex = GD_EX_ILLEGAL_VAL; break; }
        rt_uint16_t max_addr = (fc==GD_FC_READ_HOLDING) ? GD_RTU_MAX_HOLDING_ADDR : GD_RTU_MAX_INPUT_ADDR;
        if (addr + val > max_addr) { ex = GD_EX_ILLEGAL_ADDR; break; }

        if ((val * 2) > (GD_RTU_BUF_SIZE - 5)) { ex = GD_EX_SLAVE_FAIL; break; }

        if (fc == GD_FC_READ_HOLDING && cb && cb->read_holding) ex = cb->read_holding(addr, val, (rt_uint16_t*)&tx[3]);
        else if (fc == GD_FC_READ_INPUT && cb && cb->read_input) ex = cb->read_input(addr, val, (rt_uint16_t*)&tx[3]);
        else ex = GD_EX_ILLEGAL_FUNC;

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

    case GD_FC_WRITE_COIL: {
        if (len < 8) return 0;
        if (val!=0 && val!=0xFF00) { ex = GD_EX_ILLEGAL_VAL; break; }
        rt_uint8_t st = (val==0xFF00);
        if (cb && cb->write_coils) ex = cb->write_coils(addr, 1, &st);
        else ex = GD_EX_ILLEGAL_FUNC;
        if (ex == 0) { rt_memcpy(&tx[2], &rx[2], 4); return _resp(tx, 5); }
        break;
    }

    case GD_FC_WRITE_REG: {
        if (len < 8) return 0;
        if (addr >= GD_RTU_MAX_HOLDING_ADDR) { ex = GD_EX_ILLEGAL_ADDR; break; }

        if (cb && cb->write_holding) ex = cb->write_holding(addr, 1, &val);
        else ex = GD_EX_ILLEGAL_FUNC;
        if (ex == 0) { rt_memcpy(&tx[2], &rx[2], 4); return _resp(tx, 5); }
        break;
    }

    case GD_FC_WRITE_MULTI_COIL: {
        rt_uint8_t byte_cnt = rx[6];
        if (val < 1 || val > GD_RTU_MAX_COIL_CNT || byte_cnt != (val+7)/8) { ex = GD_EX_ILLEGAL_VAL; break; }
        if (cb && cb->write_coils) ex = cb->write_coils(addr, val, &rx[7]);
        else ex = GD_EX_ILLEGAL_FUNC;
        if (ex == 0) {
            tx[2]=addr>>8; tx[3]=addr&0xFF; tx[4]=val>>8; tx[5]=val&0xFF;
            return _resp(tx, 5);
        }
        break;
    }

    case GD_FC_WRITE_MULTI_REG: {
        rt_uint8_t byte_cnt = rx[6];
        if (val < 1 || val > GD_RTU_MAX_REG_CNT || byte_cnt != val*2) { ex = GD_EX_ILLEGAL_VAL; break; }
        if (cb && cb->write_holding) {
            rt_uint16_t i;
            rt_uint16_t tmp_vals[125]; 
            rt_uint16_t *p_src = (rt_uint16_t*)&rx[7];
            /* 零污染：使用临时Buffer，不修改rx */
            for(i=0; i<val; i++) tmp_vals[i] = (p_src[i]>>8) | (p_src[i]<<8);
            ex = cb->write_holding(addr, val, tmp_vals);
        } else ex = GD_EX_ILLEGAL_FUNC;

        if (ex == 0) {
            tx[2]=addr>>8; tx[3]=addr&0xFF; tx[4]=val>>8; tx[5]=val&0xFF;
            return _resp(tx, 5);
        }
        break;
    }
    default: ex = GD_EX_ILLEGAL_FUNC; break;
    }
    return _ex(slave_id, tx, fc, ex);
}
"""),

    # --------------------------------------------------------------------------
    "gd_rtu_port.c": ("驱动层 (Tick Send + Robust Recv)", r"""
#include "gd_rtu_core.h"
#include "gd_rtu_virtual_io.h"
#include <rtdevice.h>

#if GD_RTU_LOG_ENABLE
#define DBG_TAG "GD_RTU"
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
static rt_uint8_t  s_master_rx_buf[GD_RTU_BUF_SIZE];
static rt_uint8_t  s_master_tx_buf[GD_RTU_BUF_SIZE];
static rt_uint8_t  s_slave_rx_buf[GD_RTU_BUF_SIZE];
static rt_uint8_t  s_slave_tx_buf[GD_RTU_BUF_SIZE];

#if (GD_RTU_STACK_ENABLE == 1)
static rt_uint8_t  s_slave_err_cnt[GD_MASTER_MAX_SLAVES + 1];
static rt_uint8_t  s_slave_offline[GD_MASTER_MAX_SLAVES + 1];
static rt_uint8_t  s_slave_succ_cnt[GD_MASTER_MAX_SLAVES + 1];
#endif

static void _rs485(int tx) {
#ifdef GD_RTU_RS485_PIN
    rt_pin_write(GD_RTU_RS485_PIN, tx ? PIN_HIGH : PIN_LOW);
#endif
}

static rt_err_t _rx_ind(rt_device_t dev, rt_size_t size) {
    if (s_sem) rt_sem_release(s_sem);
    return RT_EOK;
}

static void _flush_rx_buffer(rt_uint8_t *buf) {
    rt_size_t len;
    do {
        len = rt_device_read(s_dev, 0, buf, GD_RTU_BUF_SIZE);
        if (len > 0) LOG_D("Flush: %d bytes", len);
    } while (len > 0);
    rt_sem_control(s_sem, RT_IPC_CMD_RESET, RT_NULL);
}

/* 🟢 发送：OS Tick 延时，确保 FIFO 排空 */
static void _send_frame(rt_uint8_t *buf, rt_uint16_t len) {
    _rs485(1);
    rt_device_write(s_dev, 0, buf, len);
    rt_thread_mdelay(GD_RTU_RS485_TX_WAIT_TICK);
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
        if (rt_sem_take(s_sem, GD_RTU_T35_TICK) != RT_EOK) {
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
    if (len < 4) return GD_ERR_PDU_LEN;

    rt_uint16_t crc_calc = gd_rtu_crc16(resp, len - 2);
    rt_uint16_t crc_rcv  = resp[len - 2] | (resp[len - 1] << 8);
    if (crc_calc != crc_rcv) return GD_ERR_CRC;

    if (resp[0] != slave) return GD_ERR_ADDR_MISMATCH;

    if (resp[1] & 0x80) return GD_ERR_EXCEPTION_BASE - resp[2];

    if (resp[1] != fc) return GD_ERR_FC_MISMATCH;

    switch (fc) {
        case GD_FC_READ_COILS:
        case GD_FC_READ_DISCRETE:
        case GD_FC_READ_HOLDING:
        case GD_FC_READ_INPUT: {
            if (len < 5) return GD_ERR_PDU_LEN;
            if (len != (3 + resp[2] + 2)) return GD_ERR_BYTE_CNT;
            break;
        }
        case GD_FC_WRITE_COIL:
        case GD_FC_WRITE_REG: {
            if (len != 8) return GD_ERR_PDU_LEN;
            rt_uint16_t r_addr = (resp[2]<<8)|resp[3];
            rt_uint16_t r_val  = (resp[4]<<8)|resp[5];
            if (r_addr != req_addr || r_val != req_val) return GD_ERR_DATA_ECHO;
            break;
        }
        case GD_FC_WRITE_MULTI_COIL:
        case GD_FC_WRITE_MULTI_REG: {
            if (len != 8) return GD_ERR_PDU_LEN;
            rt_uint16_t r_addr = (resp[2]<<8)|resp[3];
            rt_uint16_t r_quant = (resp[4]<<8)|resp[5];
            if (r_addr != req_addr || r_quant != req_val) return GD_ERR_DATA_ECHO;
            break;
        }
        default: break; 
    }
    return GD_EX_NONE;
}

static rt_err_t _master_req(rt_uint8_t slave, rt_uint8_t fc, rt_uint16_t addr, rt_uint16_t val, 
                            const void* data, rt_uint8_t dlen) 
{
#if (GD_RTU_STACK_ENABLE == 0)
    return -RT_ERROR;
#endif
    rt_err_t ret = RT_EOK;
    rt_int32_t val_ret = GD_EX_NONE;
    rt_size_t rlen = 0;

    if (!s_dev) return -RT_EIO;
    if (slave > GD_MASTER_MAX_SLAVES) return -RT_EINVAL;

    rt_mutex_take(s_lock, RT_WAITING_FOREVER);
    _flush_rx_buffer(s_master_rx_buf);

    s_master_tx_buf[0]=slave; s_master_tx_buf[1]=fc; s_master_tx_buf[2]=addr>>8; s_master_tx_buf[3]=addr&0xFF;

    rt_uint16_t len = 0;
    if (fc == GD_FC_WRITE_MULTI_COIL || fc == GD_FC_WRITE_MULTI_REG) {
        s_master_tx_buf[4]=val>>8; s_master_tx_buf[5]=val&0xFF; s_master_tx_buf[6]=dlen;
        if ((7 + dlen + 2) > GD_RTU_BUF_SIZE) { ret = -RT_ENOMEM; goto __exit; }
        rt_memcpy(&s_master_tx_buf[7], data, dlen);
        len = 7 + dlen;
    } else {
        s_master_tx_buf[4]=val>>8; s_master_tx_buf[5]=val&0xFF;
        len = 6;
    }

    rt_uint16_t crc = gd_rtu_crc16(s_master_tx_buf, len);
    s_master_tx_buf[len++]=crc&0xFF; s_master_tx_buf[len++]=crc>>8;

    LOG_D("M-TX S:%d FC:%02X", slave, fc);

    _send_frame(s_master_tx_buf, len);

    if (slave == 0) {
        rt_mutex_release(s_lock);
        return RT_EOK;
    }

    /* Master Receive */
    rlen = _recv_frame(s_master_rx_buf, GD_RTU_BUF_SIZE, GD_MASTER_TIMEOUT);

    if (rlen == 0) {
        ret = -RT_ETIMEOUT;
        LOG_W("M-TimeOut S:%d", slave);
        goto __update_offline;
    }

    val_ret = _validate_response(s_master_rx_buf, rlen, slave, fc, addr, val);

    if (val_ret != GD_EX_NONE) {
        if (val_ret <= GD_ERR_EXCEPTION_BASE) {
            LOG_W("RX EX: %s (%d)", gd_rtu_strerror(val_ret), GD_ERR_EXCEPTION_BASE - val_ret);
            ret = val_ret; 
            s_slave_err_cnt[slave] = 0; 
            s_slave_succ_cnt[slave] = GD_MASTER_ONLINE_THR; 
            goto __exit;
        } else {
            ret = -RT_ERROR; 
            LOG_W("Val Err: %s", gd_rtu_strerror(val_ret));
            goto __update_offline;
        }
    }

__update_offline:
    if (slave < GD_MASTER_MAX_SLAVES) {
        if (ret == RT_EOK) {
            s_slave_err_cnt[slave] = 0;
            if (s_slave_offline[slave]) {
                s_slave_succ_cnt[slave]++;
                if (s_slave_succ_cnt[slave] >= GD_MASTER_ONLINE_THR) {
                    s_slave_offline[slave] = 0;
                    s_slave_succ_cnt[slave] = 0;
                    LOG_I("S:%d Online", slave);
                }
            }
        } else {
            s_slave_succ_cnt[slave] = 0;
            if (s_slave_err_cnt[slave] < 255) s_slave_err_cnt[slave]++;
            if (s_slave_err_cnt[slave] >= GD_MASTER_LOST_CNT && !s_slave_offline[slave]) {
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
rt_err_t gd_master_read_coils(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint8_t *out) {
    if (_master_req(slave, GD_FC_READ_COILS, addr, cnt, NULL, 0) == RT_EOK) {
        rt_memcpy(out, &s_master_rx_buf[3], s_master_rx_buf[2]); return RT_EOK;
    } return -RT_ERROR;
}
rt_err_t gd_master_read_discrete(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint8_t *out) {
    if (_master_req(slave, GD_FC_READ_DISCRETE, addr, cnt, NULL, 0) == RT_EOK) {
        rt_memcpy(out, &s_master_rx_buf[3], s_master_rx_buf[2]); return RT_EOK;
    } return -RT_ERROR;
}
rt_err_t gd_master_read_holding(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint16_t *out) {
    if (_master_req(slave, GD_FC_READ_HOLDING, addr, cnt, NULL, 0) == RT_EOK) {
        rt_uint16_t i;
        for(i=0; i<cnt; i++) out[i]=(s_master_rx_buf[3+i*2]<<8)|s_master_rx_buf[4+i*2]; return RT_EOK;
    } return -RT_ERROR;
}
rt_err_t gd_master_read_input(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, rt_uint16_t *out) {
    if (_master_req(slave, GD_FC_READ_INPUT, addr, cnt, NULL, 0) == RT_EOK) {
        rt_uint16_t i;
        for(i=0; i<cnt; i++) out[i]=(s_master_rx_buf[3+i*2]<<8)|s_master_rx_buf[4+i*2]; return RT_EOK;
    } return -RT_ERROR;
}
rt_err_t gd_master_write_single_coil(rt_uint8_t slave, rt_uint16_t addr, rt_uint8_t state) {
    return _master_req(slave, GD_FC_WRITE_COIL, addr, state?0xFF00:0x0000, NULL, 0);
}
rt_err_t gd_master_write_single_reg(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t val) {
    return _master_req(slave, GD_FC_WRITE_REG, addr, val, NULL, 0);
}
rt_err_t gd_master_write_multi_coils(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, const rt_uint8_t *data) {
    return _master_req(slave, GD_FC_WRITE_MULTI_COIL, addr, cnt, data, (cnt+7)/8);
}
rt_err_t gd_master_write_multi_regs(rt_uint8_t slave, rt_uint16_t addr, rt_uint16_t cnt, const rt_uint16_t *data) {
    rt_uint8_t tmp[250];
    rt_uint16_t i;
    for(i=0; i<cnt; i++) { tmp[i*2]=data[i]>>8; tmp[i*2+1]=data[i]&0xFF; }
    return _master_req(slave, GD_FC_WRITE_MULTI_REG, addr, cnt, tmp, cnt*2);
}

rt_bool_t gd_master_is_offline(rt_uint8_t slave_id) {
#if (GD_RTU_STACK_ENABLE == 1)
    if (slave_id >= GD_MASTER_MAX_SLAVES) return RT_TRUE;
    return s_slave_offline[slave_id] ? RT_TRUE : RT_FALSE;
#else
    return RT_FALSE;
#endif
}
void gd_master_reset_slave(rt_uint8_t slave_id) {
#if (GD_RTU_STACK_ENABLE == 1)
    if (slave_id < GD_MASTER_MAX_SLAVES) { s_slave_err_cnt[slave_id]=0; s_slave_offline[slave_id]=0; }
#endif
}

void gd_slave_thread_entry(void *p) {
#if (GD_RTU_STACK_ENABLE == 1)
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
            while(rt_sem_take(s_sem, GD_RTU_T35_TICK) == RT_EOK) {
                /* Keep waiting */
            }

            /* 3. 断帧后一次性读出 */
            rt_size_t len = rt_device_read(s_dev, 0, s_slave_rx_buf, GD_RTU_BUF_SIZE);

            if (len > 0) {
                rt_uint16_t tlen = gd_rtu_core_process(GD_RTU_SLAVE_ID, s_slave_tx_buf, s_slave_rx_buf, len, &g_virtual_io_cb);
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

int gd_rtu_init(void) {
#if (GD_RTU_STACK_ENABLE == 0)
    return 0;
#endif
#ifdef GD_RTU_RS485_PIN
    rt_pin_mode(GD_RTU_RS485_PIN, PIN_MODE_OUTPUT); _rs485(0);
#endif
    s_dev = rt_device_find(GD_RTU_SERIAL_NAME);
    if (!s_dev) { LOG_E("Dev Err"); return -1; }
    struct serial_configure cfg = RT_SERIAL_CONFIG_DEFAULT;
    cfg.baud_rate = GD_RTU_BAUD_RATE;
    cfg.bufsz     = GD_RTU_BUF_SIZE;
    rt_device_control(s_dev, RT_DEVICE_CTRL_CONFIG, &cfg);
    s_sem = rt_sem_create("gs", 0, RT_IPC_FLAG_FIFO);
    s_lock = rt_mutex_create("gl", RT_IPC_FLAG_FIFO);
    rt_device_open(s_dev, RT_DEVICE_FLAG_DMA_RX | RT_DEVICE_OFLAG_RDWR);
    rt_device_set_rx_indicate(s_dev, _rx_ind);
    LOG_I("Init OK %s", GD_RTU_SERIAL_NAME);
    return 0;
}
"""),

    # --------------------------------------------------------------------------
    "gd_rtu_virtual_io.h": ("业务接口", r"""
#ifndef __GD_RTU_VIRTUAL_IO_H__
#define __GD_RTU_VIRTUAL_IO_H__

#include "gd_rtu_core.h"

extern const gd_rtu_callbacks_t g_virtual_io_cb;

#endif
"""),

    # --------------------------------------------------------------------------
    "gd_rtu_virtual_io.c": ("业务实现 (Range Check)", r"""
#include "gd_rtu_virtual_io.h"

/* 模拟数据源 */
static rt_uint16_t g_hold_100 = 100;
static rt_uint16_t g_hold_101 = 101;
static rt_uint16_t g_bulk_data[50]; /* 1000-1049 */
static rt_uint8_t  g_coils[100];

/* 0x03 */
static rt_uint8_t _read_holding(rt_uint16_t addr, rt_uint16_t count, rt_uint16_t *buf) {
    if (addr + count > GD_RTU_MAX_HOLDING_ADDR) return GD_EX_ILLEGAL_ADDR;
    rt_memset(buf, 0, count * 2);

    rt_uint16_t i;
    for (i = 0; i < count; i++) {
        rt_uint16_t curr = addr + i;
        if (curr == 100) buf[i] = g_hold_100;
        else if (curr == 101) buf[i] = g_hold_101;
        else if (curr >= 1000 && curr < 1050) buf[i] = g_bulk_data[curr - 1000];
    }
    return GD_EX_NONE;
}

/* 0x06/0x10 */
static rt_uint8_t _write_holding(rt_uint16_t addr, rt_uint16_t count, const rt_uint16_t *buf) {
    if (addr + count > GD_RTU_MAX_HOLDING_ADDR) return GD_EX_ILLEGAL_ADDR;

    rt_uint16_t i;
    for (i = 0; i < count; i++) {
        rt_uint16_t curr = addr + i;
        if (curr == 100) g_hold_100 = buf[i];
        else if (curr == 101) g_hold_101 = buf[i];
        else if (curr >= 1000 && curr < 1050) g_bulk_data[curr - 1000] = buf[i];
        else return GD_EX_ILLEGAL_ADDR;
    }
    return GD_EX_NONE;
}

/* 0x04 */
static rt_uint8_t _read_input(rt_uint16_t addr, rt_uint16_t count, rt_uint16_t *buf) {
    if (addr + count > GD_RTU_MAX_INPUT_ADDR) return GD_EX_ILLEGAL_ADDR;
    rt_memset(buf, 0, count*2);
    return GD_EX_NONE;
}

/* 0x01/0x02 */
static rt_uint8_t _read_bits(rt_uint16_t addr, rt_uint16_t count, rt_uint8_t *buf) {
    if (addr + count > GD_RTU_MAX_COIL_ADDR) return GD_EX_ILLEGAL_ADDR;
    rt_memset(buf, 0, (count+7)/8);
    rt_uint16_t i;
    for (i = 0; i < count; i++) {
        rt_uint16_t curr = addr + i;
        if (curr < 100 && g_coils[curr]) buf[i/8] |= (1<<(i%8));
    }
    return GD_EX_NONE;
}

/* 0x05/0x0F */
static rt_uint8_t _write_bits(rt_uint16_t addr, rt_uint16_t count, const rt_uint8_t *buf) {
    if (addr + count > GD_RTU_MAX_COIL_ADDR) return GD_EX_ILLEGAL_ADDR;
    rt_uint16_t i;
    for (i = 0; i < count; i++) {
        rt_uint16_t curr = addr + i;
        if (curr < 100) g_coils[curr] = (buf[i/8] >> (i%8)) & 0x01;
        else return GD_EX_ILLEGAL_ADDR;
    }
    return GD_EX_NONE;
}

const gd_rtu_callbacks_t g_virtual_io_cb = {
    .read_holding  = _read_holding,
    .write_holding = _write_holding,
    .read_input    = _read_input,
    .read_coils    = _read_bits,
    .write_coils   = _write_bits,
    .read_discrete = _read_bits
};
"""),

    # --------------------------------------------------------------------------
    "gd_rtu_slave_example.c": ("Slave Example", r"""
#include "gd_rtu_conf.h"
#include "gd_rtu_core.h"

extern int gd_rtu_init(void);
extern void gd_slave_thread_entry(void *p);

int gd_slave_start(void) {
    gd_rtu_init();
    #if (GD_RTU_STACK_ENABLE == 1)
    rt_thread_t tid = rt_thread_create(GD_RTU_THREAD_NAME, gd_slave_thread_entry, RT_NULL,
                                      GD_RTU_THREAD_STACK, GD_RTU_THREAD_PRIO, 20);
    if (tid) rt_thread_startup(tid);
    #endif
    return 0;
}
MSH_CMD_EXPORT(gd_slave_start, Start Modbus Slave);
"""),

    # --------------------------------------------------------------------------
    "gd_rtu_master_example.c": ("Master Example", r"""
#include "gd_rtu_conf.h"
#include "gd_rtu_core.h"

extern int gd_rtu_init(void);

static void _master_test_thread(void *parameter) {
    gd_rtu_init();

    rt_uint16_t hold_buf[10];
    rt_uint16_t input_buf[10];
    rt_uint8_t  coil_read[2]; 
    rt_uint8_t  disc_read[2];
    rt_uint8_t  coil_write[2] = {0xFF, 0x00};
    rt_uint16_t reg_write[5]  = {11, 22, 33, 44, 55};

    while(1) {
        if (gd_master_is_offline(1)) {
            rt_kprintf("Slave 1 Offline, waiting...\n");
            rt_thread_mdelay(2000);
            continue;
        }

        if (gd_master_read_holding(1, 0, 5, hold_buf) == RT_EOK) {
            // rt_kprintf("Read Hold OK\n");
        } else {
            rt_kprintf("Read Hold Fail\n");
        }

        gd_master_read_input(1, 0, 5, input_buf);
        gd_master_read_coils(1, 0, 10, coil_read);
        gd_master_read_discrete(1, 0, 10, disc_read);
        gd_master_write_single_coil(1, 0, 1);
        gd_master_write_single_reg(1, 100, 1234);
        gd_master_write_multi_coils(1, 0, 10, coil_write);
        gd_master_write_multi_regs(1, 1000, 5, reg_write);

        rt_thread_mdelay(1000);
    }
}

int gd_master_start(void) {
    rt_thread_t tid = rt_thread_create("m_test", _master_test_thread, RT_NULL, 2048, 15, 20);
    if (tid) rt_thread_startup(tid);
    return 0;
}
MSH_CMD_EXPORT(gd_master_start, Start Modbus Master Test);
""")
}

# ==============================================================================
# 2. 生成逻辑
# ==============================================================================

if not os.path.exists(BASE_OUTPUT_DIR):
    os.makedirs(BASE_OUTPUT_DIR)

print(f"开始生成 {len(VARIANTS)} 组协议栈代码...")
current_time = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")

for i, variant in enumerate(VARIANTS):
    variant_dir = os.path.join(BASE_OUTPUT_DIR, f"rtu_group_{variant}")
    if not os.path.exists(variant_dir):
        os.makedirs(variant_dir)

    print(f"正在处理组: {variant.upper()} -> {variant_dir}")
    target_uart = f"uart{i + 1}"

    for filename, (desc, content) in source_templates.items():
        new_filename = filename.replace("gd_rtu_", f"gd_rtu_{variant}_")
        if filename.startswith("gd_slave"):
            new_filename = filename.replace("gd_slave", f"gd_slave_{variant}")
        if filename.startswith("gd_rtu_master"):
            new_filename = filename.replace("gd_rtu_master", f"gd_rtu_{variant}_app_master")
        if filename.startswith("gd_rtu_slave"):
            new_filename = filename.replace("gd_rtu_slave", f"gd_rtu_{variant}_app_slave")

        file_header = f"""/*
 * @Author: {AUTHOR}
 * @Date: {current_time}
 * @LastEditors: {AUTHOR}
 * @LastEditTime: {current_time}
 * @FilePath: {PROJECT_ROOT}\\group_{variant}\\{new_filename}
 * @Description: {desc}
 * Copyright (c) {COPYRIGHT_YEAR} by Bingshan Guardian, All Rights Reserved.
 */
"""
        new_content = content
        new_content = new_content.replace("gd_rtu_", f"gd_rtu_{variant}_")
        new_content = new_content.replace("GD_RTU_", f"GD_RTU_{variant.upper()}_")
        new_content = new_content.replace("GD_MASTER_", f"GD_MASTER_{variant.upper()}_")
        new_content = new_content.replace("GD_FC_", f"GD_FC_{variant.upper()}_")
        new_content = new_content.replace("GD_EX_", f"GD_EX_{variant.upper()}_")
        new_content = new_content.replace("GD_ERR_", f"GD_ERR_{variant.upper()}_")

        replacements = [
            ("gd_slave_thread_entry", f"gd_slave_{variant}_thread_entry"),
            ("gd_master_read_holding", f"gd_master_{variant}_read_holding"),
            ("gd_master_read_input", f"gd_master_{variant}_read_input"),
            ("gd_master_read_coils", f"gd_master_{variant}_read_coils"),
            ("gd_master_read_discrete", f"gd_master_{variant}_read_discrete"),
            ("gd_master_write_single_coil", f"gd_master_{variant}_write_single_coil"),
            ("gd_master_write_single_reg", f"gd_master_{variant}_write_single_reg"),
            ("gd_master_write_multi_coils", f"gd_master_{variant}_write_multi_coils"),
            ("gd_master_write_multi_regs", f"gd_master_{variant}_write_multi_regs"),
            ("gd_master_is_offline", f"gd_master_{variant}_is_offline"),
            ("gd_master_reset_slave", f"gd_master_{variant}_reset_slave"),
            ("gd_rtu_init", f"gd_rtu_{variant}_init"),
            ("gd_rtu_core_process", f"gd_rtu_{variant}_core_process"),
            ("gd_rtu_crc16", f"gd_rtu_{variant}_crc16"),
            ("gd_rtu_strerror", f"gd_rtu_{variant}_strerror"),
            ("g_virtual_io_cb", f"g_virtual_io_{variant}_cb"),
            ("gd_slave_start", f"gd_slave_{variant}_start"),
            ("gd_master_start", f"gd_master_{variant}_start"),
            ("_master_test", f"_master_{variant}_test"),
        ]

        for old, new in replacements:
            new_content = new_content.replace(old, new)

        kernel_objs = ["gs", "gl", "rtus", "m_test"]
        for obj in kernel_objs:
            new_content = new_content.replace(f'"{obj}"', f'"{obj}_{variant}"')

        if filename == "gd_rtu_conf.h":
            new_content = new_content.replace('"uart1"', f'"{target_uart}"')
        new_content = new_content.replace('"GD_RTU"', f'"GD_RTU_{variant.upper()}"')

        file_path = os.path.join(variant_dir, new_filename)
        with open(file_path, "w", encoding="utf-8") as f:
            f.write(file_header + new_content)

print("\n生成完成！请查看 generated_modbus_code 文件夹。")