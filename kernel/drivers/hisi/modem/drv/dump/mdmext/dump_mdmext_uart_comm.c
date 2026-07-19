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

#include <product_config.h>
#include <osl_types.h>
#include <osl_bio.h>
#include <osl_malloc.h>
#include "securec.h"
#include <linux/of_device.h>
#include <linux/delay.h>
#include <linux/kthread.h>
#include <linux/sched.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/kthread.h>
#include <linux/sched.h>
#include <linux/gpio.h>
#include <linux/gpio-fan.h>
#include <linux/of_gpio.h>
#include <linux/atomic.h>
#include <linux/timer.h>
#include "osl_thread.h"
#include <bsp_shared_ddr.h>
#include <bsp_dump.h>
#include "bsp_slice.h"
#include "dump_mdmext_area.h"
#include "dump_mdmext_debug.h"
#include "dump_mdmext_comm.h"
#include "dump_mdmext_core.h"
#include "dump_mdmext_uart.h"
#include "dump_mdmext_uart_comm.h"

#undef THIS_MODU
#define THIS_MODU mod_dump

struct dump_mdmext_uart_service_info_s g_dump_mdmext_uart_service_s;

void dump_mdmext_uart_set_mode(uart_service_mode_e mode)
{
    unsigned long flags;
    g_dump_mdmext_uart_service_s.work_mode |= (u32)((u32)1 << (u32)mode);
    dump_ok("set work mode 0x%x\n", mode);
}
bool dump_mdmext_uart_check_work_mode(uart_service_mode_e mode)
{
    u32 tmp = (u32)((u32)1 << (u32)mode);
    unsigned long flags;
    if (g_dump_mdmext_uart_service_s.work_mode & tmp) {
        return true;
    }
    return false;
}

void dump_mdmext_uart_stop_mode(uart_service_mode_e mode)
{
    unsigned long flags;
    g_dump_mdmext_uart_service_s.work_mode &= (u32)(~(u32)((u32)1 << (u32)mode));

    dump_ok("stop work mode 0x%x\n", mode);
}

int dump_mdmext_uart_keep_awake(uart_service_mode_e mode)
{
    if (!g_dump_mdmext_uart_service_s.init_state) {
        return BSP_ERROR;
    }
    if (mode >= UART_SERVICE_BUTT) {
        dump_error("error param");
        return BSP_ERROR;
    }
    if (g_dump_mdmext_uart_service_s.volt_state == 0) {
        __pm_stay_awake(&g_dump_mdmext_uart_service_s.wakelock);
    }
    g_dump_mdmext_uart_service_s.volt_state |= (u32)((u32)1 << (u32)mode);

    dump_ok(" work mode keep awake %x\n", mode);
    return BSP_OK;
}

int dump_mdmext_uart_allow_sleep(uart_service_mode_e mode)
{
    if (!g_dump_mdmext_uart_service_s.init_state) {
        return BSP_ERROR;
    }

    if (mode >= UART_SERVICE_BUTT) {
        dump_error("error param");
        return BSP_ERROR;
    }
    g_dump_mdmext_uart_service_s.volt_state &= (u32)(~(u32)((u32)1 << (u32)mode));
    if (g_dump_mdmext_uart_service_s.volt_state == 0) {
        __pm_relax(&g_dump_mdmext_uart_service_s.wakelock);
    }

    dump_ok(" work mode allow sleep %x\n", mode);
    return BSP_OK;
}

static inline u16 dump_mdmext_uart_get_service_tag(uart_service_mode_e mode)
{
    if (mode == UART_SERVICE_DUMP) {
        return UART_SERVICE_TAG_DUMP;
    } else if (mode == UART_SERVICE_LOG) {
        return UART_SERVICE_TAG_PRINT;
    } else {
        return UART_SERVICE_TAG_ERROR;
    }
}

int dump_mdmext_uart_send_msg(uart_service_mode_e mode, u16 msgtype, u32 msg_no, const void *msg_content, u16 msg_content_len)
{
    u32 write_data_len = 0;
    unsigned long flags;
    s32 ret;
    struct uart_package_tlv_s* send_msg_pack = &g_dump_mdmext_uart_service_s.send_msg_pack;
    struct uart_msg_tlv_s* msg = &g_dump_mdmext_uart_service_s.send_msg_pack.msg;

    if (unlikely(msg_content == NULL || msg_content_len == 0)) {
        return BSP_ERROR;
    }
    if (false == dump_mdmext_uart_check_work_mode(mode)) {
        return BSP_ERROR;
    }
    spin_lock_irqsave(&g_dump_mdmext_uart_service_s.send_msg_lock, flags);

    send_msg_pack->service_type = dump_mdmext_uart_get_service_tag(mode);
    msg->msg_type = msgtype;
    msg->msg_no = msg_no;
    msg->msg_len = msg_content_len + sizeof(msg->msg_no);
    send_msg_pack->packet_len = msg->msg_len + sizeof(msg->msg_len) + sizeof(msg->msg_type);

    if (memcpy_s(msg->msg_content, sizeof(msg->msg_content), msg_content, msg_content_len)) {
        dump_debug("err\n");
    }
    write_data_len = send_msg_pack->packet_len + sizeof(send_msg_pack->service_type) +
                     sizeof(send_msg_pack->packet_len);

    ret = dump_mdmext_uart_send_bytes((void *)send_msg_pack, write_data_len);

    spin_unlock_irqrestore(&g_dump_mdmext_uart_service_s.send_msg_lock, flags);
    if (ret) {
        dump_error("send data err\n");
    }
    return ret;
}

static inline uart_service_mode_e dump_mdmext_uart_check_service_tag(u16 tag)
{
    if (tag == UART_SERVICE_TAG_DUMP) {
        return UART_SERVICE_DUMP;
    } else if (tag == UART_SERVICE_TAG_PRINT) {
        return UART_SERVICE_LOG;
    } else {
        return UART_SERVICE_BUTT;
    }
}

int dump_mdmext_uart_recv_one_package(uart_service_mode_e mode, struct uart_package_tlv_s *msg_pack)
{
    s32 ret = BSP_ERROR;
    u32 pack_head = sizeof(*msg_pack) - UART_PACK_MAX_AVAIL_DATA_LEN;
    struct uart_msg_tlv_s *msg = NULL;
    u8* recv_buf = NULL;

    if (unlikely(msg_pack == NULL)) {
        return BSP_ERROR;
    }
    msg = &msg_pack->msg;
    /* recv pack head */
    ret = dump_mdmext_uart_read_bytes_sync(msg_pack, pack_head);
    if (ret == BSP_OK) {
        if (msg_pack->packet_len == (msg->msg_len + sizeof(msg->msg_type) + sizeof(msg->msg_len))) {
            /* recv pack body */
            recv_buf = msg->msg_content;
            ret = dump_mdmext_uart_read_bytes_sync(recv_buf, msg->msg_len - sizeof(msg->msg_no));
            if (ret == BSP_OK) {
                return BSP_OK;
            } else {
                dump_error("recv data err\n");
                return BSP_ERROR;
            }
        } else {
            return BSP_ERROR;
        }
    }
    return ret;
}

int dump_mdmext_uart_service_int(void)
{
    if (!g_dump_mdmext_uart_service_s.init_state) {
        spin_lock_init(&g_dump_mdmext_uart_service_s.mode_lock);
        spin_lock_init(&g_dump_mdmext_uart_service_s.send_msg_lock);
        wakeup_source_init(&g_dump_mdmext_uart_service_s.wakelock, "pb_uart_lock");
        g_dump_mdmext_uart_service_s.init_state = true;

        dump_ok("dump_mdmext_uart_service_int ok\n");
    }
}
