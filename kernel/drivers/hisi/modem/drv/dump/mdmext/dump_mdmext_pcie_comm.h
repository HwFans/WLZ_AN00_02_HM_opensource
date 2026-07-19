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

#ifndef __DUMP_MDMEXT_PCIE_COMM_H__
#define __DUMP_MDMEXT_PCIE_COMM_H__

#include <product_config.h>
#include <osl_types.h>
#include <linux/sched.h>
#include <linux/time.h>
#include "../../adrv/adrv.h"
#include "dump_mdmext_area.h"

#define DUMP_MDMEXT_PCIE_MSG_MAGIC (0x5678abcd)
#define DUMP_MDMEXT_PCIE_MSG_NOTDILL_MAGIC (0xcdef1234)
#define DUMP_MDMEXT_PCIE_MSG_RC_TO_EP (0xa5)
#define DUMP_MDMEXT_PCIE_MSG_EP_TO_RC (0x5a)
#define DUMP_MDMEXT_PCIE_OUT_OF_SERVICE (0x64616564) /* dead */

enum {
    /* mbb->phone request */
    ENUN_DUMP_MDMEXT_PCIE_MODEM_EXC = 0x5a5a0000,
    ENUM_DUMP_MDMEXT_PCIE_GET_DMA_ADDR,        /* 获取目的端搬移地址 */
    ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_ONCE,     /* 单个只需要传输一次的文件 */
    ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_END,      /* 文件写入结束 */
    ENUM_DUMP_MDMEXT_PCIE_PHONE_EXC_STATE_REQ, /* fastboot阶段查询是否被phone侧异常复位 */
    ENUM_DUMP_MDMEXT_FILE_PATH_READY_REQ,      /* 查询目录是否ready REQ */
    ENUM_DUMP_MDMEXT_NORMAL_RESET_DONE_REQ,    /* 正常复位处理完成标识 */
    ENUM_DUMP_MDMEXT_PCIE_COMM_UART_REQ,       /* uart 通信功能是否开启的查询标识 */


    /* phone->mbb cnf */
    ENUM_DUMP_MDMEXT_PCIE_DMA_DST_ADDR_INFO = 0xa5a50000, /* PCIE传输目的端地址信息 */
    ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_DONE,                /* 单个块写入完成 */
    ENUM_DUMP_MDMEXT_PCIE_PHONE_EXC_STATE_CNF,            /* fastboot 阶段查询phone侧异常CNF */
    ENUM_DUMP_MDMEXT_PCIE_FILE_PATH_READY_CNF,            /* 查询目录是否ready CNF */
    ENUM_DUMP_MDMEXT_PCIE_EXC_PROC_CNF,                   /* fastboot阶段 异常处理消息回复 */
    ENUM_DUMP_MDMEXT_PCIE_COMM_UART_CNF,                  /* uart 通信功能是否开启的回复 */


    /* phone->mbb request */
    ENUM_DUMP_MDMEXT_PCIE_PHONE_EXC = 0x5aa50000, /* phone 侧主动异常中断通知 */
    ENUM_DUMP_MDMEXT_PCIE_PHONE_NORMAL_RESET,     /* phone 侧主动复位 */
};

#define DUMP_MDMEXT_PCIE_MSG_MAX_LENGTH                                                              \
    (DUMP_MDMEXT_BASEINFO_SIZE - sizeof(struct dump_mdmext_top_head_s) -                             \
     sizeof(struct dump_mdmext_area_s) * MNTN_SUB_SYS_MAX - sizeof(struct dump_mdmext_base_info_s) - \
     sizeof(struct dump_mdmext_pcie_msg_s))

#define DUMP_MDMEXT_PCIE_MSG_TYPE(x) \
    {                                \
        x, #x                        \
    }
struct dump_mdmext_pcie_msg_type_s {
    u32 exc_type;
    char name[64];
};

/* ****************msg type struct start*************** */
#define DUMP_MDMEXT_RC_DMA_MAGIC1 0x5a5a5a5a
#define DUMP_MDMEXT_RC_DMA_MAGIC2 0xa5a5a5a5
struct dump_mdmext_pcie_rc_dma_addr_info_s {
    u32 magic1[2];
    u64 dma_addr;
    u32 dma_length;
    u32 reserved;
    u32 magic2[2];
};

/* ****************msg type struct end***************** */

#define DUMP_MDMEXT_PCIE_VOTE_TIMEOUT_BUTT (5000)
struct dump_mdmext_pcie_ctrl_info_s {
    bool initState;
    atomic_t volatile pcieState;
    u32 pcieServiceState;
    u32 timeout;
    u64 phy_dst_addr;
    u32 phy_dst_length;
};
extern struct dump_mdmext_pcie_ctrl_info_s g_dump_mdmext_pcie_comm_ctrl;
#define DUMP_MDMEXT_PCIE_VOTE_TIME                                                                                    \
    (g_dump_mdmext_pcie_comm_ctrl.timeout > DUMP_MDMEXT_PCIE_VOTE_TIMEOUT_BUTT ? g_dump_mdmext_pcie_comm_ctrl.timeout \
                                                                                : DUMP_MDMEXT_PCIE_VOTE_TIMEOUT_BUTT)

typedef void (*msg_proc)(void *param);
struct dump_mdmext_msg_info_s {
    u32 msgtype;
    msg_proc func;
    u32 count;
    bool isNeedCnf;
};

int dump_mdmext_send_pcie_msg(u32 msgtype, u32 length, const void *data, bool notify_rc);
int dump_mdmext_read_pcie_msg(u32 msgtype, u32 *length, void *data);
int dump_mdmext_pcie_get_dma_rc_addr(u64 *addr, u32 *length);
void dump_mdmext_msg_register(u32 msgid, msg_proc func, bool cnf);
int dump_mdmext_pcie_comm_init(void);
char *dump_mdmext_pcie_msg_type(u32 msg_type);

#endif
