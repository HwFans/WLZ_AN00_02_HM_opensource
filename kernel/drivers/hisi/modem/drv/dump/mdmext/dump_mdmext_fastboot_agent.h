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

#ifndef __MDMEXT_FASTBOOT_AGENT_H__
#define __MDMEXT_FASTBOOT_AGENT_H__

#include <product_config.h>
#include <osl_types.h>
#include <osl_sem.h>
#include <linux/sched.h>
#include <linux/time.h>
#include "../../adrv/adrv.h"

#include "dump_mdmext_core.h"
#include "dump_mdmext_area.h"
#include "dump_mdmext_comm.h"
#include "dump_mdmext_debug.h"

struct dump_mdmext_fastboot_agent_ctrl_info_s {
    bool initState;
    u32 pcieState;
    struct list_head msgList;
    spinlock_t listSpinlock;

    osl_sem_id task_sem;
    struct task_struct *task_id;

    bool log_compress;
    bool log_linkup;

    u32 resetFlag;

    struct dump_mdmext_file_save_info_s datainfo;
    char log_path[RDR_DUMP_FILE_PATH_LEN];
};

#define DUMP_MDMEXT_EXC_MAGIC (0x12345678)
#define DUMP_MDMEXT_EXC_STATE (0x98765432)
#define DUMP_MDMEXT_PMU_RESET (0xabcd1234)
struct dump_mdmext_exc_info_s {
    u32 maigc;     /* 0x12345678 */
    u32 resetFlag; /* DUMP_MDMEXT_EXC_STATE exc happened,
                 DUMP_MDMEXT_PMU_RESET PMU reset */
};

#define DUMP_MDMEXT_PCIE_FAST_MSG_MAX_DATA_LEN 128
struct dump_mdmext_pcie_fastboot_msg_s {
    struct dump_mdmext_pcie_msg_s msginfo;
    u8 data[DUMP_MDMEXT_PCIE_FAST_MSG_MAX_DATA_LEN];
};

void dump_mdmext_fastboot_agent_set_reset_flag(u32 flag);
void dump_mdmext_fastboot_agent_set_pcie_flag(u32 flag);
int dump_mdmext_fastboot_agent_init(void);

#endif
