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
#include <linux/delay.h>
#include <linux/clk.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/amba/serial.h>
#include <linux/printk.h>
#include <linux/timer.h>
#include <linux/rtc.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/pm_wakeup.h>
#include <linux/atomic.h>
#include <linux/timer.h>
#include <linux/pm_wakeup.h>
#include <linux/of_address.h>
#include <securec.h>
#include <osl_malloc.h>
#include <osl_spinlock.h>
#include <osl_types.h>
#include <osl_sem.h>
#include <osl_thread.h>
#include <bsp_sysctrl.h>
#include "bsp_dump.h"
#include "bsp_slice.h"
#include "bsp_rfile.h"
#include "dump_mdmext_debug.h"
#include "dump_mdmext_comm.h"
#include "dump_mdmext_boot_log.h"
#include "dump_mdmext_uart.h"
#include "dump_mdmext_uart_comm.h"

#undef THIS_MODU
#define THIS_MODU mod_dump

struct semaphore recv_task_sem;

int dump_mdmext_save_boot_log_sync(void)
{
    u8 *data = NULL;
    u32 len = 0;
    u8 date_temp[32];
    struct timex txc = {
        0,
    };
    struct rtc_time tm = {
        0,
    };
    if (BSP_OK == dump_mdmext_uart_get_recv_data(&data, &len)) {
        if (data != NULL && len != 0) {
            dump_mdmext_create_dir(MODEM_LOG_ROOT);
            do_gettimeofday(&(txc.time));
            rtc_time_to_tm((unsigned long)(txc.time.tv_sec), &tm);
            if (0 > snprintf_s(date_temp, sizeof(date_temp), (sizeof(date_temp) - 1),
                               "\n[AP:%04d-%02d-%02d %02d:%02d:%02d]\n", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                               tm.tm_hour, tm.tm_min, tm.tm_sec)) {
                bsp_err("date_temp er\n");
            } else {
                dump_mdmext_save_file(DUMP_MDMEXT_UARTLOG_PATH, (void *)((uintptr_t)&date_temp), strlen(date_temp),
                                      P_B_COMM_UAET_FILE_SIZE, true);
            }

            dump_mdmext_save_file(DUMP_MDMEXT_UARTLOG_PATH, data, len, P_B_COMM_UAET_FILE_SIZE, true);
            return BSP_OK;
        } else {
            dump_ok("no boot log data\n");
        }
    }else {
        dump_ok("no boot log data\n");
    }

    return BSP_ERROR;
}
int dump_mdmext_save_boot_log_task(void *arg)
{
    while (1) {
        osl_sem_down(&recv_task_sem);
        dump_error("enter save boot log task\n");
        if (BSP_OK == dump_mdmext_save_boot_log_sync()) {
            dump_ok("save boot log ok\n");
        }
    }
}

void dump_mdmext_save_boot_log(void)
{
    if(false == dump_mdmext_uart_check_work_mode(UART_SERVICE_DUMP)){
        dump_error("start to save reboot log");
        up(&recv_task_sem);
    }
    return;
}

s32 dump_mdmext_boot_log_init(void)
{

    struct task_struct pid = {};
    dump_mdmext_uart_set_mode(UART_SERVICE_LOG);
    osl_sem_init(0, &recv_task_sem);
    if (osl_task_init("save_modem_bootlog", 98, 0x2000, (OSL_TASK_FUNC)dump_mdmext_save_boot_log_task, NULL,
                  &pid)) {
        dump_error("creat save_modem_bootlog task error!\n");
        return -1;
    }

    return BSP_OK;
}
