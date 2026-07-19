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

#include <linux/delay.h>
#include <linux/of_device.h>
#include <linux/atomic.h>
#include "../../adrv/adrv.h"
#include <bsp_pcie.h>
#include <bsp_slice.h>
#include "dump_mdmext_area.h"
#include "dump_mdmext_pcie_comm.h"
#include "dump_mdmext_core.h"
#include "dump_mdmext_fastboot_agent.h"
#include "dump_mdmext_kernel_agent.h"
#include "dump_mdmext_debug.h"
#undef THIS_MODU
#define THIS_MODU mod_dump

struct dump_mdmext_pcie_ctrl_info_s g_dump_mdmext_pcie_comm_ctrl;

static struct dump_mdmext_pcie_msg_type_s g_stMdmExtDumpPcieMsgType[] = {
    /* mbb->phone req */
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUN_DUMP_MDMEXT_PCIE_MODEM_EXC),
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUM_DUMP_MDMEXT_PCIE_GET_DMA_ADDR),
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_ONCE),
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_END),
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUM_DUMP_MDMEXT_FILE_PATH_READY_REQ),
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUM_DUMP_MDMEXT_PCIE_COMM_UART_REQ),

    /* mbb->phone cnf */
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUM_DUMP_MDMEXT_PCIE_DMA_DST_ADDR_INFO),
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_DONE),
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUM_DUMP_MDMEXT_PCIE_PHONE_EXC_STATE_CNF), /* fastboot 阶段查询phone侧异常CNF */
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUM_DUMP_MDMEXT_PCIE_FILE_PATH_READY_CNF), /* 查询目录是否ready CNF */
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUM_DUMP_MDMEXT_PCIE_COMM_UART_CNF),

    /* phone->mbb */
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUM_DUMP_MDMEXT_PCIE_PHONE_EXC),
    DUMP_MDMEXT_PCIE_MSG_TYPE(ENUM_DUMP_MDMEXT_PCIE_PHONE_NORMAL_RESET),

};

char *dump_mdmext_pcie_msg_type(u32 msg_type)
{
    int i;
    char *type = "undef";
    int count;

    count = (int)(sizeof(g_stMdmExtDumpPcieMsgType) / sizeof(g_stMdmExtDumpPcieMsgType[0]));

    for (i = 0; i < count; i++) {
        if (g_stMdmExtDumpPcieMsgType[i].exc_type == msg_type) {
            return g_stMdmExtDumpPcieMsgType[i].name;
        }
    }
    return type;
}
struct dump_mdmext_msg_info_s g_dump_mdmext_msg_proc[] = {
    { ENUN_DUMP_MDMEXT_PCIE_MODEM_EXC, NULL, 0, false },
    { ENUM_DUMP_MDMEXT_PCIE_GET_DMA_ADDR, NULL, 0, false },
    { ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_ONCE, NULL, 0, false },
    { ENUM_DUMP_MDMEXT_PCIE_FILE_WRITE_END, NULL, 0, false },
    { ENUM_DUMP_MDMEXT_PCIE_PHONE_EXC_STATE_REQ, NULL, 0, false },
    { ENUM_DUMP_MDMEXT_FILE_PATH_READY_REQ, NULL, 0, false },
    { ENUM_DUMP_MDMEXT_NORMAL_RESET_DONE_REQ, NULL, 0, false },
};

void dump_mdmext_msg_register(u32 msgid, msg_proc func, bool cnf)
{
    int i = 0;

    for (i = 0; i < sizeof(g_dump_mdmext_msg_proc) / sizeof(g_dump_mdmext_msg_proc[0]); i++) {
        if (msgid == g_dump_mdmext_msg_proc[i].msgtype) {
            g_dump_mdmext_msg_proc[i].func = func;
            g_dump_mdmext_msg_proc[i].isNeedCnf = cnf;
        }
    }
}

int dump_mdmext_send_pcie_msg(u32 msgtype, u32 length, const void *data, bool notify_rc)
{
    u32 magic = 0;
    u32 msgflag = 0;
    u32 direction = 0;
    struct dump_mdmext_area_mntn_addr_info_s area_info;
    struct dump_mdmext_struct_s *dump_head = NULL;
    int count = 1000;
    int i = 0;
    u32 value;
    int ret = 0;
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_SEND_PCIE_MSG, msgtype);

    if (length > DUMP_MDMEXT_PCIE_MSG_MAX_LENGTH) {
        dump_error("invalid parameter!\n");
        return -1;
    }

    if (memset_s(&area_info, sizeof(struct dump_mdmext_area_mntn_addr_info_s), 0, sizeof(area_info))) {
        bsp_debug("er\n");
    }

    (void)dump_mdmext_get_mntn_addr_info(&area_info);
    if (NULL == area_info.vaddr || !area_info.len) {
        dump_error("get area fail\n");
        return -1;
    }

    dump_head = (struct dump_mdmext_struct_s *)area_info.vaddr;

    magic = (u32)readl(&dump_head->msg_info.magic);
    msgflag = (u32)readl(&dump_head->msg_info.msgflag);

    if (magic == DUMP_MDMEXT_PCIE_MSG_MAGIC && msgflag == DUMP_MDMEXT_PCIE_MSG_NOTDILL_MAGIC) {
        dump_error("msg : %s\n", dump_mdmext_pcie_msg_type(readl(&dump_head->msg_info.msg_type)));
    }
    for (i = 0; i < length; i += 4) {
        if (atomic_read(&g_dump_mdmext_pcie_comm_ctrl.pcieState)) {
            value = *(u32 *)(data + i);
            writel(value, &dump_head->padding2[i]);
        }
    }

    writel(length, &dump_head->msg_info.msg_len);
    writel(msgtype, &dump_head->msg_info.msg_type);

    /* 填写消息标志 */
    writel(DUMP_MDMEXT_PCIE_MSG_RC_TO_EP, &dump_head->msg_info.msgdirection);
    writel(DUMP_MDMEXT_PCIE_MSG_MAGIC, &dump_head->msg_info.magic);
    if (DUMP_MDMEXT_PCIE_OUT_OF_SERVICE == g_dump_mdmext_pcie_comm_ctrl.pcieServiceState)
        writel(DUMP_MDMEXT_PCIE_OUT_OF_SERVICE, &dump_head->msg_info.magic);
    writel(DUMP_MDMEXT_PCIE_MSG_NOTDILL_MAGIC, &dump_head->msg_info.msgflag);

    if (!notify_rc) {
        return 0;
    }

    ret = bsp_pcie_rc_send_msi(PCIE_RC_MSI_DUMP); /* 发送pcie msi中断 */
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_SEND_PCIE_MSG, ret);
    if (ret) /* 发送失败则无需等待 */ {
        dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_SEND_PCIE_MSG_FAIL, ret);
        dump_error("send msi failed %d\n", ret);
        return -1;
    }
    count = 100;
    do {
        udelay(1000);
        magic = (u32)readl(&dump_head->msg_info.magic);
        msgflag = (u32)readl(&dump_head->msg_info.msgflag);
        direction = (u32)readl(&dump_head->msg_info.msgdirection);
        if (0xffffffff == magic && 0xffffffff == msgflag && 0xffffffff == direction) { /* pcie 存在返回全f的误导，此时需要返回异常 */
            dump_error("pcie read value all f ,return error!\n");
            dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_B_RECV_PCIE_MSG_FAIL, magic);
            return -1;
        }
        if (magic != DUMP_MDMEXT_PCIE_MSG_MAGIC || msgflag != DUMP_MDMEXT_PCIE_MSG_NOTDILL_MAGIC ||
            direction != DUMP_MDMEXT_PCIE_MSG_RC_TO_EP) {
            dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_B_RECV_PCIE_MSG_SUCC, magic);
            return 0;
        }
    } while ((count--) && (atomic_read(&g_dump_mdmext_pcie_comm_ctrl.pcieState)));
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_B_RECV_PCIE_MSG_TIMEOUT, magic);

    dump_error("send dump msi wait modem proc timeout\n");

    return -1;
}
int dump_mdmext_get_msgtype(u32 *msgtype)
{
    int ret = 0;
    u32 magic = 0;
    u32 msgflag = 0;
    struct dump_mdmext_area_mntn_addr_info_s area_info;
    struct dump_mdmext_struct_s *dump_head = NULL;

    if (NULL == msgtype) {
        dump_error("invalid parameter!\n");
        return -1;
    }
    if (memset_s(&area_info, sizeof(struct dump_mdmext_area_mntn_addr_info_s), 0, sizeof(area_info))) {
        bsp_debug("er\n");
    }

    dump_mdmext_get_mntn_addr_info(&area_info);
    if (NULL == area_info.vaddr || !area_info.len) {
        dump_error(" area info is err\n");
        return -1;
    }
    dump_head = (struct dump_mdmext_struct_s *)area_info.vaddr;

    magic = (u32)readl(&dump_head->msg_info.magic);
    msgflag = (u32)readl(&dump_head->msg_info.msgflag);

    if (magic == DUMP_MDMEXT_PCIE_MSG_MAGIC && msgflag == DUMP_MDMEXT_PCIE_MSG_NOTDILL_MAGIC) {
        *msgtype = (u32)readl(&dump_head->msg_info.msg_type);
        ret = 0;
    } else {
        ret = -1;
        dump_error("no msg need to proc!\n");
    }
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_GET_MSG_TYPE, *msgtype);

    return ret;
}
int dump_mdmext_read_pcie_msg(u32 msgtype, u32 *length, void *data)
{
    u32 magic = 0;
    u32 msgflag = 0;
    struct dump_mdmext_area_mntn_addr_info_s area_info;
    struct dump_mdmext_struct_s *dump_head = NULL;
    u32 len;
    u32 value;
    int ret = 0;
    int i;

    if (!data || !length) {
        dump_error("invalid parameter!\n");
        return -1;
    }
    if (memset_s(&area_info, sizeof(struct dump_mdmext_area_mntn_addr_info_s), 0, sizeof(area_info))) {
        bsp_debug("er\n");
    }

    dump_mdmext_get_mntn_addr_info(&area_info);
    if (NULL == area_info.vaddr || !area_info.len) {
        dump_error("get mntn addr fail!\n");
        return -1;
    }
    dump_head = (struct dump_mdmext_struct_s *)area_info.vaddr;

    magic = (u32)readl(&dump_head->msg_info.magic);
    msgflag = (u32)readl(&dump_head->msg_info.msgflag);

    /* 当前消息内存中存在未处理的消息,消息清空，提示打印 */
    if (magic != DUMP_MDMEXT_PCIE_MSG_MAGIC || msgflag != DUMP_MDMEXT_PCIE_MSG_NOTDILL_MAGIC) {
        dump_error("no vlalid msg!\n");
        return -1;
    }
    if (msgtype != readl(&dump_head->msg_info.msg_type)) {
        dump_error("read msg :0x%x,msg:%s\n", msgtype, dump_mdmext_pcie_msg_type(msgtype));
        dump_error("msg value : 0x%x,msg : %s\n", readl(&dump_head->msg_info.msg_type),
                   dump_mdmext_pcie_msg_type(readl(&dump_head->msg_info.msg_type)));
        return -1;
    }
    len = readl(&dump_head->msg_info.msg_len);
    if (*length >= len) {
        for (i = 0; i < len; i += 4) {
            value = readl(&dump_head->padding2[i]);
            *(u32 *)(data + i) = value;
        }
        *length = len;
    } else {
        dump_error("space is not enough for msg fill! src 0x%x ,dst 0x%x\n", len, *length);
        ret = -1;
    }
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_READ_MSG_TYPE, msgtype);

    /* 清除消息标志 */
    writel(0, &(dump_head->msg_info.magic));
    writel(0, &(dump_head->msg_info.msgflag));
    writel(0, &(dump_head->msg_info.msgdirection));
    return ret;
}
static irqreturn_t dump_mdmext_pcie_isr(int int_no, void *data)
{
    int ret = 0;
    size_t i;
    u32 msgtype = 0;
    u8 arg[DUMP_MDMEXT_PCIE_MSG_MAX_LENGTH] = {
        0,
    };
    u32 len = DUMP_MDMEXT_PCIE_MSG_MAX_LENGTH;

    ret = dump_mdmext_get_msgtype(&msgtype);
    if (ret) {
        dump_error("ret=0x%x\n", ret);
        return IRQ_NONE;
    }
    ret = dump_mdmext_read_pcie_msg(msgtype, &len, arg);
    if (ret) {
        dump_error("read error! 0x%x 0x%x\n", DUMP_MDMEXT_PCIE_MSG_MAX_LENGTH, DUMP_MDMEXT_BASEINFO_SIZE);
        return IRQ_NONE;
    }

    for (i = 0; i < sizeof(g_dump_mdmext_msg_proc) / sizeof(g_dump_mdmext_msg_proc[0]); i++) {
        if (msgtype == g_dump_mdmext_msg_proc[i].msgtype && g_dump_mdmext_msg_proc[i].func) {
            g_dump_mdmext_msg_proc[i].func(arg);
            return IRQ_HANDLED;
        }
    }

    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_ENTER_PCIE_ISR, msgtype);
    return IRQ_NONE;
}

static int dump_mdmext_dev_init_callback(u32 usr_id, u32 cb_id, void *callback_args)
{
    int ret = 0;
    switch (cb_id) {
        case PCIE_RC_CB_ENUM_DONE:
            dump_mdmext_fill_pcie_status(true);
            /* 注册 pcie msi中断 */
            (void)bsp_pcie_rc_msi_request(PCIE_EP_MSI_DUMP, dump_mdmext_pcie_isr, "dump_mdmext", NULL);

            /* kernel 启动之后清空fastboot异常记录 */
            (void)dump_mdmext_fastboot_agent_set_reset_flag(0);
            (void)dump_mdmext_kernel_clear_excflag();
            atomic_set(&g_dump_mdmext_pcie_comm_ctrl.pcieState, true);

            dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_PCIE_CALLBACK, PCIE_RC_CB_ENUM_DONE);

            dump_error("PCIE_RC_CB_ENUM_DONE OK \n");
            break;
        case PCIE_RC_CB_EXIT:
            (void)bsp_pcie_rc_msi_free(PCIE_EP_MSI_DUMP);
            dump_mdmext_fill_pcie_status(false);
            atomic_set(&g_dump_mdmext_pcie_comm_ctrl.pcieState, false);

            dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_PCIE_CALLBACK, PCIE_RC_CB_EXIT);
            dump_error("PCIE_RC_CB_EXIT OK\n");
            break;
        case PCIE_RC_CB_LINKDOWN:
            dump_mdmext_fill_pcie_status(false);
            atomic_set(&g_dump_mdmext_pcie_comm_ctrl.pcieState, false);

            dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_PCIE_CALLBACK, PCIE_RC_CB_LINKDOWN);
            dump_error("PCIE_RC_CB_LINKDOWN OK\n");
            break;
        default:
            break;
    }

    return ret;
}

void bsp_dump_pcie_out_of_service(void)
{
    /* set pcie out of service flag */
    g_dump_mdmext_pcie_comm_ctrl.pcieServiceState = DUMP_MDMEXT_PCIE_OUT_OF_SERVICE;

    /* set pcie state */
    dump_mdmext_fill_pcie_status(false);
    atomic_set(&g_dump_mdmext_pcie_comm_ctrl.pcieState, false);

    /* 设置fastboot pcie状态 */
    dump_mdmext_fastboot_agent_set_pcie_flag(DUMP_MDMEXT_PCIE_OUT_OF_SERVICE);

    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_PCIE_OUT_SERVIECE, bsp_get_slice_value());
    dump_error("OK\n");
}

int dump_mdmext_pcie_comm_init(void)
{
    struct pcie_callback_info pcie_dev = { NULL, NULL };
    struct device_node *dev = NULL;
    u32 timeout = 0;

    pcie_dev.callback = dump_mdmext_dev_init_callback;
    pcie_dev.callback_args = NULL;

    /* 注册pcie rc侧回调 */
    (void)bsp_pcie_rc_cb_register(PCIE_USER_DUMP, &pcie_dev);

    dev = of_find_compatible_node(NULL, NULL, "hisilicon,mdmext_dump_pcie_vote_timeout");
    if (NULL == dev) {
        dump_error("dump pcie dts node no find!\n");
        g_dump_mdmext_pcie_comm_ctrl.timeout = DUMP_MDMEXT_PCIE_VOTE_TIMEOUT_BUTT;
    }

    /* 读取timeout信息 */
    if (NULL != dev && of_property_read_u32(dev, "timeout", &timeout)) {
        dump_error("fail to read pcie vote timeout node !\n");
        g_dump_mdmext_pcie_comm_ctrl.timeout = DUMP_MDMEXT_PCIE_VOTE_TIMEOUT_BUTT;
    }

    g_dump_mdmext_pcie_comm_ctrl.timeout = timeout > DUMP_MDMEXT_PCIE_VOTE_TIMEOUT_BUTT
                                                ? timeout
                                                : DUMP_MDMEXT_PCIE_VOTE_TIMEOUT_BUTT;

    g_dump_mdmext_pcie_comm_ctrl.initState = true;
    dump_error("ok! vote time :0x%x\n", DUMP_MDMEXT_PCIE_VOTE_TIME);
    return 0;
}
