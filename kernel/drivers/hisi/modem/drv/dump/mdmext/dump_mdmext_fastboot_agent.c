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
#include <osl_malloc.h>
#include <osl_irq.h>
#include <securec.h>
#include <osl_thread.h>
#include <linux/kthread.h>
#include <linux/atomic.h>
#include <linux/of.h>
#include "../../adrv/adrv.h"
#include <bsp_pcie.h>
#include <bsp_slice.h>
#include "dump_mdmext_pcie_comm.h"
#include "dump_mdmext_area.h"
#include "dump_mdmext_fastboot_agent.h"
#include "dump_mdmext_pcie_comm.h"
#include "dump_mdmext_comm.h"
#include "dump_mdmext_core.h"
#include "dump_mdmext_debug.h"
#include "dump_mdmext_logzip.h"
#include "dump_mdmext_boot_log.h"
#include "dump_mdmext_boot_check.h"

#undef THIS_MODU
#define THIS_MODU mod_dump

struct dump_mdmext_fastboot_agent_ctrl_info_s g_dump_mdmext_fastboot_agent_ctrl;

struct rdr_exception_info_s g_dump_mdmext_fastboot_exc_info[] = {
    {
        .e_modid = (unsigned int)RDR_MODEM_FASTBOOT_EXC_MOD_ID,
        .e_modid_end = (unsigned int)RDR_MODEM_FASTBOOT_EXC_MOD_ID,
        .e_process_priority = RDR_ERR,
        .e_reboot_priority = RDR_REBOOT_WAIT,
        .e_notify_core_mask = RDR_CP,
        .e_reset_core_mask = 0,
        .e_from_core = RDR_CP,
        .e_reentrant = (unsigned int)RDR_REENTRANT_DISALLOW,
        .e_exce_type = CP_S_EXCEPTION,
        .e_upload_flag = (unsigned int)RDR_UPLOAD_YES,
        .e_from_module = "modem",
        .e_desc = "modem fastboot exception",
    },
};

static void dump_mdmext_fastboot_agent_send_msg(u32 msgtype, u32 length, const void *data)
{
    struct dump_mdmext_pcie_fastboot_msg_s pcie_msginfo;
    struct pcie_trans_msg_info msg_info;
    int ret;
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_FASTBOOT_AGENT_SEND_MSG, msgtype);

    /* 封装dump消息类型信息 */
    pcie_msginfo.msginfo.magic = DUMP_MDMEXT_PCIE_MSG_MAGIC;
    if (DUMP_MDMEXT_PCIE_OUT_OF_SERVICE == g_dump_mdmext_fastboot_agent_ctrl.pcieState)
        pcie_msginfo.msginfo.magic = DUMP_MDMEXT_PCIE_OUT_OF_SERVICE;
    pcie_msginfo.msginfo.msgflag = DUMP_MDMEXT_PCIE_MSG_NOTDILL_MAGIC;
    pcie_msginfo.msginfo.msg_len = length;
    pcie_msginfo.msginfo.msg_type = msgtype;
    if (memcpy_s(&pcie_msginfo.data[0], (sizeof(pcie_msginfo) - sizeof(struct dump_mdmext_pcie_msg_s)), data, length)) {
        dump_debug("err\n");
    }

    /* 封装pcie消息 */
    msg_info.msi_id = PCIE_MSI_ID_DUMP;
    msg_info.cmd_len = sizeof(pcie_msginfo);
    msg_info.cmd_data_addr = (void *)&pcie_msginfo;
    ret = bsp_pcie_rc_send_msg(&msg_info);
    if (ret) {
        dump_error("bsp_pcie_rc_send_msg failed %d!\n", ret);
    }
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_FASTBOOT_AGENT_SEND_MSG, ret);
}

static void dump_mdmext_fastboot_agent_exc_proc(void *arg)
{
    int ret = 0;
    dump_mdmext_core_ctrl_info_s *rdr_info = dump_get_rdr_info();
    dump_error("enter exc handle 0x%x\n", bsp_get_slice_value());

    /* 将phone 侧数据备份到dma rc内存中 */
    dump_mdmext_backup_mntn_data_to_dma_rc();

    /* 回复告知对端异常已接收开始处理 */
    (void)dump_mdmext_fastboot_agent_send_msg(ENUM_DUMP_MDMEXT_PCIE_EXC_PROC_CNF, sizeof(int), &ret);
    dump_error("ret=0x%x\n", ret);
    if (!dump_mdmext_get_boot_check_flag()) {
        if (!atomic_read(&rdr_info->excFlag)) {
            dump_error("ap no modem exception proc ,enter rdr system error!\n");
            (void)rdr_system_error(RDR_MODEM_FASTBOOT_EXC_MOD_ID, 0, 0);
        }
    }

    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_FASTBOOT_AGENT_EXC, ret);
}

static void dump_mdmext_fastboot_agent_path_ready(const void *arg)
{
    struct dump_mdmext_log_info_s reqinfo = {
        0,
    };
    char *path = NULL;
    int ret;
    dump_mdmext_core_ctrl_info_s *rdr_info = dump_get_rdr_info();

    if (memcpy_s(&reqinfo, sizeof(struct dump_mdmext_log_info_s), arg, sizeof(reqinfo))) {
    }
    if (memset_s(g_dump_mdmext_fastboot_agent_ctrl.log_path, RDR_DUMP_FILE_PATH_LEN, 0, RDR_DUMP_FILE_PATH_LEN)) {
    }
    /* 如果reset过程中，则使用reset之前的callback进行处理 */
    if (atomic_read(&rdr_info->dump_reset) || atomic_read(&rdr_info->dump_callback)) {
        reqinfo.isPathReady = true;
        reqinfo.magic = DUMP_MDMEXT_FILE_LOGINFO_MAGIC;
        if (memcpy_s(g_dump_mdmext_fastboot_agent_ctrl.log_path, RDR_DUMP_FILE_PATH_LEN, rdr_info->log_path,
                     (strlen(rdr_info->log_path) + 1))) {
        }
        dump_error("save log start,total %d file log path:%s!\n", reqinfo.total_file_num,
                   g_dump_mdmext_fastboot_agent_ctrl.log_path);
    } else if (is_reboot_reason_from_modem() == true) {
        if (BSP_OK == dump_mdmext_get_reboot_path(g_dump_mdmext_fastboot_agent_ctrl.log_path,
                                                  sizeof(g_dump_mdmext_fastboot_agent_ctrl.log_path))) {
            reqinfo.isPathReady = true;
            reqinfo.magic = DUMP_MDMEXT_FILE_LOGINFO_MAGIC;
        } else {
            reqinfo.isPathReady = false;
            reqinfo.magic = DUMP_MDMEXT_FILE_LOGINFO_MAGIC;
        }
    } else {
        reqinfo.isPathReady = false;
        reqinfo.magic = DUMP_MDMEXT_FILE_LOGINFO_MAGIC;
        if (memcpy_s(g_dump_mdmext_fastboot_agent_ctrl.log_path, RDR_DUMP_FILE_PATH_LEN, MODEM_EXC_PATH,
                     sizeof(MODEM_EXC_PATH))) {
        }
    }

    /* 回复告知对端PATH状态 */
    (void)dump_mdmext_fastboot_agent_send_msg(ENUM_DUMP_MDMEXT_PCIE_FILE_PATH_READY_CNF, sizeof(reqinfo), &reqinfo);
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_FASTBOOT_AGENT_CHECK_PATH, bsp_get_slice_value());

    return;
}

static void dump_mdmext_fastboot_agent_exc_state(const void *arg)
{
    struct dump_mdmext_exc_info_s exc_info = {
        0,
    };

    if (memcpy_s(&exc_info, sizeof(struct dump_mdmext_exc_info_s), arg, sizeof(exc_info))) {
    }
    if (exc_info.maigc != DUMP_MDMEXT_EXC_MAGIC)
        return;
    /* 查询是否存在异常发生,或者在异常处理过程中，异常处理完成则认为没有异常 */
    exc_info.resetFlag = g_dump_mdmext_fastboot_agent_ctrl.resetFlag;

    /* 查询之后需要清空状态 */
    g_dump_mdmext_fastboot_agent_ctrl.resetFlag = 0;

    if (is_reboot_reason_from_modem()) {
        exc_info.resetFlag = DUMP_MDMEXT_EXC_STATE;
    }

    /* 回复告知对端PATH状态 */
    (void)dump_mdmext_fastboot_agent_send_msg(ENUM_DUMP_MDMEXT_PCIE_PHONE_EXC_STATE_CNF, sizeof(exc_info), &exc_info);
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_FASTBOOT_AGENT_NOTIFY_PATH_OK, bsp_get_slice_value());

    return;
}

static void dump_mdmext_fastboot_agent_save_end(void *arg)
{
#ifdef CONFIG_MODEM_FULL_DUMP
    dump_trigger_compress(g_dump_mdmext_fastboot_agent_ctrl.log_path,
                          sizeof(g_dump_mdmext_fastboot_agent_ctrl.log_path),
                          &g_dump_mdmext_fastboot_agent_ctrl.datainfo);
#else
    dump_mdmext_save_finished();
#endif
    dump_mdmext_set_boot_check_flag(false);
    return;
}

s32 dump_mdmext_fastboot_save_task(void *arg)
{
    char file_name[128] = {0};
    struct dump_mdmext_dma_rc_addr_info_s addr_info;
    struct dump_mdmext_file_save_info_s *datainfo = NULL;
    struct dump_mdmext_file_save_cnf_s cnfinfo;
    int ret;

    while (!kthread_should_stop()) {
        osl_sem_down(&g_dump_mdmext_fastboot_agent_ctrl.task_sem);
        dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_FASTBOOT_AGENT_TASK, bsp_get_slice_value());

        datainfo = &g_dump_mdmext_fastboot_agent_ctrl.datainfo;

        /* 获取dma rc地址 */
        ret = dump_mdmext_get_dma_rc_addr(&addr_info);
        if (ret) {
            dump_error("dump_mdmext_get_dma_rc_addr failed %d!\n", ret);
            goto save_finished;
        }

        if (DUMP_MDMEXT_FILE_LINK_MAGIC == datainfo->linkmagic && g_dump_mdmext_fastboot_agent_ctrl.log_linkup) { /* 需要进行拼包 */
            datainfo->isAppend = true;
            if (0 > snprintf_s(file_name, sizeof(file_name), sizeof(file_name) - 1, "%s%s",
                               g_dump_mdmext_fastboot_agent_ctrl.log_path, datainfo->dstfilename)) {
                dump_error("snprintf_s err!\n");
            }
            if (1 == datainfo->packetnum) { /* 写入头部 */
                dump_error("%s save start[link],dst file %s,0x%x\n", datainfo->filename, datainfo->dstfilename,
                           bsp_get_slice_value());
                (void)dump_mdmext_save_file(file_name, datainfo, sizeof(*datainfo), -1, true);
            }
        } else { /* 不进行拼包 */
            if (0 > snprintf_s(file_name, sizeof(file_name), sizeof(file_name) - 1, "%s%s",
                               g_dump_mdmext_fastboot_agent_ctrl.log_path, datainfo->filename)) {
                dump_error("snprintf_s err!\n");
            }
            if (1 == datainfo->packetnum) { /* 第一包数据 */
                dump_error("%s save start , 0x%x\n", datainfo->filename, bsp_get_slice_value());
                datainfo->isAppend = false;
            } else {
                datainfo->isAppend = true;
            }
        }

        ret = dump_mdmext_save_file(file_name, addr_info.vaddr, datainfo->realLength, datainfo->maxLength,
                                    datainfo->isAppend);
        if (ret) {
            dump_error("%s  %d packet save [error] err_code :%d!\n", datainfo->filename, datainfo->packetnum, ret);
            goto save_finished;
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
        }
        cnfinfo.magic = DUMP_MDMEXT_FILE_TRANS_CNF_MAGIC;
        if (memcpy_s(cnfinfo.filename, sizeof(cnfinfo.filename), datainfo->filename, sizeof(datainfo->filename))) {
        }
        cnfinfo.ret = ret;

        /* 回复告知对端PATH状态 */
        (void)dump_mdmext_fastboot_agent_send_msg(ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_DONE, sizeof(cnfinfo), &cnfinfo);
    }
    return -1;
}
static void dump_mdmext_fastboot_agent_log_save(const void *arg)
{
    /* 将文件保存信息拷贝下来 */
    if (memcpy_s(&g_dump_mdmext_fastboot_agent_ctrl.datainfo, sizeof(struct dump_mdmext_file_save_info_s), arg,
                 sizeof(struct dump_mdmext_file_save_info_s))) {
        dump_error("copy g_dump_mdmext_fastboot_agent_ctrl.datainfo error!\n");
    }

    /* 检查文件信息是否合法 */
    if (g_dump_mdmext_fastboot_agent_ctrl.datainfo.magic != DUMP_MDMEXT_FILE_TRANS_MAGIC) {
        dump_error("msg is invalid!\n");
        return;
    }

    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_FASTBOOT_TRIGER_AGENT_TASK, bsp_get_slice_value());
    /* 合法文件信息释放信号量触发保存任务 */
    osl_sem_up(&g_dump_mdmext_fastboot_agent_ctrl.task_sem);
    return;
}

static void dump_mdmext_fastboot_agent_dma_rc_addr(void *arg)
{
    int ret = 0;
    struct dump_mdmext_pcie_rc_dma_addr_info_s dma_ddr_info;
    struct dump_mdmext_dma_rc_addr_info_s addr_info;

    /* 封装地址信息 */
    dma_ddr_info.magic1[0] = DUMP_MDMEXT_RC_DMA_MAGIC1;
    dma_ddr_info.magic1[1] = DUMP_MDMEXT_RC_DMA_MAGIC1;
    dma_ddr_info.magic2[0] = DUMP_MDMEXT_RC_DMA_MAGIC2;
    dma_ddr_info.magic2[1] = DUMP_MDMEXT_RC_DMA_MAGIC2;
    ret = dump_mdmext_get_dma_rc_addr(&addr_info);
    if (ret) {
        dump_error("dump_mdmext_get_dma_rc_addr failed %d!\n", ret);
        return;
    }
    dma_ddr_info.dma_addr = addr_info.paddr;
    dma_ddr_info.dma_length = addr_info.len;

    dump_error("rc dma addr: phy(0x%llx) len(0x%x)\n", addr_info.paddr, addr_info.len);

    /* 回复告知对端PATH状态 */
    (void)dump_mdmext_fastboot_agent_send_msg(ENUM_DUMP_MDMEXT_PCIE_DMA_DST_ADDR_INFO, sizeof(dma_ddr_info),
                                              &dma_ddr_info);

    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_FASTBOOT_GET_DMA_RC, bsp_get_slice_value());
    return;
}


static void dump_mdmext_fastboot_response_uart_request(void *arg)
{
#if (defined(CONFIG_EXTRA_OM_UART) && defined(CONFIG_MODEM_MINI_DUMP))
    u32 cnf_info = P_B_UART_SWITCH_ON;
#else
    u32 cnf_info = 0;
#endif
    (void)dump_mdmext_fastboot_agent_send_msg(ENUM_DUMP_MDMEXT_PCIE_COMM_UART_CNF, sizeof(cnf_info), &cnf_info);
    dump_ok("response uart request success 0x%x\n", cnf_info);
}


    /* 回复告知对端PATH状态 */


static irqreturn_t dump_mdmext_fastboot_pcie_isr(int i, void *data)
{
    int ret;
    u8* msg_data = NULL;
    struct dump_mdmext_pcie_fastboot_msg_s msginfo;
    struct pcie_trans_msg_info pcie_msginfo = {
        0,
    };

    pcie_msginfo.msi_id = PCIE_MSI_ID_DUMP;
    pcie_msginfo.cmd_len = sizeof(msginfo);
    pcie_msginfo.cmd_data_addr = (void *)&msginfo;

    ret = bsp_pcie_rc_read_msg(&pcie_msginfo);
    (void)bsp_pcie_rc_read_clear();
    if (ret) {
        dump_error("bsp_pcie_rc_read_msg failed %d!\n", ret);
        return IRQ_NONE;
    }

    if (msginfo.msginfo.magic != DUMP_MDMEXT_PCIE_MSG_MAGIC) {
        dump_error("msg is illegal!\n");
        return IRQ_NONE;
    }
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_FASTBOOT_PCIE_ISR, msginfo.msginfo.msg_type);

    switch (msginfo.msginfo.msg_type) {
        case ENUN_DUMP_MDMEXT_PCIE_MODEM_EXC:
            dump_mdmext_fastboot_agent_exc_proc(msginfo.data);
            break;
        case ENUM_DUMP_MDMEXT_PCIE_GET_DMA_ADDR:
            dump_mdmext_fastboot_agent_dma_rc_addr(msginfo.data);
            break;
        case ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_ONCE:
            dump_mdmext_fastboot_agent_log_save(msginfo.data);
            break;
        case ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_END:
            dump_mdmext_fastboot_agent_save_end(msginfo.data);
            break;
        case ENUM_DUMP_MDMEXT_PCIE_PHONE_EXC_STATE_REQ:
            dump_mdmext_fastboot_agent_exc_state(msginfo.data);
            break;
        case ENUM_DUMP_MDMEXT_FILE_PATH_READY_REQ:
            dump_mdmext_fastboot_agent_path_ready(msginfo.data);
            break;

        case ENUM_DUMP_MDMEXT_PCIE_COMM_UART_REQ:
            msg_data = msginfo.data;
            dump_mdmext_fastboot_response_uart_request(msg_data);

            break;
        default:
            dump_error("msg type is err type %s  !\n", dump_mdmext_pcie_msg_type(msginfo.msginfo.msg_type));
            return IRQ_NONE;
    };
    return IRQ_HANDLED;
}

void dump_mdmext_fastboot_agent_set_reset_flag(u32 flag)
{
    dump_error("enter here!\n");
    g_dump_mdmext_fastboot_agent_ctrl.resetFlag = flag;
}
void dump_mdmext_fastboot_agent_set_pcie_flag(u32 flag)
{
    dump_error("enter here!\n");
    g_dump_mdmext_fastboot_agent_ctrl.pcieState = flag;
}
void dump_mdmext_fastboot_set_link_flag(bool flag)
{
    dump_error("enter here!\n");
    g_dump_mdmext_fastboot_agent_ctrl.log_linkup = flag;
}
void dump_mdmext_fastboot_set_compress_flag(bool flag)
{
    dump_error("enter here!\n");
    g_dump_mdmext_fastboot_agent_ctrl.log_compress = flag;
}

int dump_mdmext_fastboot_agent_init(void)
{
    int ret;
    int i = 0;
    struct device_node *dev = NULL;
    char *logcfg = NULL;

    if (true == g_dump_mdmext_fastboot_agent_ctrl.initState) {
        return 0;
    }
    /* 初始化默认 full dump路径 */
    if (memset_s(g_dump_mdmext_fastboot_agent_ctrl.log_path, RDR_DUMP_FILE_PATH_LEN, 0, RDR_DUMP_FILE_PATH_LEN)) {
        dump_error("memset g_dump_mdmext_fastboot_agent_ctrl.log_path error \n");
    }
    if (0 > snprintf_s(g_dump_mdmext_fastboot_agent_ctrl.log_path, sizeof(g_dump_mdmext_fastboot_agent_ctrl.log_path),
                       sizeof(g_dump_mdmext_fastboot_agent_ctrl.log_path) - 1, "%s", MODEM_EXC_PATH)) {
        dump_error("snprintf_s  error \n");
    }

    /* create save task */
    osl_sem_init(0, &g_dump_mdmext_fastboot_agent_ctrl.task_sem);
    if (osl_task_init("fastboot_dump_mdmext", 97, 0x2000, (OSL_TASK_FUNC)dump_mdmext_fastboot_save_task, NULL,
                      &g_dump_mdmext_fastboot_agent_ctrl.task_id)) {
        dump_error("create fastboot_dump_file failed!\n");
        return -1;
    }

    for (i = 0; i < sizeof(g_dump_mdmext_fastboot_exc_info) / sizeof(struct rdr_exception_info_s); i++) {
        (void)rdr_register_exception(&g_dump_mdmext_fastboot_exc_info[i]);
    }

    /* 注册 pcie msi中断 */
    ret = bsp_pcie_receive_msi_request(PCIE_MSI_ID_DUMP, dump_mdmext_fastboot_pcie_isr, "dump_mdmext_fastboot", NULL);
    if (ret) {
        dump_error("bsp_pcie_receive_msi_request failed %d!\n", ret);
        return -1;
    }

    /* 获取log策略配置 */
    dev = of_find_compatible_node(NULL, NULL, "hisilicon,mdmdump_log_strategy");
    if (NULL == dev) {
        dump_error("mdmdump_log_strategy dts node no find!\n");
        g_dump_mdmext_fastboot_agent_ctrl.log_compress = false;
        g_dump_mdmext_fastboot_agent_ctrl.log_linkup = false;
    }

    /* 读取linkup信息 */
    if (dev && of_property_read_string(dev, "linkup", (const char **)&logcfg)) {
        dump_error("mdmdump_log_strategy linkup node read failed !\n");
        g_dump_mdmext_fastboot_agent_ctrl.log_linkup = false;
    }
    if (NULL != logcfg) {
        if (strncmp(logcfg, "yes", strlen("yes"))) {
            g_dump_mdmext_fastboot_agent_ctrl.log_linkup = false;
        } else {
            g_dump_mdmext_fastboot_agent_ctrl.log_linkup = true;
        }
    }

    /* 读取compress信息 */
    logcfg = NULL;
    if (dev && of_property_read_string(dev, "compress", (const char **)&logcfg)) {
        dump_error("mdmdump_log_strategy compress node read failed !\n");
        g_dump_mdmext_fastboot_agent_ctrl.log_compress = false;
    }
    if (NULL != logcfg) {
        if (strncmp(logcfg, "yes", strlen("yes"))) {
            g_dump_mdmext_fastboot_agent_ctrl.log_compress = false;
        } else {
            g_dump_mdmext_fastboot_agent_ctrl.log_compress = true;
        }
    }

    g_dump_mdmext_fastboot_agent_ctrl.initState = true;

    dump_error("ok!\n");

    return 0;
}
