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
#include <osl_list.h>
#include <osl_sem.h>
#include <osl_thread.h>
#include <osl_malloc.h>
#include <osl_irq.h>
#include <securec.h>
#include <linux/kthread.h>
#include <linux/gpio.h>
#include <linux/gpio-fan.h>
#include <linux/of_gpio.h>
#include <linux/atomic.h>
#include "../../adrv/adrv.h"
#include <bsp_pcie.h>
#include <bsp_slice.h>
#include <bsp_pmu.h>
#include <bsp_pmu_gpio.h>
#include <bsp_reset.h>
#include "dump_mdmext_area.h"
#include "dump_mdmext_kernel_agent.h"
#include "dump_mdmext_fastboot_agent.h"
#include "dump_mdmext_pcie_comm.h"
#include "dump_mdmext_comm.h"
#include "dump_mdmext_core.h"
#include "dump_mdmext_debug.h"
#include "dump_mdmext_logzip.h"
#include "dump_mdmext_boot_log.h"
#include "dump_mdmext_uart_escape.h"

#undef THIS_MODU
#define THIS_MODU mod_dump
struct dump_mdmext_kernel_agent_ctrl_info_s g_dump_mdmext_kernel_agent_ctrl;

struct dump_mdmext_kernel_agent_exc_table_info_s g_dump_mdmext_exc_table[] = {
    /* modem lr 异常 */
    { RDR_CP, CP_S_EXCEPTION, RDR_MODEM_CP_MOD_ID_START, RDR_MODEM_CP_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_MOD_ID) },
    { RDR_CP, CP_S_DRV_EXC, RDR_MODEM_CP_DRV_MOD_ID_START, RDR_MODEM_CP_DRV_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_DRV_MOD_ID) },
    { RDR_CP, CP_S_PAM_EXC, RDR_MODEM_CP_OSA_MOD_ID_START, RDR_MODEM_CP_OSA_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_OSA_MOD_ID) },
    { RDR_CP, CP_S_PAM_EXC, RDR_MODEM_CP_OAM_MOD_ID_START, RDR_MODEM_CP_OAM_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_OAM_MOD_ID) },
    { RDR_CP, CP_S_GUAS_EXC, RDR_MODEM_CP_GUL2_MOD_ID_START, RDR_MODEM_CP_GUL2_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_GUL2_MOD_ID) },
    { RDR_CP, CP_S_CTTF_EXC, RDR_MODEM_CP_CTTF_MOD_ID_START, RDR_MODEM_CP_CTTF_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_CTTF_MOD_ID) },
    { RDR_CP, CP_S_GUAS_EXC, RDR_MODEM_CP_GUWAS_MOD_ID_START, RDR_MODEM_CP_GUWAS_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_GUWAS_MOD_ID) },
    { RDR_CP, CP_S_CAS_CPROC_EXC, RDR_MODEM_CP_CAS_MOD_ID_START, RDR_MODEM_CP_CAS_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_CAS_MOD_ID) },
    { RDR_CP, CP_S_CAS_CPROC_EXC, RDR_MODEM_CP_CPROC_MOD_ID_START, RDR_MODEM_CP_CPROC_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_CPROC_MOD_ID) },
    { RDR_CP, CP_S_GUAS_EXC, RDR_MODEM_CP_GUGAS_MOD_ID_START, RDR_MODEM_CP_GUGAS_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_GUGAS_MOD_ID) },
    { RDR_CP, CP_S_GUCNAS_EXC, RDR_MODEM_CP_GUCNAS_MOD_ID_START, RDR_MODEM_CP_GUCNAS_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_GUCNAS_MOD_ID) },
    { RDR_CP, CP_S_GUDSP_EXC, RDR_MODEM_CP_GUDSP_MOD_ID_START, RDR_MODEM_CP_GUDSP_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_GUDSP_MOD_ID) },
    { RDR_CP, CP_S_GUDSP_EXC, RDR_MODEM_CP_EASYRF_MOD_ID_START, RDR_MODEM_CP_EASYRF_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_EASYRF_MOD_ID) },
    { RDR_CP, CP_S_TLPS_EXC, RDR_MODEM_CP_LPS_MOD_ID_START, RDR_MODEM_CP_LPS_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_LPS_MOD_ID) },
    { RDR_CP, CP_S_TLDSP_EXC, RDR_MODEM_CP_TLDSP_MOD_ID_START, RDR_MODEM_CP_TLDSP_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_TLDSP_MOD_ID) },
    { RDR_CP, CP_S_CPHY_EXC, RDR_MODEM_CP_CPHY_MOD_ID_START, RDR_MODEM_CP_CPHY_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_CPHY_MOD_ID) },
    { RDR_CP, CP_S_EXCEPTION, RDR_MODEM_CP_IMS_MOD_ID_START, RDR_MODEM_CP_IMS_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_CP_IMS_MOD_ID) },
    /* modem nr 异常 */
    { RDR_CP, CP_S_EXCEPTION, RDR_MODEM_NR_MOD_ID_START, RDR_MODEM_NR_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_NR_MOD_ID) },
    /* modem kernel 异常 */
    { RDR_CP, CP_S_DRV_EXC, RDR_MODEM_KERNEL_MOD_ID_START, RDR_MODEM_KERNEL_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_KERNEL_EXC_MOD_ID) },
    /* modem teeos 异常 */
    { RDR_CP, CP_S_DRV_EXC, RDR_MODEM_TEEOS_MOD_ID_START, RDR_MODEM_TEEOS_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_TEEOS_MOD_ID) },
    /* modem M3 异常 */
    { RDR_CP, CP_S_DRV_EXC, RDR_MODEM_LPM3_MOD_ID_START, RDR_MODEM_LPM3_MOD_ID_END,
      DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_LPM3_MOD_ID) },
    /* 以下为特殊场景配置 */
    /* B5000 pmu异常复位 */
    { RDR_CP, CP_S_EXCEPTION, 0, 0, DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_KERNEL_PMU_MOD_ID) },
    /* PCIE 进入低功耗 */
    { RDR_CP, CP_S_EXCEPTION, 0, 0, DUMP_MDMEXT_EXC_TYPE(RDR_MODEM_PCIE_LOWPOWER_MOD_ID) },
};

static u8 *dump_mdmext_kernel_agent_modid_trans(u32 *modid)
{
    u32 i = 0;

    for (i = 0; i < sizeof(g_dump_mdmext_exc_table) / sizeof(g_dump_mdmext_exc_table[0]); i++) {
        if (*modid >= g_dump_mdmext_exc_table[i].src_modid_start &&
            *modid <= g_dump_mdmext_exc_table[i].src_modid_end) {
            *modid = g_dump_mdmext_exc_table[i].exc_info.exc_modid;
            return g_dump_mdmext_exc_table[i].exc_info.exc_name;
        }
    }
    *modid = RDR_MODEM_CP_MOD_ID;
    return "undef";
}

static void dump_mdmext_kernel_agent_exc_handle(void *arg)
{
    struct dump_mdmext_kernel_agent_exc_info_s exc_info;
    u32 modid = 0;

    if (memcpy_s(&exc_info, sizeof(struct dump_mdmext_kernel_agent_exc_info_s), arg, sizeof(exc_info))) {
        bsp_debug("er\n");
    }

    modid = exc_info.modid;
    dump_error("[0x%x] [%s]enter exc handle ,modid 0x%x,arg1 0x%x,arg2 0x%x,slize [0x%x]\n", bsp_get_slice_value(),
               dump_mdmext_kernel_agent_modid_trans(&modid), exc_info.modid, exc_info.arg1, exc_info.arg2,
               exc_info.slice);

    /* 记录异常 */
    dump_mdmext_set_excflag(true);

    /* 记录modem异常 */
    g_dump_mdmext_kernel_agent_ctrl.modemExcState = true;

    /* 如果当前处于等待单独复位状态，则停止等待，确保本地log能保存完成 */
    dump_mdmext_stop_cp_reset_wait();

    /* 调用异常接口通知rdr处理异常 */
    rdr_system_error(modid, exc_info.arg1, exc_info.arg2);
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_CALL_RDR_SYSTEM_ERROR, modid);

    return;
}

static void dump_mdmext_kernel_agent_save_end(void *arg)
{
    dump_error("callback finished! slice 0x%x\n", bsp_get_slice_value());

    /* modem异常处理完成 */
    g_dump_mdmext_kernel_agent_ctrl.modemExcState = false;
#ifdef CONFIG_MODEM_FULL_DUMP
    dump_trigger_compress(g_dump_mdmext_kernel_agent_ctrl.log_path, sizeof(g_dump_mdmext_kernel_agent_ctrl.log_path),
                          &g_dump_mdmext_kernel_agent_ctrl.datainfo);
#else
    dump_mdmext_save_finished();
#endif
}

static void dump_mdmext_kernel_agent_path_ready(void *arg)
{
    struct dump_mdmext_log_info_s reqinfo = {
        0,
    };
    u32 ret = 0;
    dump_mdmext_core_ctrl_info_s *rdr_info = dump_get_rdr_info();

    dump_error("slice 0x%x\n", bsp_get_slice_value());

    ret |= (u32)memcpy_s(&reqinfo, sizeof(struct dump_mdmext_log_info_s), arg, sizeof(reqinfo));

    ret |= (u32)memset_s(g_dump_mdmext_kernel_agent_ctrl.log_path, RDR_DUMP_FILE_PATH_LEN, 0,
                    sizeof(g_dump_mdmext_kernel_agent_ctrl.log_path));
    if (atomic_read(&rdr_info->dump_callback)) /* 检查dump callback已ok */
    {
        reqinfo.isPathReady = true;
        reqinfo.magic = DUMP_MDMEXT_FILE_LOGINFO_MAGIC;
        ret |= (u32)memcpy_s(g_dump_mdmext_kernel_agent_ctrl.log_path, RDR_DUMP_FILE_PATH_LEN, rdr_info->log_path,
                        (strlen(rdr_info->log_path) + 1));
        dump_error("save log start,total %d file log path:%s!\n", reqinfo.total_file_num,
                   g_dump_mdmext_kernel_agent_ctrl.log_path);
    } else {
        reqinfo.isPathReady = false;
        reqinfo.magic = DUMP_MDMEXT_FILE_LOGINFO_MAGIC;
        ret |= (u32)memcpy_s(g_dump_mdmext_kernel_agent_ctrl.log_path, RDR_DUMP_FILE_PATH_LEN, MODEM_EXC_PATH,
                        sizeof(MODEM_EXC_PATH));
    }
    if (0 != ret) {
        bsp_debug("er\n");
    }
    ret = (u32)dump_mdmext_send_pcie_msg(ENUM_DUMP_MDMEXT_PCIE_FILE_PATH_READY_CNF, sizeof(reqinfo), &reqinfo, false);
    if (ret)
        dump_error("send cnf failed!\n");

    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_CHECK_PATH, ret);
    return;
}


s32 dump_mdmext_kernel_save_task(void *arg)
{
    char file_name[128] = {0};
    struct dump_mdmext_dma_rc_addr_info_s addr_info;
    struct dump_mdmext_file_save_info_s *datainfo = NULL;
    struct dump_mdmext_file_save_cnf_s cnfinfo;
    int ret;

    while (!kthread_should_stop()) {
        osl_sem_down(&g_dump_mdmext_kernel_agent_ctrl.task_sem);

        datainfo = (struct dump_mdmext_file_save_info_s *)&g_dump_mdmext_kernel_agent_ctrl.datainfo;
        /* 获取dma rc地址 */
        ret = dump_mdmext_get_dma_rc_addr(&addr_info);
        if (ret) {
            dump_error("get dump dma rc addr error!\n");
            goto save_finished;
        }

        if (0 > snprintf_s(file_name, sizeof(file_name), sizeof(file_name) - 1, "%s%s",
                           g_dump_mdmext_kernel_agent_ctrl.log_path, datainfo->filename)) {
            bsp_debug("er\n");
        }

        if (DUMP_MDMEXT_FILE_LINK_MAGIC == datainfo->linkmagic && g_dump_mdmext_kernel_agent_ctrl.log_linkup) { /* 需要进行拼包 */
            datainfo->isAppend = true;
            if (0 > snprintf_s(file_name, sizeof(file_name), sizeof(file_name) - 1, "%s%s",
                               g_dump_mdmext_kernel_agent_ctrl.log_path, datainfo->dstfilename)) {
                dump_error("snprintf_s err!\n");
            }
            if (1 == datainfo->packetnum) { /* 写入头部 */
                dump_error("%s save start[link],dst file %s, 0x%x\n", datainfo->filename, datainfo->dstfilename,
                           bsp_get_slice_value());
                (void)dump_mdmext_save_file(file_name, datainfo, sizeof(*datainfo), -1, true);
            }
        } else { /* 不进行拼包 */
            if (0 > snprintf_s(file_name, sizeof(file_name), sizeof(file_name) - 1, "%s%s",
                               g_dump_mdmext_kernel_agent_ctrl.log_path, datainfo->filename)) {
                dump_error("snprintf_s err!\n");
            }
            if (1 == datainfo->packetnum) { /* 第一包数据 */
                dump_error("%s save start  0x%x\n", datainfo->filename, bsp_get_slice_value());
                datainfo->isAppend = false;
            } else {
                datainfo->isAppend = true;
            }
        }

        ret = dump_mdmext_save_file(file_name, addr_info.vaddr, datainfo->realLength, datainfo->maxLength,
                                    datainfo->isAppend);
        if (ret) {
            dump_error("%s  %d packet,dst file %s,save [error] err_code :%d!\n", datainfo->filename,
                       datainfo->packetnum, datainfo->dstfilename, ret);
            if (memset_s(datainfo, sizeof(*datainfo), 0, sizeof(struct dump_mdmext_file_save_info_s))) {
                bsp_debug("er\n");
            }
        }

        if (datainfo->packetnum == datainfo->totalpacket) { /* 最后一包数据 */
            dump_error("%s save finished,dst file %s,total %d packet! length :0x%x,slice :0x%x\n", datainfo->filename,
                       datainfo->dstfilename, datainfo->totalpacket, datainfo->filelength, bsp_get_slice_value());
        } else { /* 不是最后一包数据 */
            dump_error("%s  %d packet save [done] ,dst file %s,size :0x%x ,slice :0x%x!\n", datainfo->filename,
                       datainfo->packetnum, datainfo->dstfilename, datainfo->realLength, bsp_get_slice_value());
        }

    save_finished:
        if (memset_s(&cnfinfo, sizeof(cnfinfo), 0, sizeof(cnfinfo))) {
            bsp_debug("er\n");
        }
        cnfinfo.magic = DUMP_MDMEXT_FILE_TRANS_CNF_MAGIC;
        if (memcpy_s(cnfinfo.filename, sizeof(cnfinfo.filename), datainfo->filename, sizeof(datainfo->filename))) {
            bsp_debug("er\n");
        }
        cnfinfo.ret = ret;
        ret = dump_mdmext_send_pcie_msg(ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_DONE, sizeof(cnfinfo), &cnfinfo, false);
        if (ret) {
            dump_error("pcie send failed %d\n", ret);
            continue;
        }
    }
    return -1;
}
static void dump_mdmext_kernel_agent_log_save(void *arg)
{
    /* 读取文件数据信息 */
    if (memcpy_s(&g_dump_mdmext_kernel_agent_ctrl.datainfo, sizeof(struct dump_mdmext_file_save_info_s), arg,
                 sizeof(g_dump_mdmext_kernel_agent_ctrl.datainfo))) {
        bsp_debug("er\n");
    }
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_KERNEL_SAVE_LOG_END, bsp_get_slice_value());
    osl_sem_up(&g_dump_mdmext_kernel_agent_ctrl.task_sem);
}

static void dump_mdmext_kernel_agent_dma_rc_addr(void *arg)
{
    int ret = 0;
    struct dump_mdmext_pcie_rc_dma_addr_info_s dma_ddr_info;
    struct dump_mdmext_dma_rc_addr_info_s addr_info;

    UNUSED(arg);

    dma_ddr_info.magic1[0] = DUMP_MDMEXT_RC_DMA_MAGIC1;
    dma_ddr_info.magic1[1] = DUMP_MDMEXT_RC_DMA_MAGIC1;
    dma_ddr_info.magic2[0] = DUMP_MDMEXT_RC_DMA_MAGIC2;
    dma_ddr_info.magic2[1] = DUMP_MDMEXT_RC_DMA_MAGIC2;
    ret = dump_mdmext_get_dma_rc_addr(&addr_info);
    if (ret) {
        dump_error("get rc dma addr error!\n");
        return;
    }
    dma_ddr_info.dma_addr = addr_info.paddr;
    dma_ddr_info.dma_length = addr_info.len;

    ret = dump_mdmext_send_pcie_msg(ENUM_DUMP_MDMEXT_PCIE_DMA_DST_ADDR_INFO, sizeof(dma_ddr_info), &dma_ddr_info,
                                    false);
    if (ret) {
        dump_error("send pcie msg error!\n");
        return;
    }
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_GER_DMA_RC_ADDR, bsp_get_slice_value());
}

irqreturn_t dump_mdmext_gpio_exc_proc(int irq, void *data)
{
    dump_mdmext_core_ctrl_info_s *rdr_info = dump_get_rdr_info();
    /* 如果前面异常通知已到或者已经callback处理，此次为后续log发送pcie异常 */
    if (g_dump_mdmext_kernel_agent_ctrl.modemExcState || atomic_read(&rdr_info->dump_callback)) {
        dump_error("pcie or modem acore enter exception,gpio exc handle slice 0x%x\n", bsp_get_slice_value());
        if( false == dump_mdmext_uart_support_espase()) {
            /* 首先通知rdr callback done，防止在上一次异常处理过程中，无callbackdone 导致rdr超时等待 */
            dump_mdmext_callback_done();
        }

        g_dump_mdmext_kernel_agent_ctrl.modemExcState = false;

        /* 记录异常 */
        dump_mdmext_set_excflag(true);
    } else if (bsp_pcie_rc_vote_lock(PCIE_USER_DUMP, PCIE_WAKEUP_TRY)) /* try lock 失败，此时pcie低功耗状态 */
    {
        g_dump_mdmext_kernel_agent_ctrl.modemExcState = true;
        dump_error("pcie try lock fail,pcie enter lowpower state, slice 0x%x\n", bsp_get_slice_value());
        rdr_system_error(RDR_MODEM_PCIE_LOWPOWER_MOD_ID, 0, 0);
    } else /* 其他场景类型，暂定认为pcie进入低功耗 */
    {
        g_dump_mdmext_kernel_agent_ctrl.modemExcState = true;
        dump_error("pcie enter lowpower state, slice 0x%x\n", bsp_get_slice_value());
        rdr_system_error(RDR_MODEM_PCIE_LOWPOWER_MOD_ID, 0, 0);
    }

    return IRQ_HANDLED;
}

void dump_mdmext_kernel_clear_excflag(void)
{
    g_dump_mdmext_kernel_agent_ctrl.modemExcState = false;
}
void dump_mdmext_kernel_set_link_flag(bool flag)
{
    dump_error("enter here!\n");
    g_dump_mdmext_kernel_agent_ctrl.log_linkup = flag;
}

bool dump_mdmext_kernel_get_link_flag(void)
{
    dump_error("enter here!\n");
    return g_dump_mdmext_kernel_agent_ctrl.log_linkup;
}

void dump_mdmext_kernel_set_compress_flag(bool flag)
{
    dump_error("enter here!\n");
    g_dump_mdmext_kernel_agent_ctrl.log_compress = flag;
}

int dump_mdmext_gpio_init(void)
{
    int ret = 0;
    struct device_node *dev = NULL;
    u32 gpio_num = 0;

    dev = of_find_compatible_node(NULL, NULL, "hisilicon,mdmext_dump_gpio");
    if (NULL == dev) {
        dump_error("dump gpio dts node no find!\n");
        return -1;
    }

    /* 读取ap2modem信息 */
    if (of_property_read_u32(dev, "ap2modem", &gpio_num)) {
        gpio_num = 0;
        dump_error("fail to read gpio ap2modem !\n");
    }
    g_dump_mdmext_kernel_agent_ctrl.gpio_ap2modem = gpio_num;

    /* 读取modem2ap信息 */
    if (of_property_read_u32(dev, "modem2ap", &gpio_num)) {
        gpio_num = 0;
        dump_error("fail to read gpio modem2ap !\n");
        return -1;
    }
    g_dump_mdmext_kernel_agent_ctrl.gpio_modem2ap = gpio_num;

    dump_error("ap2modem :0x%x,modem2ap :0x%x\n", g_dump_mdmext_kernel_agent_ctrl.gpio_ap2modem,
               g_dump_mdmext_kernel_agent_ctrl.gpio_modem2ap);

    ret = gpio_request(g_dump_mdmext_kernel_agent_ctrl.gpio_modem2ap, "dump_gpio2ap");
    if (ret) {
        dump_error("gpio request failed, ret %d. \n", ret);
        return -1;
    }

    ret = gpio_direction_input(g_dump_mdmext_kernel_agent_ctrl.gpio_modem2ap);
    if (ret) {
        dump_error("gpio_direction_input failed, ret %d. \n", ret);
        gpio_free(g_dump_mdmext_kernel_agent_ctrl.gpio_modem2ap);
        return -1;
    }

    ret = request_threaded_irq(gpio_to_irq(g_dump_mdmext_kernel_agent_ctrl.gpio_modem2ap), dump_mdmext_gpio_exc_proc,
                               NULL, IRQF_TRIGGER_RISING, "dump_gpio2ap", NULL);
    if (ret) {
        dump_error("request interrupt failed, ret %d. \n", ret);
        gpio_free(g_dump_mdmext_kernel_agent_ctrl.gpio_modem2ap);
        return -1;
    }

    dump_error("ok!\n");
    return 0;
}
int dump_mdmext_notify_modem_through_gpio(void)
{
    int ret;
    /* 如果属于 modem异常，则不需要再次通知 */
    if (g_dump_mdmext_kernel_agent_ctrl.modemExcState) {
        dump_error("modem exception no need to notify again!\n");
        return 0;
    }
    if (!g_dump_mdmext_kernel_agent_ctrl.gpio_ap2modem) {
        dump_error("gpio num get failed!\n");
        return -1;
    }

    ret = gpio_request(g_dump_mdmext_kernel_agent_ctrl.gpio_ap2modem, "dump_gpio2modem");
    if (ret) {
        dump_error("gpio request failed, ret %d. \n", ret);
        return -1;
    }
    /* first gpio low */
    ret = gpio_direction_output(g_dump_mdmext_kernel_agent_ctrl.gpio_ap2modem, 0);
    if (ret) {
        dump_error("fail to set GPIO<%u> to 0. \n", g_dump_mdmext_kernel_agent_ctrl.gpio_ap2modem);
    }
    /* then gpio high */
    ret = gpio_direction_output(g_dump_mdmext_kernel_agent_ctrl.gpio_ap2modem, 1);
    if (ret) {
        dump_error("fail to set GPIO<%u> to 1. \n", g_dump_mdmext_kernel_agent_ctrl.gpio_ap2modem);
    }
    dump_error("notify modem through gpio success! 0x%x\n", bsp_get_slice_value());
    gpio_free(g_dump_mdmext_kernel_agent_ctrl.gpio_ap2modem);

    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_NOTIFY_B_BY_GPIO, g_dump_mdmext_kernel_agent_ctrl.gpio_ap2modem);
    return ret;
}

/* 该接口只能任务上下文使用 */
int dump_mdmext_notify_modem(u32 msgtype)
{
    int ret;
    struct dump_mdmext_kernel_agent_exc_info_s exc_info;

    /* 如果属于 modem异常，则不需要再次通知 */
    if (g_dump_mdmext_kernel_agent_ctrl.modemExcState) {
        dump_error("modem exception no need to notify again!\n");
        return 0;
    }

    /* 唤醒pcie */
    dump_error("pcie wakeup start [0x%x]\n", bsp_get_slice_value());
        ret = bsp_pcie_rc_vote_lock_timeout(PCIE_USER_DUMP, msecs_to_jiffies(DUMP_MDMEXT_PCIE_VOTE_TIME));
    dump_error("pcie wakeup end   [0x%x]\n", bsp_get_slice_value());
    if (ret) {
        dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_PCIE_LOCK_FAIL, ret);
        dump_error("vote pcie wakeup failed,%d\n", ret);
        goto dump_gpio;
    }
    exc_info.modid = 0;
    exc_info.arg1 = 0;
    exc_info.arg2 = 0;
    exc_info.slice = bsp_get_slice_value();
    ret = dump_mdmext_send_pcie_msg(msgtype, sizeof(exc_info), &exc_info, true);
    if (!ret) {
        dump_error("notify %s success! [0x%x]\n", dump_mdmext_pcie_msg_type(msgtype), bsp_get_slice_value());
        return ret;
    }

dump_gpio: /* 如果pcie唤醒失败，或者pcie中断发送失败，则一直持票，阻止睡眠 */
    dump_error("use pcie msi notify phone fail!output gpio to 1\n");

    (void)dump_mdmext_notify_modem_through_gpio();

    return ret;
}

void dump_mdmext_pmu_reset_proc(void *data)
{
    dump_mdmext_core_ctrl_info_s *rdr_info = dump_get_rdr_info();

    dump_error("[0x%x] enter pmu reset proc!\n", bsp_get_slice_value());
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_PMU_PROCESS, bsp_get_slice_value());

    /* 如果前面异常通知已到或者已经callback处理，此次为pmu reset 信号上报 */
    if (g_dump_mdmext_kernel_agent_ctrl.modemExcState || atomic_read(&rdr_info->dump_callback)) {
        dump_error("pcie or modem acore enter exception,gpio exc handle slice 0x%x\n", bsp_get_slice_value());

        /* 首先通知rdr callback done，防止在上一次异常处理过程中，无callbackdone 导致rdr超时等待 */
        dump_mdmext_callback_done();

        g_dump_mdmext_kernel_agent_ctrl.modemExcState = false;
    } else /* 如果此时无异常，则直接调用单独复位接口进行复位操作,不等待cp reset 完成 */
    {
        dump_error("reset modem direct!\n");

        /* 记录异常 */
        dump_mdmext_set_excflag(true);

        /* 记录异常到fastboot agent，用于处理modem侧异常检测 */
        (void)dump_mdmext_fastboot_agent_set_reset_flag(DUMP_MDMEXT_EXC_STATE);
    }
    rdr_system_error(RDR_MODEM_KERNEL_PMU_MOD_ID, 0, 0);
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_CALL_RDR_SYSTEM_ERROR, RDR_MODEM_KERNEL_PMU_MOD_ID);
}

int dump_mdmext_kernel_agent_init(void)
{
    int i = 0;
    struct device_node *dev = NULL;
    char *logcfg = NULL;
    struct rdr_exception_info_s rdr_exc = {
        .e_process_priority = RDR_ERR,
        .e_reset_core_mask = RDR_CP,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_DISALLOW,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem",
        .e_desc = "\0",
    };

    if (true == g_dump_mdmext_kernel_agent_ctrl.initState) {
        return 0;
    }

    /* create save task */
    osl_sem_init(0, &g_dump_mdmext_kernel_agent_ctrl.task_sem);
    if (osl_task_init("kernel_dump_mdmext", 97, 0x2000, (OSL_TASK_FUNC)dump_mdmext_kernel_save_task, NULL,
                      &g_dump_mdmext_kernel_agent_ctrl.task_id)) {
        dump_error("creat kernel_dump_mdmext task error!\n");
        return -1;
    }

    /* register rdr exception proc */
    for (i = 0; i < sizeof(g_dump_mdmext_exc_table) / sizeof(g_dump_mdmext_exc_table[0]); i++) {
        rdr_exc.e_modid = g_dump_mdmext_exc_table[i].exc_info.exc_modid;
        rdr_exc.e_modid_end = g_dump_mdmext_exc_table[i].exc_info.exc_modid;
        rdr_exc.e_exce_type = g_dump_mdmext_exc_table[i].e_exce_type;
        rdr_exc.e_notify_core_mask = g_dump_mdmext_exc_table[i].e_notify_core_mask;
        if (memcpy_s(rdr_exc.e_desc, sizeof(rdr_exc.e_desc), g_dump_mdmext_exc_table[i].exc_info.exc_name,
                     strlen(g_dump_mdmext_exc_table[i].exc_info.exc_name))) {
            bsp_debug("er\n");
        }

        (void)rdr_register_exception(&rdr_exc);
    }

    /* register file proc msg */
    dump_mdmext_msg_register(ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_ONCE, dump_mdmext_kernel_agent_log_save, true);

    /* register file save end */
    dump_mdmext_msg_register(ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_END, dump_mdmext_kernel_agent_save_end, false);

    /* register exception proc msg */
    dump_mdmext_msg_register(ENUN_DUMP_MDMEXT_PCIE_MODEM_EXC, dump_mdmext_kernel_agent_exc_handle, false);

    /* register dma addr info proc msg */
    dump_mdmext_msg_register(ENUM_DUMP_MDMEXT_PCIE_GET_DMA_ADDR, dump_mdmext_kernel_agent_dma_rc_addr, true);

    /* register path ready proc msg */
    dump_mdmext_msg_register(ENUM_DUMP_MDMEXT_FILE_PATH_READY_REQ, dump_mdmext_kernel_agent_path_ready, true);

    /* register path ready proc msg */

    /* register gpio exc proc */
    (void)dump_mdmext_gpio_init();

    /* register pmu reset proc */
    (void)bsp_modem_pmu_irq_callback_register(PMU_MODEM_DUMP, dump_mdmext_pmu_reset_proc, NULL);

    /* 获取log策略配置 */
    dev = of_find_compatible_node(NULL, NULL, "hisilicon,mdmdump_log_strategy");
    if (NULL == dev) {
        dump_error("mdmdump_log_strategy dts node no find!\n");
        g_dump_mdmext_kernel_agent_ctrl.log_compress = false;
        g_dump_mdmext_kernel_agent_ctrl.log_linkup = false;
    }

    /* 读取linkup信息 */
    if (dev && of_property_read_string(dev, "linkup", (const char **)&logcfg)) {
        dump_error("mdmdump_log_strategy linkup node read failed !\n");
        g_dump_mdmext_kernel_agent_ctrl.log_linkup = false;
    }
    if (NULL != logcfg) {
        if (strncmp(logcfg, "yes", strlen("yes"))) {
            g_dump_mdmext_kernel_agent_ctrl.log_linkup = false;
        } else {
            g_dump_mdmext_kernel_agent_ctrl.log_linkup = true;
        }
    }

    /* 读取compress信息 */
    logcfg = NULL;
    if (dev && of_property_read_string(dev, "compress", (const char **)&logcfg)) {
        dump_error("mdmdump_log_strategy compress node read failed !\n");
        g_dump_mdmext_kernel_agent_ctrl.log_compress = false;
    }
    if (NULL != logcfg) {
        if (strncmp(logcfg, "yes", strlen("yes"))) {
            g_dump_mdmext_kernel_agent_ctrl.log_compress = false;
        } else {
            g_dump_mdmext_kernel_agent_ctrl.log_compress = true;
        }
    }

    g_dump_mdmext_kernel_agent_ctrl.initState = true;

    dump_error("ok!\n");
    return 0;
}
