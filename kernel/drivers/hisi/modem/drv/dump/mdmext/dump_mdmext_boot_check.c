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
#include <securec.h>
#include <linux/slab.h>
#include <linux/of.h>
#include <mdrv_om.h>
#include <../../adrv/adrv.h>
#include <osl_types.h>
#include <osl_sem.h>
#include <osl_thread.h>
#include <osl_bio.h>
#include <bsp_dump.h>
#include <bsp_pcie.h>
#include <bsp_reset.h>
#include <bsp_pmu_gpio.h>
#include <bsp_dump_mem.h>
#include <gunas_errno.h>
#include "dump_mdmext_area.h"
#include "dump_mdmext_kernel_agent.h"
#include "dump_mdmext_pcie_comm.h"
#include "dump_mdmext_comm.h"
#include "dump_mdmext_fastboot_agent.h"
#include "dump_mdmext_core.h"
#include "dump_mdmext_baseinfo.h"
#include "dump_mdmext_field.h"
#include "dump_mdmext_hook.h"
#include "dump_mdmext_pstore_dump.h"
#include "dump_mdmext_uart_escape.h"
#ifdef CONFIG_HISI_BALONG_MODEM_MODULE
#include "dump_mdmext_ko_dump.h"
#endif
#include "dump_mdmext_logzip.h"
#include "dump_mdmext_debug.h"
#include "dump_mdmext_boot_log.h"
#include "dump_mdmext_uart.h"
#include "dump_mdmext_boot_check.h"
#include "dump_mdmext_comm.h"

#undef THIS_MODU
#define THIS_MODU mod_dump
struct dump_mdmext_boot_check_info g_dump_boot_check_info;

s32 dump_get_reboot_save_path(u8 **path, u32 *path_len)
{
    u32 len = 0;
    if (path == NULL || path_len == NULL) {
        dump_error("err param\n");
        return BSP_ERROR;
    }
    *path = rdr_get_reboot_logpath();
    if (*path == NULL) {
        dump_error("rdr path is null\n");
        return BSP_ERROR;
    }
    len = strlen(*path);
    if (0 == len) {

        return BSP_ERROR;
    }
    *path_len = len;
    dump_ok("get path from rdr ok\n");
    return BSP_OK;
}
int dump_mdmext_boot_check_task(void *data)
{
    u32 i = 0;
    char *path = NULL;
    u32 len = 0;
    s32 ret = 0;
    for (;;) {
        down(&g_dump_boot_check_info.boot_check_sem);
        dump_error("enter resave log task\n");
        if (true == is_reboot_reason_from_modem()) {
            for (i = 0; i < 20000; i++) {
                if (BSP_OK == dump_get_reboot_save_path(&path, &len)) {
                    if (path == NULL || len == 0) {
                        dump_ok("wait rdr path ready\n");
                        msleep(5);
                        continue;
                    }
                    dump_ok("rdr path is %s\n", path);
                    if (path[len - 1] == '/') {
                        ret = snprintf_s(g_dump_boot_check_info.dump_backup_path,
                                         sizeof(g_dump_boot_check_info.dump_backup_path),
                                         (sizeof(g_dump_boot_check_info.dump_backup_path) - 1), "%s%s", path,
                                         RDR_DUMP_FILE_CP_PATH);
                    } else {
                        ret = snprintf_s(g_dump_boot_check_info.dump_backup_path,
                                         sizeof(g_dump_boot_check_info.dump_backup_path),
                                         (sizeof(g_dump_boot_check_info.dump_backup_path) - 1), "%s/%s", path,
                                         RDR_DUMP_FILE_CP_PATH);
                    }
                    if (ret < 0) {
                        dump_debug("er\n");
                    }
                    dump_ok("resave path is %s\n", g_dump_boot_check_info.dump_backup_path);
                    if (BSP_OK != dump_mdmext_create_dir(g_dump_boot_check_info.dump_backup_path)) {
                        dump_error("creat dump_backup_path dir error\n");
                    } else {
                        g_dump_boot_check_info.is_ready = true;
                        break;
                    }
                }else {
                    msleep(5);
                    continue;
                }
            }
        }
    }
}
s32 dump_mdmext_get_reboot_path(char *path, u32 len)
{
#ifdef CONFIG_MODEM_MINI_DUMP
    u32 path_len = 0;
    if (g_dump_boot_check_info.is_ready == false) {
        dump_error("path is not ready\n");
        return BSP_ERROR;
    }
    path_len = strlen(g_dump_boot_check_info.dump_backup_path);
    if (len < path_len || path == NULL || path_len == 0) {
        return BSP_ERROR;
    }
    if (memcpy_s(path, len, g_dump_boot_check_info.dump_backup_path, path_len)) {
        return BSP_ERROR;
    }
    return BSP_OK;
#else
    return BSP_ERROR;
#endif
}
s32 dump_mdmext_get_resave_path(void)
{
    up(&g_dump_boot_check_info.boot_check_sem);
}
void dump_mdmext_set_boot_check_flag(bool flag)
{
    g_dump_boot_check_info.boot_check_flag = flag;
}
bool dump_mdmext_get_boot_check_flag(void)
{
    return g_dump_boot_check_info.boot_check_flag ;
}

s32 dump_mdmext_creat_boot_check_task(void)
{
    OSL_TASK_ID pid;
    osl_sem_init(0, &g_dump_boot_check_info.boot_check_sem);
    if (osl_task_init("dump_mdmext_boot_check", 98, 0x2000, (OSL_TASK_FUNC)dump_mdmext_boot_check_task, NULL,
                  &pid )) {
        dump_error("creat save_modem_bootlog task error!\n");
        return BSP_ERROR;
    }
    dump_ok("creat resave task ok\n");
    return BSP_OK;
}

s32 dump_mdmext_boot_check(void)
{
#ifdef CONFIG_MODEM_MINI_DUMP
    if (memset_s(&g_dump_boot_check_info,sizeof(g_dump_boot_check_info),0,sizeof(g_dump_boot_check_info))) {
        dump_debug("err\n");
    }
    if (is_reboot_reason_from_modem()) {
        dump_mdmext_fastboot_agent_set_reset_flag(true);
        dump_mdmext_set_boot_check_flag(true);
        dump_mdmext_creat_boot_check_task();
        dump_mdmext_get_resave_path();
    }
#endif
    return BSP_OK;

}
