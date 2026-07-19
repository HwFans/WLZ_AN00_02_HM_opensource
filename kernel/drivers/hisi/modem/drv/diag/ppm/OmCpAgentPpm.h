/*
 * Copyright (C) Huawei Technologies Co., Ltd. 2012-2015. All rights reserved.
 * foss@huawei.com
 *
 * If distributed as part of the Linux kernel, the following license terms
 * apply:
 *
 * * This program is free software; you can redistribute it and/or modify
 * * it under the terms of the GNU General Public License version 2 and
 * * only version 2 as published by the Free Software Foundation.
 * *
 * * This program is distributed in the hope that it will be useful,
 * * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * * GNU General Public License for more details.
 * *
 * * You should have received a copy of the GNU General Public License
 * * along with this program; if not, write to the Free Software
 * * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307, USA
 *
 * Otherwise, the following license terms apply:
 *
 * * Redistribution and use in source and binary forms, with or without
 * * modification, are permitted provided that the following conditions
 * * are met:
 * * 1) Redistributions of source code must retain the above copyright
 * *    notice, this list of conditions and the following disclaimer.
 * * 2) Redistributions in binary form must reproduce the above copyright
 * *    notice, this list of conditions and the following disclaimer in the
 * *    documentation and/or other materials provided with the distribution.
 * * 3) Neither the name of Huawei nor the names of its contributors may
 * *    be used to endorse or promote products derived from this software
 * *    without specific prior written permission.
 *
 * * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 */

#ifndef __OM_CP_AGENT_PPM_H__
#define __OM_CP_AGENT_PPM_H__

#include <mdrv.h>
#include <mdrv_pcdev.h>
#include <mdrv_diag_system.h>
#include <osl_types.h>
#include <osl_sem.h>
#include <bsp_reset.h>
#include <ring_buffer.h>
#include "OmCommonPpm.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif
#pragma pack(push)
#pragma pack(4)

/*
 * 2 宏定义
 */
#define CP_AGENT_PCDEV_CFG_BUFF_SIZE (8 * 1024)
#define CP_AGENT_PCDEV_IND_BUFF_SIZE (1024 * 1024)
#define CP_AGENT_RCV_BUFFER_SIZE (36 * 1024) /* 数据接收buffer大小 */
#define CP_AGENT_RCV_PKT_SIZE (36 * 1024)      /* 数据接收PKT大小 */
#define PPM_CP_AGENT_DUMP_PACKET_NUM (100)
#define CP_AGENT_MODEM_RESET_MSG_LEN (41)

/*
 * 3 枚举定义
 */
/* UDI设备句柄 */
typedef enum {
    CP_AGENT_IND_PORT_HANDLE = 0,
    CP_AGENT_CFG_PORT_HANDLE = 1,
    CP_AGENT_HANDLE_BUTT
}cp_agent_port_handle_e;


/*
 * 4 结构体定义
 */
typedef struct {
    u32 open_num;
    u32 open_slice;
    u32 open_ok_num;
    u32 open_ok_slice;
    u32 open_ok_end_num;
    u32 open_ok_end_slice;

    u32 out_num;
    u32 out_slice;

    u32 cp_suspend_num;
    u32 cp_suspend_slice;
    u32 cp_ready_num;
    u32 cp_ready_slice;
    u32 cp_state_err_num;
    u32 cp_state_err_slice;

    u32 suspend_req_num;
    u32 suspend_req_slice;

	u32 send_start_slice;
	u32 send_end_slice;
    u32 send_err_num;       /* CPM_Send返回CPM_SEND_ERR */
    u32 send_err_len;       /* CPM_Send返回CPM_SEND_ERR */
    u32 ppm_discard_num;     /* CPM_Send发送函数为空 */
    u32 ppm_discard_len;     /* CPM_Send发送函数为空 */
    u32 ppm_get_virt_err;     /* CPM_Send获取虚拟地址异常 */
    u32 ppm_get_virt_send_len; /* CPM_Send获取虚拟地址异常 */

    u32 rcv_data_num;            /* 接收到CP数据的次数 */
    u32 rcv_data_len;            /* 接收到的CP的数据长度 */
    u32 get_buff_err_num; /* 获取读buff失败的次数统计 */
    u32 send_data_num;               /* 从DIAG口送出去的数据次数 */
    u32 send_real_len;           /* 从DIAG口送出去的数据数据长度统计 */
    u32 rls_buff_num;            /* rls buff 次数统计 */
    u32 rls_buff_len;             /* rls buff长度统计 */
    u32 read_buff_free_err_num;      /* 释放rd buff失败的次数统计 */
    u32 read_buff_free_err_len;      /* 释放rd buff失败的长度统计 */
    u32 read_done_err_num;
    u32 read_done_err_len;

    u32 rcv_tool_num;      /* 收到工具的数据次数 */
    u32 rcv_tool_len;      /* 收到的工具的数据的长度 */
    u32 write_async_ok_num;  /* 发送给CP成功的次数 */
    u32 write_async_ok_len;  /* 发送给CP成功的长度 */
    u32 write_async_err_num; /* 发送给CP失败的次数 */
    u32 write_async_err_len; /* 发送给CP失败的长度 */
} ppm_cp_agent_pcdev_mntn_s;

typedef struct {
    u32 buff_full_num; /* buff空间不足次数统计 */
    u32 buff_full_len; /* buff空间不足长度统计 */

    u32 ringbuff_put_err_num; /* putbuff出错统计 */
    u32 ringbuff_put_err_len; /* putbuff出错统计 */
}ppm_cp_agent_tools_data_mntn_s;

typedef struct {
    u32 slice;
    u32 pkt_len;
    u32 total_pkt;
    u32 total_len;
}ppm_cp_agent_dump_s;

typedef struct CP_AGETN_CTRL_S {
    u32 cp_state;
    unsigned int conn_state; /* 连接状态 */
    u32 cfg_write_len;                 /* 配置数据写入数据长度 */
    osl_sem_id cfg_sync_sem;           /* 配置数据同步写入信号量 */
    void *p_handle[CP_AGENT_HANDLE_BUTT];

    osl_sem_id sem_id;
    om_ring_id ring_buf;
    spinlock_t buf_lock; /* 自旋锁，用来作OM数据接收的临界资源保护 */
    char *send_buf;

    char *reset_buff;

    ppm_cp_agent_pcdev_mntn_s cp_agent_debug_info[CP_AGENT_HANDLE_BUTT];
    ppm_cp_agent_tools_data_mntn_s cp_agent_tool_debug_info;

    ppm_cp_agent_dump_s *dump_area;
}ppm_cp_agent_ctrl_s;

/*
 * 4 函数声明
 */
void ppm_pcdev_cfg_ap_read_cb(void);
void ppm_pcdev_ind_ap_read_cb(void);
u32  ppm_pcdev_read_port_data(unsigned int enHandle);
void ppm_pcdev_rls_cfg_read_buff(ppm_buff_info_s *buff);
void ppm_pcdev_rls_ind_read_buff(ppm_buff_info_s *buff);
u32  ppm_pcdev_rls_read_buff(void *pUdiHandle, ppm_buff_info_s *buff);
void ppm_pcdev_cfg_enum_done_cb(void);
void ppm_pcdev_ind_enum_done_cb(void);
void ppm_pcdev_cfg_ap_write_cb(char *virt_addr, char *phy_addr, s32 size);
u32  ppm_pcdev_cfg_ap_send(unsigned char *virt_addr, u32 size);
u32  ppm_pcdev_port_init(void);
void ppm_pcdev_ind_suspend(void);
void ppm_pcdev_cfg_suspend(void);
void ppm_pcdev_cfg_status_cb(void *context);
void ppm_pcdev_ind_disable_cb(void);
int  ppm_pcdev_rcv_task(void *para);
u32  ppm_pcdev_rcv_tool_data(u8 *data, u32 len);
void ppm_pcdev_cfg_info_show(void);
u32  ppm_pcdev_send_icc_msg(u32 msg_id, u32 len, void *context);
void ppm_pcdev_conn_state(void *context);
int  ppm_cp_agent_send_reset_data(void);
int  ppm_cp_agent_modem_reset_cb(drv_reset_cb_moment_e param, int user_data);
void ppm_cp_agent_dump_record(u32 length);

/*
 * 5 全局变量声明
 */

/*
 * 6 OTHERS定义
 */

#pragma pack(pop)

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif /* end of OmCommonPpm.h */
