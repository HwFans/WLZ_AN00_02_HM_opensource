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

#undef THIS_MODU
#define THIS_MODU mod_dump

dump_mdmext_core_ctrl_info_s g_mdmext_core_ctrl;
dump_mdmext_reset_ctrl_s g_dump_mdmext_reset_record;
u32 g_dump_mdmext_reset_fail_count = 0;



struct rdr_exception_info_s g_modem_exc_info[] = {
    {
        .e_modid = (unsigned int)RDR_MODEM_AP_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_AP_MOD_ID,
        .e_process_priority = RDR_ERR,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_notify_core_mask = RDR_AP | RDR_CP,
        .e_reset_core_mask = RDR_AP,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_DISALLOW,
        .e_exce_type = CP_S_MODEMAP,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem ap",
        .e_desc = "modem ap reset system",
    },
    {
        .e_modid = (unsigned int)RDR_MODEM_AP_DRV_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_AP_DRV_MOD_ID,
        .e_process_priority = RDR_ERR,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_notify_core_mask = RDR_AP | RDR_CP,
        .e_reset_core_mask = RDR_CP,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_DISALLOW,
        .e_exce_type = CP_S_DRV_EXC,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem ap",
        .e_desc = "modem ap drv reset system",
    },
    {
        .e_modid = (unsigned int)RDR_MODEM_CP_RESET_SIM_SWITCH_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_CP_RESET_SIM_SWITCH_MOD_ID,
        .e_process_priority = RDR_WARN,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_notify_core_mask = 0,
        .e_reset_core_mask = RDR_CP,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_ALLOW,
        .e_exce_type = CP_S_NORMALRESET,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem ap",
        .e_desc = "modem normal reboot",
    },
    {
        .e_modid = (unsigned int)RDR_MODEM_CP_RESET_FAIL_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_CP_RESET_FAIL_MOD_ID,
        .e_process_priority = RDR_ERR,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_notify_core_mask = RDR_AP | RDR_CP,
        .e_reset_core_mask = RDR_CP,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_DISALLOW,
        .e_exce_type = CP_S_RESETFAIL,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem ap",
        .e_desc = "modem self-reset fail",
    },
    {
        .e_modid = (unsigned int)RDR_MODEM_CP_RESET_FREQUENTLY_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_CP_RESET_FREQUENTLY_MOD_ID,
        .e_process_priority = RDR_ERR,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_notify_core_mask = RDR_AP,
        .e_reset_core_mask = RDR_AP,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_DISALLOW,
        .e_exce_type = CP_S_RESETFAIL,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem ap",
        .e_desc = "modem reset frequently",
    },
    {
        .e_modid = (unsigned int)RDR_MODEM_CP_RESET_RILD_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_CP_RESET_RILD_MOD_ID,
        .e_process_priority = RDR_WARN,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_notify_core_mask = RDR_CP,
        .e_reset_core_mask = RDR_CP,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_ALLOW,
        .e_exce_type = CP_S_RILD_EXCEPTION,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem ap",
        .e_desc = "modem reset by rild",
    },
    {
        .e_modid = (unsigned int)RDR_MODEM_CP_RESET_REBOOT_REQ_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_CP_RESET_REBOOT_REQ_MOD_ID,
        .e_process_priority = RDR_ERR,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_notify_core_mask = RDR_AP,
        .e_reset_core_mask = RDR_CP,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_DISALLOW,
        .e_exce_type = CP_S_NORMALRESET,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem",
        .e_desc = "modem reset stub",
    },
    {
        .e_modid = (unsigned int)RDR_MODEM_AP_NOC_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_AP_NOC_MOD_ID,
        .e_process_priority = RDR_ERR,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_notify_core_mask = RDR_AP | RDR_CP | RDR_LPM3,
        .e_reset_core_mask = RDR_AP,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_DISALLOW,
        .e_exce_type = CP_S_MODEMNOC,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem",
        .e_desc = "modem noc reset system",
    },
    {
        .e_modid = (unsigned int)RDR_MODEM_CP_RESET_USER_RESET_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_CP_RESET_USER_RESET_MOD_ID,
        .e_process_priority = RDR_WARN,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_notify_core_mask = 0,
        .e_reset_core_mask = RDR_CP,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_ALLOW,
        .e_exce_type = CP_S_NORMALRESET,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem",
        .e_desc = "modem user reset without log",
    },
    {
        .e_modid = (unsigned int)RDR_MODEM_DMSS_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_DMSS_MOD_ID,
        .e_process_priority = RDR_ERR,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_notify_core_mask = RDR_AP | RDR_CP | RDR_LPM3,
        .e_reset_core_mask = RDR_AP,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_DISALLOW,
        .e_exce_type = CP_S_MODEMDMSS,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem",
        .e_desc = "modem dmss error",
    },
    {
        .e_modid = (unsigned int)RDR_MODEM_NOC_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_NOC_MOD_ID,
        .e_process_priority = RDR_ERR,
        .e_reboot_priority = RDR_REBOOT_NOW,
        .e_notify_core_mask = RDR_AP | RDR_CP | RDR_LPM3,
        .e_reset_core_mask = RDR_AP,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_DISALLOW,
        .e_exce_type = CP_S_MODEMNOC,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "MDMCP",
        .e_desc = "modem noc error",
    },
    {
        .e_modid = (unsigned int)RDR_MODEM_EXT_MODEM_RESET_RETRY_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_EXT_MODEM_RESET_RETRY_MOD_ID,
        .e_process_priority = RDR_ERR,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_notify_core_mask = RDR_AP | RDR_CP,
        .e_reset_core_mask = RDR_CP,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_DISALLOW,
        .e_exce_type = CP_S_EXCEPTION,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem ap",
        .e_desc = "modem self-reset retry",
    },
};
/*
 * 功能描述: 保存用户数据区
 */
void dump_save_usr_data(const char *data, u32 length)
{
    u32 len = 0;
    void *addr = NULL;
    dump_field_map_s *pfield = NULL;

    if ((NULL != data) && (length)) {
        pfield = (dump_field_map_s *)bsp_dump_get_field_map(DUMP_MODEMAP_USER_DATA);
        addr = (void *)bsp_dump_get_field_addr(DUMP_MODEMAP_USER_DATA);
        len = (length > DUMP_MDMEXT_USER_DATA_SIZE) ? DUMP_MDMEXT_USER_DATA_SIZE : length;

        if (addr != NULL) {
            if (memcpy_s((void *)addr, DUMP_MDMEXT_USER_DATA_SIZE, (const void *)(uintptr_t)data, (size_t)len)) {
                bsp_debug("er\n");
            }
        }

        if (NULL != pfield) {
            pfield->length = len;
        }
    }

    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_SAVE_USERDATA, bsp_get_slice_value());
    dump_error("ok\n");
    return;
}

void dump_mdmext_callback_done(void)
{
    dump_mdmext_core_ctrl_info_s *rdr_exc_info = &g_mdmext_core_ctrl;

    if (rdr_exc_info->dump_done)
        rdr_exc_info->dump_done(rdr_exc_info->modid, rdr_exc_info->coreid);

    atomic_set(&rdr_exc_info->dump_callback, false);
    rdr_exc_info->dump_done = NULL;
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_RDR_CALLBACK_DONE, bsp_get_slice_value());

    dump_error("notify rdr callback done\n");
}

void dump_mdmext_save_finished(void)
{
    /*
     * wakeup save task
     * create save done flag & notify rdr callback done
     */
    osl_sem_up(&g_mdmext_core_ctrl.save_task_sem);
}
int dump_mdmext_get_log_path(char *path, u32 path_buff_len)
{
    dump_mdmext_core_ctrl_info_s *rdr_info = &g_mdmext_core_ctrl;
    if (path == NULL || path_buff_len == 0) {
        return BSP_ERROR;
    }
    if (memcpy_s(path, path_buff_len, rdr_info->log_path, strlen(rdr_info->log_path))) {
        dump_debug("err\n");
    }
    return BSP_OK;
}
/*
 * 功能描述: 保存rdr传递的参数
 */
void dump_save_rdr_callback_info(u32 modid, u32 etype, u64 coreid, char *logpath, pfn_cb_dump_done fndone)
{
    dump_mdmext_core_ctrl_info_s *rdr_info = &g_mdmext_core_ctrl;
    u32 ret = 0;

    if (unlikely(logpath == NULL)) {
        dump_error("logpath is null\n");
        return;
    }
    if (unlikely((strlen(logpath) + strlen(RDR_DUMP_FILE_CP_PATH)) >= RDR_DUMP_FILE_PATH_LEN - 1)) {
        dump_error("log path is too long %s\n", logpath);
        return;
    }
    ret |= (u32)memset_s(rdr_info->log_path, sizeof(rdr_info->log_path), '\0', sizeof(rdr_info->log_path));
    ret |= (u32)memcpy_s(rdr_info->log_path, sizeof(rdr_info->log_path), logpath, strlen(logpath));
    ret |= (u32)memcpy_s(rdr_info->log_path + strlen(logpath), (sizeof(rdr_info->log_path) - strlen(logpath)),
                    RDR_DUMP_FILE_CP_PATH, strlen(RDR_DUMP_FILE_CP_PATH));
    if (0 != ret) {
        bsp_debug("er\n");
    }
    /* 创建异常文件目录 */
    (void)dump_mdmext_create_dir(rdr_info->log_path);

    rdr_info->modid = modid;
    rdr_info->coreid = coreid;
    rdr_info->dump_done = fndone;
    atomic_set(&rdr_info->dump_callback, true);
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_SAVE_RDR_INFO, modid);

    return;
}



void dump_mdmext_callback(u32 modid, u32 etype, u64 coreid, char *logpath, pfn_cb_dump_done fndone)
{
    dump_error("enter callback\n");
    dump_mdmext_save_boot_log();

    dump_mdmext_kernel_log_dump();

    if (RDR_PHONE_MDMAP_PANIC_MOD_ID == modid) {
        (void)dump_mdmext_fastboot_agent_set_reset_flag(DUMP_MDMEXT_EXC_STATE);
        (void)dump_mdmext_notify_modem_through_gpio();
        (void)dump_save_rdr_callback_info(modid, etype, coreid, logpath, fndone);
        (void)dump_notify_call_chain();
        mdelay(10000);
        if(fndone) {
            fndone (modid, coreid);
        }
        return;
    }

    dump_error("[0x%x]enter! path :%s,modid :0x%x\n", bsp_get_slice_value(), logpath, modid);

    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_RDR_CALLBACK, modid);

    /* 记录dump callback信息 */
    (void)dump_save_rdr_callback_info(modid, etype, coreid, logpath, fndone);

    /* 回调通知进行异常保存 */
    (void)dump_notify_call_chain();

    if (RDR_MODEM_KERNEL_PMU_MOD_ID == modid) {
        dump_error("pcie in lowpower state exception,callback done direct!\n");
        dump_mdmext_callback_done();
        return;
    }

    /* 备份phoneap的数据到modem_dump.bin */
    (void)dump_mdmext_backup_mntn_data();

    if (RDR_MODEM_AP_NOC_MOD_ID == modid || RDR_MODEM_DMSS_MOD_ID == modid) {
        dump_error("[0x%x]pcie access illeage addr,notify modem exception proc!\n", bsp_get_slice_value());
        /* 记录异常到fastboot agent，用于处理modem侧异常检测 */
        (void)dump_mdmext_fastboot_agent_set_reset_flag(DUMP_MDMEXT_EXC_STATE);
        /* 调用kernel agent接口通知modem,直接通过gpio通知，该接口内部决策是否通知modem */
        (void)dump_mdmext_notify_modem_through_gpio();
        /* 通知后等待5000发送gpio启动保存log的流程 */
    }


}
void dump_mdmext_set_excflag(bool flag)
{
    atomic_set(&g_mdmext_core_ctrl.excFlag, flag);
}

void dump_mdmext_set_reset_filter(bool flag, u32 modid)
{
    atomic_set(&g_mdmext_core_ctrl.reset_filter, flag);
    g_mdmext_core_ctrl.reset_filter_modid = modid;
}
void dump_mdmext_set_wait_flag(u32 flag)
{
    g_mdmext_core_ctrl.wait_reset_done = flag;
}

/* 只允许单独复位过程中，modem侧又发生异常，确保log保存，停止等待reset done操作 */
void dump_mdmext_stop_cp_reset_wait(void)
{
    /* 如果正在单独复位过程中，则停止等待 */
    if (atomic_read(&g_mdmext_core_ctrl.dump_reset)) {
        dump_error("is int wait cp reset process,stop wait!\n");
        g_mdmext_core_ctrl.continue_wait_reset = false;
    }

    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_STOP_CP_WAIT, bsp_get_slice_value());
}

void dump_mdmext_update_reset_fail_count(u32 reset_result)
{
    if(DUMP_MDMEXT_RESET_SUCCESS == reset_result){
        dump_error("clear reset fail counter\n");
        g_dump_mdmext_reset_fail_count = 0;
    }
    if(DUMP_MDMEXT_RESET_FAIL == reset_result){
        g_dump_mdmext_reset_fail_count++;
        dump_error("update reset fail counter %d\n",g_dump_mdmext_reset_fail_count);
    }
}
s32 dump_mdmext_check_reset_fail(void)
{
    dump_error("g_dump_mdmext_reset_fail_count = %d\n",g_dump_mdmext_reset_fail_count);
    if(g_dump_mdmext_reset_fail_count >= DUMP_MDMEXT_RESET_FAIL_COUNT){
        return  BSP_ERROR;
    }
    return BSP_OK;
}
s32 dump_mdmext_check_reset_freq(u32 rdr_id)
{
    u32 diff = 0;

    if (g_dump_mdmext_reset_record.count % DUMP_MDMEXT_RESET_TIME_COUNT == 0 && g_dump_mdmext_reset_record.count != 0) {
        diff = (g_dump_mdmext_reset_record.reset_time[DUMP_MDMEXT_RESET_TIME_COUNT - 1] -
                g_dump_mdmext_reset_record.reset_time[0]);
        if (diff < (DUMP_MDMEXT_RESET_TIME_COUNT - 1) * DUMP_MDMEXT_RESET_TIME_SLICE) {
            dump_error("stop modem single reset\n ");
            dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_CHECK_RESET_FREQ, 1);
            return BSP_ERROR;
        }

        if (memset_s(&g_dump_mdmext_reset_record, sizeof(g_dump_mdmext_reset_record), 0,
                     sizeof(g_dump_mdmext_reset_record))) {
            bsp_debug("err\n");
        }
    }

    if (rdr_id != RDR_MODEM_CP_RESET_SIM_SWITCH_MOD_ID && rdr_id != RDR_MODEM_CP_RESET_USER_RESET_MOD_ID) {
        g_dump_mdmext_reset_record.reset_time[g_dump_mdmext_reset_record.count % DUMP_MDMEXT_RESET_TIME_COUNT] =
            bsp_get_slice_value();
        g_dump_mdmext_reset_record.count++;
    }
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_CHECK_RESET_FREQ, 0);

    return BSP_OK;
}

void dump_mdmext_show_reset_time(void)
{
    u32 i = 0;
    for (i = 0; i < sizeof(g_dump_mdmext_reset_record.reset_time) / sizeof(g_dump_mdmext_reset_record.reset_time[0]);
         i++) {
        dump_ok("count : %x,timestamp :0x%x\n", i, g_dump_mdmext_reset_record.reset_time[i]);
    }
}
void dump_mdmext_reset_last_rdr_modid(void)
{
    g_mdmext_core_ctrl.rdr_modid = 0;
}

void dump_mdmext_reset(u32 modid, u32 etype, u64 coreid)
{
    int ret;
    u32 count = 0;
    dump_error("[0x%x]enter 0x%x\n", bsp_get_slice_value(), modid);

    if (atomic_read(&g_mdmext_core_ctrl.reset_filter) && (modid == g_mdmext_core_ctrl.reset_filter_modid)) {
        dump_error("this modid is stub reset ops,return direct 0x%x\n", g_mdmext_core_ctrl.reset_filter_modid);
        return;
    }

    /* 单独复位频率检查 */
    if (BSP_ERROR == dump_mdmext_check_reset_freq(modid)) {
        dump_error("modem reset too frequently\n");
        dump_mdmext_show_reset_time();
        bsp_modem_power_off();
        bsp_modem_boot_poweroff();

        dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_CHECK_RESET_FREQ, 0);
        return;
    }
    if(BSP_ERROR == dump_mdmext_check_reset_fail()){
        dump_error("retry modem reset more than %d times\n",DUMP_MDMEXT_RESET_FAIL_COUNT);
        bsp_modem_power_off();
        bsp_modem_boot_poweroff();
        return;
    }
    /* debug info init */
    dump_mdmext_debug_init();

    dump_mdmext_uart_clear_recv_buf();

    ret = bsp_cp_reset();
    if (ret) {
        dump_error("cp reset failed !ret %d\n", ret);
        dump_mdmext_set_excflag(false);
        atomic_set(&g_mdmext_core_ctrl.dump_reset, 0);
        dump_mdmext_kernel_log_dump();
        dump_mdmext_update_reset_fail_count(DUMP_MDMEXT_RESET_FAIL);
        system_error(DRV_ERRNO_RESET_RETRY, 0, 0, NULL, 0);
        return;
    }

    /* 调试使用，如果当前不需要等待modem reset完成 */
    if (DUMP_NOWAIT_MODEM_RESET_DONE == g_mdmext_core_ctrl.wait_reset_done) {
        dump_error("modem reset no need to wait modem reset done\n");
        dump_mdmext_set_excflag(false);
        dump_base_info_init();
        return;
    }
    atomic_set(&g_mdmext_core_ctrl.dump_reset, 1);
    g_mdmext_core_ctrl.continue_wait_reset = true;
    count = g_mdmext_core_ctrl.modem_reset_timeout / 20;
    DUMP_MDMEXT_WAIT_DONE(g_mdmext_core_ctrl.continue_wait_reset, !bsp_reset_is_successful(20), count);

    /* 单独复位过程中B5000发生异常，停止等待，保存新的log */
    if (!g_mdmext_core_ctrl.continue_wait_reset) {
        dump_error("modem new exception happened,return wait!\n");
        atomic_set(&g_mdmext_core_ctrl.dump_reset, 0);
        dump_mdmext_area_reset();
        bsp_reset_set_dump_wait_state(1); /* 1表示提前异常退出 */
        return;
    }

    /*单独复位完成，清理上一次的rdr_id*/
    dump_mdmext_reset_last_rdr_modid();

    /* 单独复位成功 */
    if (bsp_reset_is_successful(10)) {
        dump_error("cp reset success!\n");
        atomic_set(&g_mdmext_core_ctrl.dump_reset, 0);
        dump_mdmext_set_excflag(false);
        dump_mdmext_area_reset();
        dump_base_info_init();
        dump_mdmext_update_reset_fail_count(DUMP_MDMEXT_RESET_SUCCESS);
    } else {
        dump_error("[0x%x] cp reset failed 0x%x !ret %d\n", bsp_get_slice_value(),
                   g_mdmext_core_ctrl.modem_reset_timeout, ret);
        dump_mdmext_set_excflag(false);
        atomic_set(&g_mdmext_core_ctrl.dump_reset, 0);
        dump_mdmext_kernel_log_dump();

        dump_mdmext_update_reset_fail_count(DUMP_MDMEXT_RESET_FAIL);
        system_error(DRV_ERRNO_RESET_RETRY, 0, 0, NULL, 0);
    }

    return;
}

u32 dump_match_special_rdr_id(u32 modid)
{
    u32 rdr_mod_id = RDR_MODEM_AP_DRV_MOD_ID;

    switch (modid) {
        case DRV_ERRNO_RESET_SIM_SWITCH:
            rdr_mod_id = RDR_MODEM_CP_RESET_SIM_SWITCH_MOD_ID;
            break;
        case DRV_ERRNO_RESET_3RD_MODEM:
            rdr_mod_id = RDR_MODEM_CP_RESET_3RD_MOD_ID;
            break;
        case DRV_ERRNO_RESET_REBOOT_REQ:
            rdr_mod_id = RDR_MODEM_CP_RESET_REBOOT_REQ_MOD_ID;
            break;
        case DRV_ERROR_USER_RESET:
            rdr_mod_id = RDR_MODEM_CP_RESET_USER_RESET_MOD_ID;
            break;
        case DRV_ERRNO_RST_FAIL:
            rdr_mod_id = RDR_MODEM_CP_RESET_FAIL_MOD_ID;
            break;
        case DRV_ERRNO_NOC_PHONE:
            rdr_mod_id = RDR_MODEM_NOC_MOD_ID;
            break;
        case NAS_REBOOT_MOD_ID_RILD:
            rdr_mod_id = RDR_MODEM_CP_RESET_RILD_MOD_ID;
            break;
        case DRV_ERRNO_RESET_RETRY:
            rdr_mod_id = RDR_MODEM_EXT_MODEM_RESET_RETRY_MOD_ID;
            break;

        default:
            rdr_mod_id = RDR_MODEM_AP_DRV_MOD_ID;
            break;
    }

    return rdr_mod_id;
}
struct rdr_exception_info_s* dump_mdmext_get_rdr_exception_info(u32 rdr_mod_id)
{
    u32 i ;
    struct rdr_exception_info_s* rdr_exception = NULL;
    for(i = 0; i < ARRAY_SIZE(g_modem_exc_info) ;i++){
        rdr_exception = &g_modem_exc_info[i];
        if(rdr_exception->e_modid == rdr_mod_id){
            return rdr_exception;
        }
    }
    return NULL;
}

void system_error(u32 mod_id, u32 arg1, u32 arg2, char *data, u32 length)
{
    u32 rdr_mod_id = dump_match_special_rdr_id(mod_id);
    static u32 modid;
    struct rdr_exception_info_s* rdr_exception = NULL;
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_ENTER_SYSTEM_ERROR, mod_id);
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_ENTER_SYSTEM_ERROR, rdr_mod_id);
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_ENTER_SYSTEM_ERROR, bsp_get_slice_value());
    rdr_exception = dump_mdmext_get_rdr_exception_info(rdr_mod_id);
    if (rdr_exception != NULL){
        dump_mdmext_save_rdr_baseinfo(mod_id,rdr_exception->e_desc,strlen(rdr_exception->e_desc));
    }
    if (false == g_mdmext_core_ctrl.initFlag) {
        dump_error("dump init fail reboot all system\n");
        dump_mdmext_set_excflag(true);
        dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_CALL_RDR_SYSTEM_ERROR, RDR_MODEM_AP_MOD_ID);
        rdr_system_error(RDR_MODEM_AP_MOD_ID, 0, 0);
        return;
    }
    dump_error("[0x%x]mod_id=0x%x arg1=0x%x arg2=0x%x  len=0x%x\n", bsp_get_slice_value(), mod_id, arg1, arg2, length);
    /* 如果已发生异常，无须再次异常处理 */
    if (atomic_read(&g_mdmext_core_ctrl.excFlag)) {
        dump_error("modem has error ,skip this exception and last exception modid 0x%x\n", mod_id);
        return;
    }

    modid = mod_id;
    dump_mdmext_set_excflag(true);
    show_stack(current, NULL);
    /* AT+TOMODE=3和切卡执行的Modem单独复位 */
    if (RDR_MODEM_CP_RESET_SIM_SWITCH_MOD_ID == rdr_mod_id || RDR_MODEM_CP_RESET_USER_RESET_MOD_ID == rdr_mod_id) {
        dump_error("rdr mod id no need to save log,prepare to reboot modem\n");
    } else {
        dump_save_base_info(mod_id, arg1, arg2, data, length);
        dump_save_usr_data(data, length);
    }
    g_mdmext_core_ctrl.rdr_modid = rdr_mod_id;
    g_mdmext_core_ctrl.arg1 = arg1;
    g_mdmext_core_ctrl.arg2 = arg2;

    osl_sem_up(&g_mdmext_core_ctrl.task_sem);
    return;
}

dump_mdmext_core_ctrl_info_s *dump_get_rdr_info(void)
{
    return &g_mdmext_core_ctrl;
}
bool dump_mdmext_check_save_done(u32 modid)
{
    char file_name[128] = {0};
    unsigned long old_fs;


    if(g_mdmext_core_ctrl.dump_done != NULL && atomic_read(&g_mdmext_core_ctrl.dump_callback) && (g_mdmext_core_ctrl.rdr_modid == modid)) {
        if (0 > snprintf_s(file_name, sizeof(file_name), sizeof(file_name) - 1, "%s%s", g_mdmext_core_ctrl.log_path,
                           MODEM_SAVE_FLAG)) {
            dump_error("snprintf_s err!\n");
        }

        old_fs = get_fs();
        set_fs((mm_segment_t)KERNEL_DS);

        if (!sys_access(file_name, 0)){
            set_fs(old_fs);
            dump_error("cp_done exist\n");
            return true;
        } else {
            set_fs(old_fs);
            return false;
        }
    }
    return false;
}

s32 dump_mdmext_core_task(void *arg)
{
    int ret;
    int time_out = 3000;
    char*  path = g_mdmext_core_ctrl.log_path;

    while (!kthread_should_stop()) {
        osl_sem_down(&g_mdmext_core_ctrl.task_sem);

        dump_error("enter core task modid :0x%x\n", g_mdmext_core_ctrl.rdr_modid);
        dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_ENTER_EXC_TASK, g_mdmext_core_ctrl.rdr_modid);
        dump_mdmext_save_boot_log();
        switch (g_mdmext_core_ctrl.rdr_modid) {
            /* A侧正常重启modem 流程，不保存log，No need to wakeup core task */
            case RDR_MODEM_CP_RESET_SIM_SWITCH_MOD_ID:
            case RDR_MODEM_CP_RESET_USER_RESET_MOD_ID:
                dump_error("enter reboot modem prepare\n");
                ret = dump_mdmext_notify_modem(ENUM_DUMP_MDMEXT_PCIE_PHONE_NORMAL_RESET);
                if (ret) {
                    dump_error("notify modem failed , ret %d!\n", ret);
                }
                (void)rdr_system_error(g_mdmext_core_ctrl.rdr_modid, g_mdmext_core_ctrl.arg1, g_mdmext_core_ctrl.arg2);
                break;
            default:
                /* 记录异常到fastboot agent，用于处理modem侧异常检测 */
                (void)dump_mdmext_fastboot_agent_set_reset_flag(DUMP_MDMEXT_EXC_STATE);
                /* 调用kernel agent接口通知modem，该接口内部决策是否通知modem */
                ret = dump_mdmext_notify_modem(ENUM_DUMP_MDMEXT_PCIE_PHONE_EXC);
                (void)rdr_system_error(g_mdmext_core_ctrl.rdr_modid, g_mdmext_core_ctrl.arg1, g_mdmext_core_ctrl.arg2);
                if (ret) {
                    dump_error("notify modem failed , ret %d!\n", ret);
                    /*等待60s，如果60s对端日志未保存完成，直接进行callbackdone操作，防止callback超时*/
                    DUMP_MDMEXT_WAIT_DONE(1,(false == dump_mdmext_check_save_done(g_mdmext_core_ctrl.rdr_modid)),time_out);
                    if(dump_mdmext_check_save_done(g_mdmext_core_ctrl.rdr_modid) == false) {
                        dump_error("backup log path is %s\n",g_mdmext_core_ctrl.log_path);
                        /* 保存备份的dump数据 */
                        if(strlen(path) != 0){
                            dump_mdmext_save_backup_mntn(path);
                            dump_mdmext_kernel_log_dump();
                            dump_mdmext_save_kernel_log(path);
                        } else {
                            dump_error("log path not ready\n");
                        }
                        dump_mdmext_save_finished();
                    } else {
                        dump_mdmext_kernel_log_dump();
                        dump_mdmext_save_kernel_log(path);
                        dump_error("log has save done \n");
                    }
                }
                break;
        }

        dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_CALL_RDR_SYSTEM_ERROR, g_mdmext_core_ctrl.rdr_modid);
    }
    return -1;
}

s32 dump_mdmext_save_task(void *arg)
{
    char file_name[128] = {0};

    while (!kthread_should_stop()) {
        osl_sem_down(&g_mdmext_core_ctrl.save_task_sem);

        if (memset_s(file_name, sizeof(file_name), 0, sizeof(file_name))) {
        }

        /* create save done flag */
        /* 如果reset过程中，则使用reset之前的callback进行处理 */
        if (atomic_read(&g_mdmext_core_ctrl.dump_reset) || atomic_read(&g_mdmext_core_ctrl.dump_callback)) {
            if (0 > snprintf_s(file_name, sizeof(file_name), sizeof(file_name) - 1, "%s%s", g_mdmext_core_ctrl.log_path,
                               MODEM_SAVE_FLAG)) {
                dump_error("snprintf_s err!\n");
            }
            (void)dump_mdmext_create_file(file_name);
        }

        /* notify rdr callback done */
        dump_mdmext_callback_done();
    }
    return -1;
}

int dump_mdmext_core_init(void)
{
    u32 i = 0;
    struct device_node *dev = NULL;
    u32 timeout = 0;
    struct rdr_module_ops_pub soc_ops = {
        .ops_dump = NULL,
        .ops_reset = NULL
    };
    struct rdr_register_module_result soc_rst = {
        .log_addr = 0,
        .log_len = 0,
        .nve = 0
    };
    /* modem noc exception, masterid --0x12--pcie0,
    targetflow--0xffff--not care , bus--0---ERRBUS_SYS_CONFIG*/
    struct noc_err_para_s noc_err_vl = {
        .masterid = 0x12,
        .targetflow = 0xffff,
        .bus = NOC_ERRBUS_SYS_CONFIG
    };
    /* create mdmext core proc task */
    osl_sem_init(0, &g_mdmext_core_ctrl.task_sem);
    if (osl_task_init("mdmext_dump_core", 97, 0x2000, (OSL_TASK_FUNC)dump_mdmext_core_task, NULL,
                      &g_mdmext_core_ctrl.task_id)) {
        dump_error("creat kernel_dump_mdmext task error!\n");
        return -1;
    }

    /* create mdmext save proc task */
    osl_sem_init(0, &g_mdmext_core_ctrl.save_task_sem);
    if (osl_task_init("mdmext_dump_save", 97, 0x2000, (OSL_TASK_FUNC)dump_mdmext_save_task, NULL,
                      &g_mdmext_core_ctrl.save_task_id)) {
        dump_error("creat mdmext_dump_save task error!\n");
        return -1;
    }

    /* reg exception info */
    for (i = 0; i < sizeof(g_modem_exc_info) / sizeof(struct rdr_exception_info_s); i++) {
        (void)rdr_register_exception(&g_modem_exc_info[i]);
    }

    /* reg exception ops */
    soc_ops.ops_dump = (pfn_dump)dump_mdmext_callback;
    soc_ops.ops_reset = (pfn_reset)dump_mdmext_reset;

    if (rdr_register_module_ops(RDR_CP, &soc_ops, &(soc_rst)) != 0) {
        dump_error("rdr_register_module_ops failed \n");
        return -1;
    }

    dump_error("bbox addr :0x%llx,length :0x%x,nve :0x%llx\n", soc_rst.log_addr, soc_rst.log_len, soc_rst.nve);
    (void)dump_mdmext_area_init(soc_rst.log_addr, soc_rst.log_len);

    if (dump_mdmext_filed_init()) {
        dump_error("dump field init failed!\n");
    }
    noc_modid_register(noc_err_vl, RDR_MODEM_NOC_MOD_ID);

    dev = of_find_compatible_node(NULL, NULL, "hisilicon,mdmext_dump_modem_reset_timeout");
    if (NULL == dev) {
        dump_error("dump modem reset timeout node no find!\n");
        g_mdmext_core_ctrl.modem_reset_timeout = RDR_MODEM_CP_RESET_TIMEOUT;
    }

    /* 读取timeout信息 */
    if (NULL != dev && of_property_read_u32(dev, "timeout", &timeout)) {
        dump_error("fail read modem reset timeout node !\n");
        g_mdmext_core_ctrl.modem_reset_timeout = RDR_MODEM_CP_RESET_TIMEOUT;
    }

    g_mdmext_core_ctrl.modem_reset_timeout = timeout > RDR_MODEM_CP_RESET_TIMEOUT ? timeout
                                                                                    : RDR_MODEM_CP_RESET_TIMEOUT;

    g_mdmext_core_ctrl.initFlag = true;
    dump_error(" ok! modem reset time 0x%x\n", g_mdmext_core_ctrl.modem_reset_timeout);

    return 0;
}
int bsp_dump_init(void)
{
    void *addr = NULL;
    dump_mdmext_boot_check();

    dump_mdmext_uart_init();
    dump_mdmext_boot_log_init();
    /* kernel agent init */
    (void)dump_mdmext_core_init();
#if (defined(CONFIG_HISI_BALONG_MODEM_MODULE) && defined(CONFIG_MODEM_FULL_DUMP))
    (void)dump_mdmext_ko_dump_init();
#endif

    /* debug info init */
    dump_mdmext_debug_init();

    /* base info init */
    (void)dump_base_info_init();

    /* fastboot agent init */
    (void)dump_mdmext_fastboot_agent_init();

    /* kernel pcie init */
    (void)dump_mdmext_pcie_comm_init();

    /* kernel agent init */
    (void)dump_mdmext_kernel_agent_init();

    /* dump log compress init */
#ifdef CONFIG_MODEM_FULL_DUMP
    (void)dump_mdmext_logzip_init();
#endif
    /* reg user data space */
    addr = bsp_dump_register_field(DUMP_MODEMAP_USER_DATA, "USER_DATA",DUMP_MDMEXT_USER_DATA_SIZE, 0);
    if (NULL == addr) {
        dump_error("fail to get mdmap user data field addr\n");
    }
    /* pstore init */
    (void)dump_mdmext_pstore_dump_init();
    dump_error(" ok\n");
    return 0;
}

#ifndef CONFIG_HISI_BALONG_MODEM_MODULE
module_init(bsp_dump_init);
#endif
