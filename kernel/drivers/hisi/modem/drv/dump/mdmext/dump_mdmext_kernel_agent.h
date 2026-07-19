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

#ifndef __MDMEXT_KERNEL_AGENT_H__
#define __MDMEXT_KERNEL_AGENT_H__

#include <product_config.h>
#include <osl_types.h>
#include <osl_sem.h>
#include <linux/sched.h>
#include <linux/time.h>
#include "../../adrv/adrv.h"

#include "dump_mdmext_comm.h"
#include "dump_mdmext_core.h"

/* modem cp异常的rdr id */
#define RDR_MODEM_CP_DRV_MOD_ID_START 0x00000000
#define RDR_MODEM_CP_DRV_MOD_ID_END 0x0fffffff
#define RDR_MODEM_CP_OSA_MOD_ID_START 0x10000000
#define RDR_MODEM_CP_OSA_MOD_ID_END 0x1fffffff
#define RDR_MODEM_CP_OAM_MOD_ID_START 0x20000000
#define RDR_MODEM_CP_OAM_MOD_ID_END 0x2fffffff
#define RDR_MODEM_CP_GUL2_MOD_ID_START 0x30000000
#define RDR_MODEM_CP_GUL2_MOD_ID_END 0x3effffff
#define RDR_MODEM_CP_CTTF_MOD_ID_START 0x3f000000
#define RDR_MODEM_CP_CTTF_MOD_ID_END 0x3fffffff
#define RDR_MODEM_CP_GUWAS_MOD_ID_START 0x40000000
#define RDR_MODEM_CP_GUWAS_MOD_ID_END 0x4dffffff
#define RDR_MODEM_CP_CAS_MOD_ID_START 0x4e000000
#define RDR_MODEM_CP_CAS_MOD_ID_END 0x4effffff
#define RDR_MODEM_CP_CPROC_MOD_ID_START 0x4f000000
#define RDR_MODEM_CP_CPROC_MOD_ID_END 0x4fffffff
#define RDR_MODEM_CP_GUGAS_MOD_ID_START 0x50000000
#define RDR_MODEM_CP_GUGAS_MOD_ID_END 0x5fffffff
#define RDR_MODEM_CP_GUCNAS_MOD_ID_START 0x60000000
#define RDR_MODEM_CP_GUCNAS_MOD_ID_END 0x6fffffff
#define RDR_MODEM_CP_GUDSP_MOD_ID_START 0x70000000
#define RDR_MODEM_CP_GUDSP_MOD_ID_END 0x75ffffff
#define RDR_MODEM_CP_EASYRF_MOD_ID_START 0x76000000
#define RDR_MODEM_CP_EASYRF_MOD_ID_END 0x7fffffff

#define RDR_MODEM_KERNEL_MOD_ID_START 0x80000000
#define RDR_MODEM_KERNEL_MOD_ID_END 0x81FFFFFF

#define RDR_MODEM_CP_MOD_ID_START 0x82000000
#define RDR_MODEM_CP_MOD_ID_END 0x82FFFFFF

#define RDR_MODEM_TEEOS_MOD_ID_START 0x83000000
#define RDR_MODEM_TEEOS_MOD_ID_END 0x83FFFFFF
#define RDR_MODEM_LPM3_MOD_ID_START 0x85000000
#define RDR_MODEM_LPM3_MOD_ID_END 0x85FFFFFF

#define RDR_MODEM_CP_LPS_MOD_ID_START 0xa0000000
#define RDR_MODEM_CP_LPS_MOD_ID_END 0xafffffff
#define RDR_MODEM_NR_MOD_ID_START 0xb0000000
#define RDR_MODEM_NR_MOD_ID_END 0xbfffffff
#define RDR_MODEM_CP_TLDSP_MOD_ID_START 0xc0000000
#define RDR_MODEM_CP_TLDSP_MOD_ID_END 0xcfffffff
#define RDR_MODEM_CP_CPHY_MOD_ID_START 0xd0000000
#define RDR_MODEM_CP_CPHY_MOD_ID_END 0xdfffffff
#define RDR_MODEM_CP_IMS_MOD_ID_START 0xe0000000
#define RDR_MODEM_CP_IMS_MOD_ID_END 0xefffffff

struct dump_mdmext_kernel_agent_ctrl_info_s {
    bool initState;
    bool modemExcState;
    struct list_head msgList;
    spinlock_t listSpinlock;

    osl_sem_id task_sem;
    struct task_struct *task_id;

    u32 gpio_ap2modem;
    u32 gpio_modem2ap;

    bool log_compress;
    bool log_linkup;

    struct dump_mdmext_file_save_info_s datainfo;
    char log_path[RDR_DUMP_FILE_PATH_LEN];
};

#define DUMP_MDMEXT_EXC_TYPE(x) \
    {                           \
        x, #x                   \
    }
#define DUMP_MDMEXT_EXC_NAME_LEN (48)
struct dump_mdmext_kernel_agent_exc_table_info_s {
    u64 e_notify_core_mask;
    u32 e_exce_type;
    u32 src_modid_start;
    u32 src_modid_end;
    struct dump_mdmext_exc_desc_s {
        u32 exc_modid;
        char exc_name[DUMP_MDMEXT_EXC_NAME_LEN];
    } exc_info;
};

struct dump_mdmext_kernel_agent_exc_info_s {
    u32 modid;
    u32 arg1;
    u32 arg2;
    u32 slice;
};

int dump_mdmext_kernel_agent_init(void);
void dump_mdmext_kernel_clear_excflag(void);

/* 正常复位或者异常复位通知B侧接口，该接口只能任务上下文使用 */
int dump_mdmext_notify_modem(u32 msgtype);
int dump_mdmext_notify_modem_through_gpio(void);
bool dump_mdmext_kernel_get_link_flag(void);

#endif
