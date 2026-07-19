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
#ifndef __DUMP_MDMAP_CORE_H__
#define __DUMP_MDMAP_CORE_H__
#include <product_config.h>
#include "osl_types.h"
#include "osl_sem.h"
#include "../../adrv/adrv.h"

#define DUMP_STATUS_FILE "dump_status.txt"
#define DUMP_LOG_PATH "/data/hisi_logs/"

/* rdr为CP分配的ID范围为0x82000000~0x82ffffff，定义在rdr_pub.h中 */
#define RDR_MODEM_AP_MOD_ID 0x82000000                  /* AP异常，保存log，整机复位，phone和mbb都有 */
#define RDR_MODEM_CP_MOD_ID 0x82000001                  /* CP异常，保存log，phone和mbb都有 */
#define RDR_MODEM_CP_WDT_MOD_ID 0x82000003              /* CP看门狗异常，保存log，phone和mbb都有 */
#define RDR_MODEM_CP_RESET_SIM_SWITCH_MOD_ID 0x82000005 /* 切卡引起的CP单独复位，不保存log，phone独有 */
#define RDR_MODEM_CP_RESET_FAIL_MOD_ID 0x82000006       /* CP单独复位失败，保存log，phone独有 */
#define RDR_MODEM_CP_RESET_RILD_MOD_ID 0x82000007       /* RILD引起的CP单独复位，保存log，phone独有 */
#define RDR_MODEM_CP_RESET_3RD_MOD_ID 0x82000008        /* 3rd modem引起的CP单独复位，保存log，phone独有 */
#define RDR_MODEM_CP_RESET_REBOOT_REQ_MOD_ID 0x82000009 /* CP单独复位为桩时，整机复位，保存log，phone独有 */
#define RDR_MODEM_CP_RESET_USER_RESET_MOD_ID 0x82000010 /* CP单独复位,用户发起，不保存log,PHONE 独有 */
#define RDR_MODEM_CP_RESET_DLOCK_MOD_ID 0x82000011      /* modem总线挂死 */
#define RDR_MODEM_CP_NOC_MOD_ID 0x82000012              /* modem内部触发noc */
#define RDR_MODEM_AP_NOC_MOD_ID 0x82000013              /* modem访问AP触发noc */
#define RDR_MODEM_CP_RESET_FREQUENTLY_MOD_ID 0x82000014 /* c 核频繁单独复位，整机重启 */

#define RDR_MODEM_NOC_MOD_ID 0x82000030  /* NOC异常, 保存log，phone独有, */
                                         /* 如果要修改者定义一定要知会AP侧同步修改，否则会导致NOC异常log存储不下来 */
#define RDR_MODEM_DMSS_MOD_ID 0x82000031 /* DMSS异常, 保存log，phone独有, */
                                         /* 如果要修改者定义一定要知会AP侧同步修改，否则会导致DMSS异常log存储不下来 */

#define RDR_MODEM_CP_DRV_MOD_ID 0x82000041
#define RDR_MODEM_CP_OSA_MOD_ID 0x82000042
#define RDR_MODEM_CP_OAM_MOD_ID 0x82000043
#define RDR_MODEM_CP_GUL2_MOD_ID 0x82000044
#define RDR_MODEM_CP_CTTF_MOD_ID 0x82000045
#define RDR_MODEM_CP_GUWAS_MOD_ID 0x82000046
#define RDR_MODEM_CP_CAS_MOD_ID 0x82000047
#define RDR_MODEM_CP_CPROC_MOD_ID 0x82000048
#define RDR_MODEM_CP_GUGAS_MOD_ID 0x82000049
#define RDR_MODEM_CP_GUCNAS_MOD_ID 0x8200004a
#define RDR_MODEM_CP_GUDSP_MOD_ID 0x8200004b
#define RDR_MODEM_CP_LPS_MOD_ID 0x8200004c
#define RDR_MODEM_CP_LMSP_MOD_ID 0x8200004d
#define RDR_MODEM_CP_TLDSP_MOD_ID 0x8200004e
#define RDR_MODEM_CP_CPHY_MOD_ID 0x8200004f
#define RDR_MODEM_CP_IMS_MOD_ID 0x82000050
#define RDR_MODEM_AP_DRV_MOD_ID 0x82000051 /* modem ap异常 */

#define RDR_MODEM_KERNEL_EXC_MOD_ID 0x82000052 /* modem kernel异常 */
#define RDR_MODEM_KERNEL_PMU_MOD_ID \
    0x82000053 /* MODEM PMU异常，由modem fastboot发起，kernel阶段接收到pmu中断不能调用rdr_system_error \ */
#define RDR_MODEM_KERNEL_PANIC_MOD_ID 0x82000054 /* pcie 通路断开，处理gpio中断上报的异常，dump流程无法正常处理，dump保存操作在 fastboot阶段完成 */
#define RDR_MODEM_FASTBOOT_EXC_MOD_ID 0x82000055  /* 只进行callback，无reset操作 */
#define RDR_MODEM_NR_MOD_ID 0x82000056            /* modem nr异常 */
#define RDR_MODEM_LPM3_MOD_ID 0x82000057          /* modem lpm3 异常 */
#define RDR_MODEM_TEEOS_MOD_ID 0x82000058         /* modem teeos 异常 */
#define RDR_MODEM_PCIE_LOWPOWER_MOD_ID 0x82000054 /* pcie 当前低功耗状态 */
#define RDR_MODEM_CP_EASYRF_MOD_ID 0x82000060
#define RDR_MODEM_EXT_MODEM_RESET_RETRY_MOD_ID 0x82000061


#define RDR_MODEM_DRV_BUTT_MOD_ID 0x82ffffff
#define RDR_PHONE_MDMAP_PANIC_MOD_ID 0x80000030 /* modemap 代码panic后，kirin传入的modid */

#define RDR_DUMP_FILE_PATH_LEN 128
#define RDR_DUMP_FILE_CP_PATH "cp_log/"
#define RDR_MODEM_CP_RESET_TIMEOUT (30000)

#define WAIT_EXCEPTION_HANDLE_TIME (45 * 1000 * 1000UL) /* 保存log和单独复位一共的时间目前设定为45s */

#define NRCCPU_EXCEPTION ("NRCCPU EXCEPTION")
#define NRL2HAC_EXCEPTION ("NRL2HAC EXCEPTION")

#define DUMP_MDMEXT_RESET_TIME_COUNT (30)
#define DUMP_MDMEXT_RESET_TIME_SLICE (60 * 0x8000) /* log保存和复位的时间假定为60s */

#define DUMP_MDMEXT_RESET_FAIL_COUNT (10)
#define DUMP_MDMEXT_RESET_SUCCESS (0)
#define DUMP_MDMEXT_RESET_FAIL (1)

#define DUMP_INIT_FLAG_CONFIG (0x5B5B0000)
#define DUMP_INIT_FLAG_BASEINFO (0x5B5B0001)
#define DUMP_INIT_FLAG_SAVETASK (0x5B5B0002)
#define DUMP_INIT_FLAG_RDR_REG (0x5B5B0003)
#define DUMP_INIT_FLAG_MDMAP (0x5B5B0004)
#define DUMP_INIT_FLAG_MDMCP (0x5B5B0005)
#define DUMP_INIT_FLAG_APR (0x5B5B0005)
#define DUMP_INIT_FLAG_DONE (0x5B5B0006)
#define DUMP_NOWAIT_MODEM_RESET_DONE (0x5B5B0007)

#define DUMP_MDMEXT_WAIT_DONE(a, b, time) do { \
    while ((a) && (b)) {              \
        msleep(20);                   \
        if ((time--) <= 0) {          \
            break;                    \
        }                             \
    }                                 \
} while (0);

typedef struct {
    bool initFlag;
    atomic_t volatile excFlag;
    atomic_t volatile dump_callback; /* 当前callback状态 true:callback 处理过程中 */
    atomic_t volatile dump_reset;    /* 当前reset状态 */

    u32 rdr_modid;
    u32 arg1;
    u32 arg2;

    u32 wait_reset_done;
    u32 modem_reset_timeout;
    bool continue_wait_reset;
    osl_sem_id task_sem;
    struct task_struct *task_id;

    osl_sem_id save_task_sem;
    struct task_struct *save_task_id;
    u32 modid;
    u64 coreid;
    char log_path[RDR_DUMP_FILE_PATH_LEN];
    pfn_cb_dump_done dump_done;

    atomic_t volatile reset_filter;
    u32 reset_filter_modid;
} dump_mdmext_core_ctrl_info_s;

typedef struct {
    u32 reset_time[DUMP_MDMEXT_RESET_TIME_COUNT];
    u32 count;
} dump_mdmext_reset_ctrl_s;

#define DUMP_MDMEXT_USER_DATA_SIZE (0x1000)
void dump_mdmext_callback_done(void);
void dump_mdmext_save_finished(void);
void dump_mdmext_set_excflag(bool flag);
void dump_mdmext_stop_cp_reset_wait(void);
dump_mdmext_core_ctrl_info_s *dump_get_rdr_info(void);
int dump_mdmext_get_log_path(char *path, u32 path_buff_len);

#endif
