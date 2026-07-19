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
#ifndef __DUMP_MDMEXT_DEBUG_H__
#define __DUMP_MDMEXT_DEBUG_H__
#include <linux/kernel.h>
#include "bsp_print.h"

/*
 * OTHERS∂®“Â
 */
#define dump_debug(fmt, ...) (bsp_err("<%s> <%d>" fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define dump_warning(fmt, ...) (bsp_err("<%s> <%d>" fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define dump_error(fmt, ...) (bsp_err("<%s> <%d>" fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define dump_fetal(fmt, ...) (bsp_err("<%s> <%d>" fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__))
#define dump_ok(fmt, ...) (bsp_err(fmt, ##__VA_ARGS__))
#ifdef CONFIG_MODEM_FULL_DUMP
#define dump_eng_err(fmt, ...) bsp_err(fmt, ##__VA_ARGS__)
#else
#define dump_eng_err(fmt, ...)
#endif

#define DUMP_MAMP_DEGBU_SIZE (0x4000)

void dump_mdmext_debug_init(void);
void dump_mdmext_debug_record(u32 step, u32 data);

typedef enum {
    DUMP_MDMEXT_DEBUG_ENTER_SYSTEM_ERROR = 0x10,
    DUMP_MDMEXT_DEBUG_CALL_RDR_SYSTEM_ERROR = 0x11,
    DUMP_MDMEXT_DEBUG_SAVE_BASEINFO = 0x12,
    DUMP_MDMEXT_DEBUG_SAVE_USERDATA = 0x13,
    DUMP_MDMEXT_DEBUG_PCIE_LOCK_FAIL = 0x14,
    DUMP_MDMEXT_DEBUG_ENTER_EXC_TASK = 0x15,
    DUMP_MDMEXT_DEBUG_SEND_PCIE_MSG = 0x16,
    DUMP_MDMEXT_DEBUG_SEND_PCIE_MSG_FAIL = 0x17,
    DUMP_MDMEXT_DEBUG_B_RECV_PCIE_MSG_FAIL = 0x18,
    DUMP_MDMEXT_DEBUG_B_RECV_PCIE_MSG_SUCC = 0x19,
    DUMP_MDMEXT_DEBUG_B_RECV_PCIE_MSG_TIMEOUT = 0x1a,
    DUMP_MDMEXT_DEBUG_NOTIFY_B_BY_GPIO = 0x1b,
    DUMP_MDMEXT_DEBUG_RDR_CALLBACK = 0x1c,
    DUMP_MDMEXT_DEBUG_RDR_CALLBACK_DONE = 0x1d,
    DUMP_MDMEXT_DEBUG_SAVE_RDR_INFO = 0x1e,
    DUMP_MDMEXT_DEBUG_HOOK_CALL = 0x1d,
    DUMP_MDMEXT_DEBUG_BACKUP_DATA2MNTN = 0x1f,
    DUMP_MDMEXT_DEBUG_BACKUP_ERNEL_LOG = 0x20,
    DUMP_MDMEXT_DEBUG_BACKUP_MNTN2_DMA_RC = 0x21,
    DUMP_MDMEXT_DEBUG_STOP_CP_WAIT = 0x22,
    DUMP_MDMEXT_DEBUG_CHECK_RESET_FREQ = 0x23,
    DUMP_MDMEXT_DEBUG_POWER_MODEM_OFF = 0x24,
    DUMP_MDMEXT_DEBUG_SAVE_PSTORE = 0x25,
    DUMP_MDMEXT_DEBUG_GET_MSG_TYPE = 0x26,
    DUMP_MDMEXT_DEBUG_READ_MSG_TYPE = 0x27,
    DUMP_MDMEXT_DEBUG_ENTER_PCIE_ISR = 0x28,
    DUMP_MDMEXT_DEBUG_PCIE_CALLBACK = 0x29,
    DUMP_MDMEXT_DEBUG_PCIE_OUT_SERVIECE = 0x2a,
    DUMP_MDMEXT_DEBUG_TRIGER_PRESS = 0x2b,
    DUMP_MDMEXT_DEBUG_START_PRESS = 0x2c,
    DUMP_MDMEXT_DEBUG_SAVE_KO_DUMP = 0x2d,
    DUMP_MDMEXT_DEBUG_CHECK_PATH = 0x2e,
    DUMP_MDMEXT_DEBUG_KERNEL_SAVE_LOG_END = 0x2f,
    DUMP_MDMEXT_DEBUG_GER_DMA_RC_ADDR = 0x30,
    DUMP_MDMEXT_DEBUG_PMU_PROCESS = 0x31,
    DUMP_MDMEXT_DEBUG_FASTBOOT_AGENT_SEND_MSG = 0x32,
    DUMP_MDMEXT_DEBUG_FASTBOOT_AGENT_CHECK_PATH = 0x33,
    DUMP_MDMEXT_DEBUG_FASTBOOT_AGENT_NOTIFY_PATH_OK = 0x34,
    DUMP_MDMEXT_DEBUG_FASTBOOT_AGENT_TASK = 0x35,
    DUMP_MDMEXT_DEBUG_FASTBOOT_TRIGER_AGENT_TASK = 0x36,
    DUMP_MDMEXT_DEBUG_FASTBOOT_GET_DMA_RC = 0x37,
    DUMP_MDMEXT_DEBUG_FASTBOOT_PCIE_ISR = 0x38,
    DUMP_MDMEXT_DEBUG_FASTBOOT_AGENT_EXC = 0x39,
    DUMP_MDMEXT_DEBUG_FASTBOOT_GET_REBOOT_REASON = 0x3a,
    DUMP_MDMEXT_DEBUG_FASTBOOT_GET_RDR_PATH = 0x3b,

} dump_mdmext_debug_step_e;


#endif
