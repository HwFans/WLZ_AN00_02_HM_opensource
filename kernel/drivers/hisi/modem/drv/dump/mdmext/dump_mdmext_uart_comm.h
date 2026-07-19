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
#ifndef __DUMP_MDMEXT_UART_COMM_H_
#define __DUMP_MDMEXT_UART_COMM_H_
#include "osl_types.h"
#include "dump_mdmext_uart.h"
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/pm_wakeup.h>

#define UART_DUMP_SHAKE_HAND_REQ 0xA0B0
#define UART_DUMP_HANDSHAKE_RESPONSE 0xA1B1
#define UART_DUMP_FILE_INFO 0xA2B2
#define UART_DUMP_FILE_CONTENT_SEND 0xA3B3
#define UART_DUMP_FILE_SAVE_DONE 0xA4B4
#define UART_DUMP_CHECK_PATHREADY 0xA5B5
#define UART_DUMP_CHECK_PATHREADY_RESPONSE 0xA6B6
#define UART_DUMP_SAVE_ALL_LOGS 0xA7B7
#define UART_DUMP_FILE_LINK_INFO 0xA8B8

#define UART_SERVICE_TAG_DUMP (0xA5A5)
#define UART_SERVICE_TAG_PRINT (0x5A5A)
#define UART_SERVICE_TAG_ERROR (0xBBBB)

#define UART_SERVICE_LEN (sizeof(u16))
#define UART_PACKAGE_LEN (sizeof(u16))

typedef int (*uart_service)(void *data, unsigned int package_len);
#define UART_PACK_MAX_AVAIL_DATA_LEN \
    (UART_RECV_BUF_SIZE - sizeof(u16) - sizeof(u16) - sizeof(u16) - sizeof(u16) - sizeof(u32))
typedef enum {
    UART_SERVICE_DUMP = 0,
    UART_SERVICE_LOG = 1,
    UART_SERVICE_BUTT = 2,
} uart_service_mode_e;

struct uart_msg_tlv_s {
    u16 msg_type; /* DUMP和Uart自定义	必选 */
    u16 msg_len;
    u32 msg_no;
    u8 msg_content[UART_PACK_MAX_AVAIL_DATA_LEN];
};
/* TLV结构， */
struct uart_package_tlv_s {
    u16 service_type; /* Tag */ /* (0xA5A5A5A5--DUMP,0x5A5A5A5A--PRINT)	必选 */
    u16 packet_len;             /* Length */
    struct uart_msg_tlv_s msg;  /* Value */
};

struct dump_mdmext_uart_service_info_s {
    bool init_state;
    struct wakeup_source wakelock;  // 睡眠投票
    uart_service service_hook[UART_SERVICE_BUTT];
    u32 volt_state;
    u32 work_mode;
    spinlock_t mode_lock;
    spinlock_t send_msg_lock;
    struct uart_package_tlv_s send_msg_pack;
};
int dump_mdmext_uart_keep_awake(uart_service_mode_e mode);
void dump_mdmext_uart_set_mode(uart_service_mode_e mode);
int dump_mdmext_uart_send_msg(uart_service_mode_e mode, u16 msgtype, u32 msg_no, const void *msg_content,
                              u16 msg_content_len);
void dump_mdmext_uart_stop_mode(uart_service_mode_e mode);
int dump_mdmext_uart_allow_sleep(uart_service_mode_e mode);
int dump_mdmext_uart_service_int(void);
int dump_mdmext_uart_recv_one_package(uart_service_mode_e mode, struct uart_package_tlv_s *msg_pack);
bool dump_mdmext_uart_check_work_mode(uart_service_mode_e mode);

#endif
