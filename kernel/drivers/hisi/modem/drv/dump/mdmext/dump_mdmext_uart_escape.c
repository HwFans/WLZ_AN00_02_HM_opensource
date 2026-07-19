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
#include <bsp_rfile.h>
#include "bsp_slice.h"
#include "../../adrv/adrv.h"
#include "dump_mdmext_area.h"
#include "dump_mdmext_debug.h"
#include "dump_mdmext_comm.h"
#include "dump_mdmext_core.h"
#include "dump_mdmext_uart.h"
#include "dump_mdmext_uart_comm.h"
#include "dump_mdmext_uart_escape.h"
#include "dump_mdmext_boot_log.h"
#include "dump_mdmext_kernel_agent.h"

#undef THIS_MODU
#define THIS_MODU mod_dump

struct dump_mdmext_uart_escape_s g_dump_mdmext_uart_escape_ctrl;

struct dump_mdmext_uart_msg_proc_s g_dump_uart_msg_proc[] = {
    { UART_DUMP_SHAKE_HAND_REQ, dump_mdmext_uart_shake_hand_msg_proc },
    { UART_DUMP_CHECK_PATHREADY, dump_mdmext_uart_check_path_msg_proc },
    { UART_DUMP_FILE_INFO, dump_mdmext_uart_fileinfo_msg_proc },
    { UART_DUMP_FILE_CONTENT_SEND, dump_mdmext_uart_write_msg_proc },
    { UART_DUMP_FILE_SAVE_DONE, dump_mdmext_uart_file_done_msg_proc },
    { UART_DUMP_SAVE_ALL_LOGS, dump_mdmext_uart_all_file_done_msg_proc },
    { UART_DUMP_FILE_LINK_INFO, dump_mdmext_uart_link_fileinfo_msg_proc },
};

static inline int dump_mdmext_uart_set_state(u32 state)
{
    g_dump_mdmext_uart_escape_ctrl.dump_state = state;
    return BSP_OK;
}

irqreturn_t dump_mdmext_uart_gpio_callback(void)
{
    dump_ok("enter gpio callback\n");
    dump_mdmext_uart_set_state(UART_DUMP_RECV_IRQ_REQ);
    dump_mdmext_uart_keep_awake(UART_SERVICE_DUMP);
    dump_mdmext_uart_set_mode(UART_SERVICE_DUMP);
    dump_mdmext_uart_stop_mode(UART_SERVICE_LOG);
    up(&g_dump_mdmext_uart_escape_ctrl.escape_task_sem);
    return IRQ_HANDLED;
}

int dump_mdmext_uart_link_fileinfo_msg_proc(u32 msg_no, void *msg, u32 msg_len)
{
    struct dump_mdmext_file_save_info_s *datainfo = NULL;
    struct dump_mdmext_uart_file_ctrl *file_ctrl = &g_dump_mdmext_uart_escape_ctrl.file_ctrl;

    dump_ok("recv link file info\n");
    if (msg == NULL || msg_len == 0) {
        dump_error("error param");
        return BSP_ERROR;
    }

    datainfo = (struct dump_mdmext_file_save_info_s *)msg;
    if (DUMP_MDMEXT_FILE_LINK_MAGIC == datainfo->linkmagic && true == dump_mdmext_kernel_get_link_flag()) { /* 需要进行拼包 */
        datainfo->isAppend = true;
        if (strlen(file_ctrl->dir_path) != 0) {
            if (0 > snprintf_s(file_ctrl->file_name, sizeof(file_ctrl->file_name), sizeof(file_ctrl->file_name) - 1,
                               "%s%s", file_ctrl->dir_path, datainfo->dstfilename)) {
                dump_error("snprintf_s err!\n");
                return BSP_ERROR;
            }

            dump_ok("create file_name:%s", file_ctrl->file_name);
            file_ctrl->file_length = datainfo->filelength;
            file_ctrl->total_pack = datainfo->totalpacket;

            (void)dump_mdmext_create_file(file_ctrl->file_name);

            dump_mdmext_uart_set_state(UART_DUMP_WAIT_FILE_BODY);
        }

        (void)dump_mdmext_save_file(file_ctrl->file_name, datainfo, sizeof(*datainfo), -1, true);

    } else { /* 不进行拼包 */
        if (0 > snprintf_s(file_ctrl->file_name, sizeof(file_ctrl->file_name), sizeof(file_ctrl->file_name) - 1, "%s%s",
                           file_ctrl->dir_path, datainfo->filename)) {
            dump_error("snprintf_s err!\n");
            return BSP_ERROR;
        }
        dump_ok("create file_name:%s", file_ctrl->file_name);
        file_ctrl->file_length = datainfo->filelength;
        file_ctrl->total_pack = datainfo->totalpacket;
        (void)dump_mdmext_create_file(file_ctrl->file_name);
        dump_mdmext_uart_set_state(UART_DUMP_WAIT_FILE_BODY);
    }

    return BSP_OK;
}

int dump_mdmext_uart_shake_hand_msg_proc(u32 msg_no, void *msg, u32 msg_len)
{
    char shake_hand_msg_cnf[] = { 0xAA, 0xBB, 0xCC, 0xDD, 0xEE };

    dump_ok("recv shake hand msg\n");

    if (msg == NULL || msg_len == 0) {
        return BSP_ERROR;
    }

    if (0 == strncmp(msg, shake_hand_msg_cnf, msg_len)) {
        dump_ok("check shake hand success\n");
    } else {
        dump_ok("check shake hand error\n");
    }

    dump_mdmext_uart_set_state(UART_DUMP_WAIT_CHECK_PATHREADY);

    return dump_mdmext_uart_send_msg(UART_SERVICE_DUMP, UART_DUMP_HANDSHAKE_RESPONSE, 0, shake_hand_msg_cnf,
                                     sizeof(shake_hand_msg_cnf));
}

int dump_mdmext_uart_check_path_msg_proc(u32 msg_no, void *msg, u32 msg_len)
{
    char *path = NULL;
    s32 ret;
    u32 path_len = 0;
    char check_path_msg = { 0xA1, 0xB2, 0xC3, 0xD4, 0xE5 };
    struct dump_mdmext_uart_file_ctrl *file_ctrl = &g_dump_mdmext_uart_escape_ctrl.file_ctrl;

    dump_ok("recv check path msg\n");
    if (unlikely(msg == NULL || msg_len == 0)) {
        return BSP_ERROR;
    }

    if (likely(BSP_OK == dump_mdmext_get_log_path(file_ctrl->dir_path, sizeof(file_ctrl->dir_path)))) {
        if (unlikely(strlen(file_ctrl->dir_path) == 0)) {
            dump_error("dir has not exit");
            return BSP_ERROR;
        }
        path = file_ctrl->dir_path;
        if (0 != bsp_access(path, 0)) {
            ret = dump_mdmext_create_dir(path);
            if (ret = 0) {
                dump_error("creat dir %s success\n", path);
            }

        } else {
            dump_mdmext_uart_set_state(UART_DUMP_WAIT_FILE_HEAD);
            return dump_mdmext_uart_send_msg(UART_SERVICE_DUMP, UART_DUMP_CHECK_PATHREADY_RESPONSE, 0,
                                             file_ctrl->dir_path, strlen(file_ctrl->dir_path));
        }
        return BSP_ERROR;
    }
    return BSP_ERROR;
}

int dump_mdmext_uart_file_done_msg_proc(u32 msg_no, void *msg, u32 msg_len)
{
    s32 ret;
    struct dump_mdmext_uart_file_info *file_info = NULL;
    struct dump_mdmext_uart_file_ctrl *file_ctrl = &g_dump_mdmext_uart_escape_ctrl.file_ctrl;
    struct dump_mdmext_uart_file_cache *file_cache = &g_dump_mdmext_uart_escape_ctrl.file_cache;

    /* 将最后缓存的数据写入文件 */
    if (file_cache->write_ptr > 0) {
        dump_mdmext_save_file(file_ctrl->file_name, file_cache->modem_dump, file_cache->write_ptr, -1, true);
        dump_error("save modem file,write_len 0x%x\n", file_cache->write_ptr);
        file_cache->write_ptr = 0;
    }

    if (msg != NULL && msg_len != 0) {
        file_info = (struct dump_mdmext_uart_file_info *)msg;
        if (strncmp(file_ctrl->file_name, file_info->file_name, strlen(file_ctrl->file_name))) {
            dump_ok("this file save ok\n");
        } else {
            dump_ok("file no complete\n");
        }
    }

    if (memset_s(file_ctrl->file_name, sizeof(file_ctrl->file_name), 0, sizeof(file_ctrl->file_name))) {
        dump_debug("err\n");
    }
    file_ctrl->package_no = 0;

    return BSP_OK;
}

int dump_mdmext_uart_all_file_done_msg_proc(u32 msg_no, void *msg, u32 msg_len)
{
    dump_ok("recv all log save done msg\n");
    dump_mdmext_uart_set_state(UART_DUMP_ALL_FILE_SVAE_DONE);
    return BSP_OK;
}

int dump_mdmext_uart_fileinfo_msg_proc(u32 msg_no, void *msg, u32 msg_len)
{
    struct dump_mdmext_uart_file_info *file_info = NULL;
    struct dump_mdmext_uart_file_ctrl *file_ctrl = &g_dump_mdmext_uart_escape_ctrl.file_ctrl;
    u32 i = 0;
    u8 *tmp = msg;
    dump_ok("recv fileinfo msg\n");

    if (msg == NULL || msg_len == 0) {
        dump_error("error parma\n");
        return BSP_ERROR;
    }
    file_info = (struct dump_mdmext_uart_file_info *)msg;

    dump_error("file_info->file_name:%s", file_info->file_name);
    if (strlen(file_ctrl->dir_path) != 0) {
        if (0 > snprintf_s(file_ctrl->file_name, sizeof(file_ctrl->file_name), sizeof(file_ctrl->file_name) - 1, "%s%s",
                           file_ctrl->dir_path, file_info->file_name)) {
            dump_error("snprintf_s err!\n");
            return BSP_ERROR;
        }

        dump_ok("create file_name:%s", file_ctrl->file_name);
        file_ctrl->file_length = file_info->file_length;
        file_ctrl->total_pack = file_info->total_pack;
        (void)dump_mdmext_create_file(file_ctrl->file_name);

        dump_mdmext_uart_set_state(UART_DUMP_WAIT_FILE_BODY);
    }
    return BSP_OK;
}

int dump_mdmext_uart_write_msg_proc(u32 msg_no, void *msg, u32 msg_len)
{
    struct dump_mdmext_uart_file_ctrl *file_ctrl = &g_dump_mdmext_uart_escape_ctrl.file_ctrl;
    struct dump_mdmext_uart_file_cache *file_cache = &g_dump_mdmext_uart_escape_ctrl.file_cache;

    /* Buf 空间的数据小于一包 */
    if (file_cache->write_ptr > sizeof(file_cache->modem_dump) - 4 * UART_RECV_BUF_SIZE) {
        dump_mdmext_save_file(file_ctrl->file_name, file_cache->modem_dump, file_cache->write_ptr, -1, true);
        dump_ok("write file %s,write len 0x%x\n", file_ctrl->file_name, file_cache->write_ptr);
        file_cache->write_ptr = 0;
    }

    if (memcpy_s(file_cache->modem_dump + file_cache->write_ptr, sizeof(file_cache->modem_dump) - file_cache->write_ptr,
                 msg, msg_len)) {
        dump_error("copy data error\n");
        return BSP_ERROR;
    }
    file_cache->write_ptr += msg_len;

    dump_mdmext_uart_set_state(UART_DUMP_WAIT_FILE_END);

    return BSP_OK;
}

int dump_mdmext_uart_msg_dispatch(struct uart_package_tlv_s *msg_pack)
{
    s32 ret = BSP_ERROR;
    u32 i = 0;
    struct uart_msg_tlv_s *uart_msg = NULL;
    if (unlikely(msg_pack == NULL)) {
        return BSP_ERROR;
    }
    uart_msg = &(msg_pack->msg);
    if (unlikely(uart_msg == NULL)) {
        return BSP_ERROR;
    }

    for (i = 0; i < sizeof(g_dump_uart_msg_proc) / sizeof(g_dump_uart_msg_proc[0]); i++) {
        if (g_dump_uart_msg_proc[i].msg_type == uart_msg->msg_type) {
            ret = g_dump_uart_msg_proc[i].msg_proc(uart_msg->msg_no, uart_msg->msg_content,
                                                   (uart_msg->msg_len - sizeof(uart_msg->msg_no)));
        }
    }
    return ret;
}

void dump_mdmext_uart_set_write_ptr(void)
{
    g_dump_mdmext_uart_escape_ctrl.file_cache.write_ptr = 0;
}
int dump_mdmext_uart_escape_task(void *arg)
{
    s32 ret;
    u32 i = 0;
    struct uart_package_tlv_s *msg_pack = &g_dump_mdmext_uart_escape_ctrl.msg_pack;
    struct uart_msg_tlv_s *uart_msg = &msg_pack->msg;

    for (;;) {
        down(&g_dump_mdmext_uart_escape_ctrl.escape_task_sem);

        do {
            if (g_dump_mdmext_uart_escape_ctrl.dump_state == UART_DUMP_RECV_IRQ_REQ) {
                dump_mdmext_save_boot_log_sync();
                dump_mdmext_uart_clear_recv_buf();
                ret = dump_mdmext_uart_enable();
                if (ret) {
                    dump_error("enable uart err\n");
                    break;
                }
                dump_mdmext_uart_set_write_ptr();
                dump_mdmext_uart_set_state(UART_DUMP_WAIT_SHAKE_HAND);
            }
            ret = dump_mdmext_uart_recv_one_package(UART_SERVICE_DUMP, msg_pack);
            if (ret == BSP_OK) {
                ret = dump_mdmext_uart_msg_dispatch(msg_pack);
                if (ret != BSP_OK) {
                    dump_error("proc msg error,msg_type 0x%x\n", uart_msg->msg_type);
                    break;
                }
            } else {
                dump_error("read msg pack error\n");
                break;
            }

        } while (g_dump_mdmext_uart_escape_ctrl.dump_state != UART_DUMP_ALL_FILE_SVAE_DONE);
        /* 如果从循环退出则直接完成保存流程 */
        dump_mdmext_uart_clear_recv_buf();
        dump_mdmext_callback_done();
        dump_mdmext_uart_allow_sleep(UART_SERVICE_DUMP);
        dump_mdmext_uart_stop_mode(UART_SERVICE_DUMP);
    }
    return BSP_OK;
}

int dump_uart_creat_espase_task(void)
{
    struct task_struct *pid = NULL;
    struct sched_param param = {
        0,
    };

    sema_init(&g_dump_mdmext_uart_escape_ctrl.escape_task_sem, 0);

    pid = (struct task_struct *)kthread_run(dump_mdmext_uart_escape_task, NULL, "dump_uart_espace");
    if (IS_ERR((void *)pid)) {
        dump_error("fail to create kthread uart_espase_task\n");
        return BSP_ERROR;
    }

    param.sched_priority = 98;
    if (BSP_OK != sched_setscheduler(pid, SCHED_FIFO, &param)) {
        dump_error("dump_uart_creat_espase_task fail to set scheduler failed!\n");
        return BSP_ERROR;
    }

    dump_ok("dump_uart_escape_init ok\n");
    return BSP_OK;
}
int dump_uart_escape_init(void)
{
    dump_mdmext_uart_register_gpio_irq_handler(dump_mdmext_uart_gpio_callback);

    return dump_uart_creat_espase_task();
}

int dump_mdmext_uart_init(void)
{
    dump_mdmext_uart_driver_init();
    dump_mdmext_uart_service_int();
    dump_uart_escape_init();
    dump_ok("dump_mdmext_uart_init ok\n");
}

bool dump_mdmext_uart_support_espase(void)
{
    return true;
}

