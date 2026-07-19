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

#ifndef __DUMP_MDMEXT_UART_ESCAPE_H_
#define __DUMP_MDMEXT_UART_ESCAPE_H_
#include "osl_types.h"
#include "osl_spinlock.h"
#include "dump_mdmext_uart_comm.h"

typedef enum {
    UART_DUMP_RECV_IRQ_REQ = 0xAA,
    UART_DUMP_WAIT_SHAKE_HAND,
    UART_DUMP_RESPONSE_SHAKE_HAND,
    UART_DUMP_WAIT_CHECK_PATHREADY,
    UART_DUMP_RESPONSE_CHECK_PATHREADY,
    UART_DUMP_WAIT_FILE_HEAD,
    UART_DUMP_WAIT_FILE_BODY,
    UART_DUMP_WAIT_FILE_END,
    UART_DUMP_WAIT_ALL_FILE_END,
    UART_DUMP_ALL_FILE_SVAE_DONE,
} uart_dump_state_e;

typedef int (*dump_uart_msg_proc)(u32 package_no, void *msg_content, u32 msg_len);

struct dump_mdmext_uart_msg_proc_s {
    u32 msg_type;
    dump_uart_msg_proc msg_proc;
};
struct dump_mdmext_uart_file_ctrl {
    char dir_path[RDR_DUMP_FILE_PATH_LEN];
    char file_name[RDR_DUMP_FILE_PATH_LEN];
    u32 package_no;
    u32 file_length;
    u32 total_pack;
};

struct dump_mdmext_uart_file_info {
    char file_name[40];
    u32 file_length;
    u32 total_pack;
};

struct dump_mdmext_uart_file_cache {
    u8 modem_dump[UART_RECV_BUF_MAX_SIZE];
    volatile u32 write_ptr;
};
struct dump_mdmext_uart_escape_s {
    u32 dump_state;
    struct semaphore escape_task_sem;  // 等待对方应答信号量
    struct dump_mdmext_uart_file_ctrl file_ctrl;
    struct uart_package_tlv_s msg_pack;
    struct dump_mdmext_uart_file_cache file_cache;
};
#if (defined(CONFIG_EXTRA_OM_UART) && defined(CONFIG_MODEM_MINI_DUMP))
int dump_mdmext_uart_shake_hand_msg_proc(u32 pack_no, void *msg, u32 msg_len);
int dump_mdmext_uart_check_path_msg_proc(u32 pack_no, void *msg, u32 msg_len);
int dump_mdmext_uart_file_done_msg_proc(u32 pack_no, void *msg, u32 msg_len);
int dump_mdmext_uart_fileinfo_msg_proc(u32 pack_no, void *msg, u32 msg_len);
int dump_mdmext_uart_write_msg_proc(u32 pack_no, void *msg, u32 msg_len);
int dump_mdmext_uart_init(void);
int dump_mdmext_uart_all_file_done_msg_proc(u32 msg_no, void *msg, u32 msg_len);
int dump_mdmext_uart_link_fileinfo_msg_proc(u32 msg_no, void *msg, u32 msg_len);
bool dump_mdmext_uart_support_espase(void);
#else
static inline int dump_mdmext_uart_init(void)
{
    return BSP_OK;
}
static inline bool dump_mdmext_uart_support_espase(void)
{
    return false;
}

#endif

#endif
