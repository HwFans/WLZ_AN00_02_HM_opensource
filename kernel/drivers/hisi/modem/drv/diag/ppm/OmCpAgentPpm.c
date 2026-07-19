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

/*
 * 1 头文件包含
 */
#include "OmCpAgentPpm.h"
#include <mdrv_pcdev.h>
#include <securec.h>
#include <eagleye.h>
#include <osl_types.h>
#include <osl_malloc.h>
#include <osl_thread.h>
#include <bsp_pcdev.h>
#include <bsp_icc.h>
#include <bsp_reset.h>
#include "diag_port_manager.h"
#include "diag_system_debug.h"
#include "OmPortSwitch.h"
#include "OmCommonPpm.h"
#include "OmCpAgentSocp.h"


/*
 * 2 全局变量定义
 */
/* 用于B5000上PCDEV设备的UDI句柄 */
ppm_cp_agent_ctrl_s g_ppm_cp_agent_ctrl = {};
u8 *g_usb_ind_buf_phy_addr = 0;
u8 *g_usb_ind_buf_virt_addr = 0;

/*
 * 3 外部引用声明
 */
extern DIAG_CHANNLE_PORT_CFG_STRU g_diag_port_cfg;

/*
 * 4 函数实现
 */

/*
 * 函 数 名: ppm_pcdev_cfg_read_data_cb
 * 功能描述: 用于ACPU上面底软把PCIE CDEV承载的OM CFG端口数据通过PCIE 虚拟串口发送给Atlanta
 * 输入参数: phy_port: 物理端口
 *                        UdiHandle:设备句柄
 * 输出参数: 无
 * 返 回 值: BSP_ERROR/BSP_OK
 */
void ppm_pcdev_cfg_ap_read_cb(void)
{
    ppm_pcdev_read_port_data(CP_AGENT_CFG_PORT_HANDLE);
    return;
}
/*
 * 函 数 名: ppm_pcdev_cfg_read_data_cb
 * 功能描述: 用于ACPU上面底软把PCIE CDEV承载的OM CFG端口数据通过PCIE 虚拟串口发送给Atlanta
 * 输入参数: phy_port: 物理端口
 *                        UdiHandle:设备句柄
 * 输出参数: 无
 * 返 回 值: BSP_ERROR/BSP_OK
 */
void ppm_pcdev_ind_ap_read_cb(void)
{
    ppm_pcdev_read_port_data(CP_AGENT_IND_PORT_HANDLE);
    return;
}

/*
 * 函 数 名: PPM_PcdevPortData
 * 功能描述: 用于B5000上面底软把数据通过PCIE CDEV发送给AP侧
 * 输入参数: phy_port: 物理端口
 *                        UdiHandle:设备句柄
 *                        enHandle: UDI设备句柄数组偏移
 * 输出参数: 无
 * 返 回 值: BSP_ERROR/BSP_OK
 */
u32 ppm_pcdev_read_port_data(unsigned int ppm_handle)
{
    unsigned int logic_port = 0;
    void *udi_handle = g_ppm_cp_agent_ctrl.p_handle[ppm_handle];
    pcdev_wr_async_info_s pcdev_info = { NULL, NULL, 0, NULL };
    u32 send_ret = 0xFFFFFFFF;
    bool send_succ_flag = false;
    bool async_send_flag = false;
    ppm_buff_info_s buff;
    s32 ret = 0;

    if (NULL == udi_handle) {
        diag_error("Input HANDLE is err\n");
        return (u32)ERR_MSP_PARA_NULL;
    }

    g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].rcv_data_num++;

    (void)memset_s(&pcdev_info, sizeof(pcdev_info), 0, sizeof(pcdev_info));

    /* 获取PCDEV的IO CTRL口的读缓存 */
    ret = bsp_pcdev_ioctl(udi_handle, PCDEV_IOCTL_GET_RD_BUFF, &pcdev_info);
    if (BSP_OK != ret) {
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].get_buff_err_num++;
        diag_error("Call bsp_pcdev_ioctl is Failed, ret:0x%x\n", ret);
        return (u32)ret;
    }

    g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].rcv_data_len += pcdev_info.size;

    if (CP_AGENT_CFG_PORT_HANDLE == ppm_handle) {
        logic_port = CPM_OM_CFG_COMM;
    } else {
        g_usb_ind_buf_phy_addr = pcdev_info.p_paddr;
        g_usb_ind_buf_virt_addr = pcdev_info.p_vaddr;
        logic_port = CPM_OM_IND_COMM;
    }

    OM_ACPU_DEBUG_CHANNEL_TRACE(ppm_handle, (u8 *)pcdev_info.p_vaddr, pcdev_info.size, OM_ACPU_CFG_PCDEV_CB, OM_ACPU_DATA);

	if (ppm_handle == CP_AGENT_IND_PORT_HANDLE) {
		g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].send_start_slice = bsp_get_slice_value();		
	}
	
    send_ret = cpm_com_send(logic_port, pcdev_info.p_vaddr, pcdev_info.p_paddr, pcdev_info.size);
    if (CPM_SEND_ERR == send_ret) /* 当前通道已经发送失败 */
    {
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].send_err_num++;
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].send_err_len += pcdev_info.size;
    } else if (CPM_SEND_FUNC_NULL == send_ret) /* 当前通道逻辑发送函数为空，扔掉所有数据 */
    {
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].ppm_discard_num++;
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].ppm_discard_len += pcdev_info.size;
    } else if (CPM_SEND_PARA_ERR == send_ret) /* 发送数据获取实地址异常 */
    {
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].ppm_get_virt_err++;
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].ppm_get_virt_send_len += pcdev_info.size;
    } else if (CPM_SEND_AYNC == send_ret)  // 增加cpm错误码
    {
        send_succ_flag = true;
        async_send_flag = true;
        ret = BSP_OK;
    } else if (CPM_SEND_OK == send_ret) {
        send_succ_flag = true;
    } else {
        diag_error("cpm_com_send return Error(0x%x)\n", (s32)send_ret);
    }

    /* 出错或者从NetLink Socket发出去时释放内存，只有USB发送时需要等待readdone */
    if (async_send_flag != true) {
        buff.virt_addr = pcdev_info.p_vaddr;
        buff.phy_addr = pcdev_info.p_paddr;
        buff.length = pcdev_info.size;

        ret = ppm_pcdev_rls_read_buff(udi_handle, &buff);
        if (BSP_OK != ret) {
            g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].read_done_err_num++;
            g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].read_done_err_len += pcdev_info.size;
            diag_error("read pcdev done return Error:0x%x\n", (s32)ret);
        }
    }

    if ((BSP_OK == ret) && (true == send_succ_flag)) {
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].send_data_num++;
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[ppm_handle].send_real_len += pcdev_info.size;
    }

    return BSP_OK;
}
/*
 * 函 数 名: ppm_pcdev_rls_cfg_read_buff
 * 功能描述:释放PCDEV 的读buff
 * 输入参数: UdiHandle:设备句柄
 *                        vir_addr: 虚拟地址
 *                        phy_addr: 物理地址
 *                        size:释放的内存大小
 * 输出参数: 无
 * 返 回 值: BSP_ERROR/BSP_OK
 */
void ppm_pcdev_rls_cfg_read_buff(ppm_buff_info_s *buff)
{
    if (g_ppm_cp_agent_ctrl.reset_buff == (char *)buff->virt_addr) {
        diag_crit("reset buff no rls\n");
        return;
    }

    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].rls_buff_num++;
    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].rls_buff_len += buff->length;

    ppm_pcdev_rls_read_buff(g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_CFG_PORT_HANDLE], buff);
}
/*
 * 函 数 名: ppm_pcdev_rls_ind_read_buff
 * 功能描述:释放PCDEV 的读buff
 * 输入参数: UdiHandle:设备句柄
 *                        vir_addr: 虚拟地址
 *                        phy_addr: 物理地址
 *                        size:释放的内存大小
 * 输出参数: 无
 * 返 回 值: BSP_ERROR/BSP_OK
 */
void ppm_pcdev_rls_ind_read_buff(ppm_buff_info_s *buff)
{
	g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].send_end_slice = bsp_get_slice_value();
	if ((g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].send_end_slice -
		g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].send_start_slice) > 10000) {
			diag_error("warning: send slow,start_slice=0x%x, end_slice=0x%x\n",
				g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].send_start_slice,
				g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].send_end_slice);
		}
		
    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].rls_buff_num++;
    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].rls_buff_len += buff->length;

    ppm_pcdev_rls_read_buff(g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_IND_PORT_HANDLE], buff);
}
/*
 * 函 数 名: ppm_pcdev_rls_read_buff
 * 功能描述:释放PCDEV的读buff
 * 输入参数: UdiHandle:设备句柄
 *                        vir_addr: 虚拟地址
 *                        phy_addr: 物理地址
 *                        size:释放的内存大小
 * 输出参数: 无
 * 返 回 值: BSP_ERROR/BSP_OK
 */
u32 ppm_pcdev_rls_read_buff(void *udi_handle, ppm_buff_info_s *buff)
{
    pcdev_wr_async_info_s rw_info = {0};
    u32 ret;

    if (NULL != udi_handle) {
        rw_info.p_vaddr = buff->virt_addr;
        rw_info.p_paddr = buff->phy_addr;
        rw_info.size = buff->length;
        rw_info.p_priv = NULL;

        ret = bsp_pcdev_ioctl(udi_handle, PCDEV_IOCTL_RETURN_BUFF, &rw_info);
        if (ret) {
            if (udi_handle == g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_CFG_PORT_HANDLE]) {
                g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].read_buff_free_err_num++;
                g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].read_buff_free_err_len += buff->length;
            } else {
                g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].read_buff_free_err_num++;
                g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].read_buff_free_err_len += buff->length;
            }
            /* 单独复位时由于内存不是pcdev的内存可能释放失败 */
            diag_crit("return buff reurn value:0x%x\n", ret);
            return ret;
        }
    }

    return ERR_MSP_SUCCESS;
}

void ppm_pcdev_cfg_status_cb(void *context)
{
    ap_cp_state_msg_s *state_msg = (ap_cp_state_msg_s *)context;

    if (PPM_PCDEV_DEV_LINK_DOWN == state_msg->state) {
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].cp_suspend_num++;
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].cp_suspend_slice = bsp_get_slice_value();
        diag_crit("Receive cp cfg pcdev out callback at slice 0x%x!\n",
                  g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].cp_suspend_slice);
    } else if (PPM_PCDEV_DEV_LINK_UP == state_msg->state) {
        g_ppm_cp_agent_ctrl.cp_state = PPM_PCDEV_DEV_LINK_UP;

        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].cp_ready_num++;
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].cp_ready_slice = bsp_get_slice_value();
        diag_crit("Receive cp cfg pcdev ready callback at slice 0x%x\n",
                  g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].cp_ready_slice);
    } else {
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].cp_state_err_num++;
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].cp_state_err_slice = bsp_get_slice_value();
        diag_error("State %d is Unknow, slice:0x%x\n", (s32)state_msg->state,
                   g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].cp_state_err_slice);
    }

    return;
}
/*
 * 函 数 名: ppm_pcdev_cfg_port_open
 * 功能描述: 用于初始化PCIE CDEV承载的OM CFG端口
 * 输入参数: 无
 * 输出参数: 无
 * 返 回 值: 无
 */
void ppm_pcdev_cfg_enum_done_cb(void)
{
    pcdev_read_buf_info_s buf_info = {};
    ppm_pcdev_dev_state_e port_status = PPM_PCDEV_DEV_LINK_UP;
    s32 ret = 0;

    if (g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_CFG_PORT_HANDLE]) {
        diag_error("The UDI Handle is not Null\n");
        return;
    }

    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].open_num++;
    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].open_slice = bsp_get_slice_value();

    /* open PCDEV IND通道 */
    g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_CFG_PORT_HANDLE] = bsp_pcdev_open(UDI_USB_ACM_GPS);
    if (!g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_CFG_PORT_HANDLE]) {
        diag_error("open pcdev fail\n");
        return;
    }

    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].open_ok_num++;
    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].open_ok_slice = bsp_get_slice_value();

    /* 分配PCDEV 使用的内存 */
    buf_info.buf_size = CP_AGENT_PCDEV_CFG_BUFF_SIZE;
    ret = bsp_pcdev_ioctl(g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_CFG_PORT_HANDLE], PCDEV_IOCTL_RELLOC_READ_BUFF,
                          (void *)&buf_info);
    if (ret) {
        diag_error("pcdev ioctl error,ret:0x%x\n", ret);
        return;
    }

    /* 注册OM使用的PCDEV读数据回调函数 */
    ret = bsp_pcdev_ioctl(g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_CFG_PORT_HANDLE], PCDEV_IOCTL_SET_READ_CB,
                          ppm_pcdev_cfg_ap_read_cb);
    if (ret) {
        diag_error("set read cb Failed, ret:0x%x\n", ret);
        return;
    }

    /* 注册OM使用的PCDEV写数据回调函数 */
    ret = bsp_pcdev_ioctl(g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_CFG_PORT_HANDLE], PCDEV_IOCTL_SET_WRITE_CB,
                          ppm_pcdev_cfg_ap_write_cb);
    if (ret) {
        diag_error("set write cb Failed, ret:0x%x\n", ret);
        return;
    }

    ret = ppm_pcdev_send_icc_msg(AP_CP_REQ_CFG_PORT_STATE, sizeof(port_status), (void *)&port_status);
    if (ret) {
        diag_error("send ready to cp fail, ret:0x%x\n", ret);
    }

    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].open_ok_end_num++;
    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].open_ok_end_slice = bsp_get_slice_value();

    diag_crit("pcdev cfg port open\n");
    return;
}
/*
 * 函 数 名: PPM_PcdevCfgDisableCb
 * 功能描述: PCIE虚拟串口disable回调
 * 输入参数: 无
 * 输出参数: 无
 * 返 回 值: 无
 */
void PPM_PcdevCfgDisableCb(void)
{
    s32 ret = 0;

    if (g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_CFG_PORT_HANDLE] != NULL) {
        ret = bsp_pcdev_close(g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_CFG_PORT_HANDLE]);
        if (ret) {
            diag_error("close cfg pcdev fail, ret:0x%x\n", ret);
        }
    }

    g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_CFG_PORT_HANDLE] = NULL;

    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].out_num++;
    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].out_slice = bsp_get_slice_value();
    diag_crit("cfg pcdev disable\n");
}
/*
 * 函 数 名: PPM_PcdevIndSetBuffInit
 * 功能描述: PCIE虚拟串口disable回调
 * 输入参数: 无
 * 输出参数: 无
 * 返 回 值: 无
 */
u32 PPM_PcdevIndSetBuffInit(pcdev_read_buf_set_info_s *buf_info)
{
    u32 index;
    u32 offset = 0;
    static u32 init_flag = 0;
    static u64 virt_addr;
    static u64 phy_addr;

    if (init_flag == 0) {
        ppm_cp_agent_socp_alloc(&virt_addr, &phy_addr, &buf_info->buf_size);
        if (virt_addr == 0 || phy_addr == 0 || buf_info->buf_size < CP_AGENT_PCDEV_SOCP_BUFF_SIZE) {
            diag_error("get socp buffer error phy %llx,ret:0x%x\n", phy_addr, buf_info->buf_size);
            return BSP_ERROR;
        }
    }

    buf_info->buf_size = CP_AGENT_PCDEV_IND_BUFF_SIZE;
    for (index = 0; index < MAX_DESC_NUM; index++) {
        if ((uintptr_t)g_usb_ind_buf_phy_addr == (phy_addr + (index + offset) * buf_info->buf_size)) {
            offset = 1;
        }
        buf_info->phy_buf_base[index] = phy_addr + (index + offset) * buf_info->buf_size;
        buf_info->vir_buf_base[index] = virt_addr + (index + offset) * buf_info->buf_size;
    }

    init_flag = 1;
    buf_info->buf_num = MAX_DESC_NUM;
    return BSP_OK;
}
/*
 * 函 数 名: ppm_pcdev_ind_enum_done_cb
 * 功能描述: PCIE虚拟串口可用回调函数
 * 输入参数: 无
 * 输出参数: 无
 * 返 回 值: 无
 */
void ppm_pcdev_ind_enum_done_cb(void)
{
    pcdev_read_buf_set_info_s buf_info = {};
    s32 ret = 0;

    if (g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_IND_PORT_HANDLE]) {
        diag_crit("The UDI Handle is not Null\n");
        return;
    }

    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].open_num++;
    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].open_slice = bsp_get_slice_value();

    /* open PCDEV IND通道 */
    g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_IND_PORT_HANDLE] = bsp_pcdev_open(UDI_USB_ACM_LTE_DIAG);
    if (!g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_IND_PORT_HANDLE]) {
        diag_error("open pcdev fail\n");
        return;
    }

    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].open_ok_num++;
    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].open_ok_slice = bsp_get_slice_value();

    /* 分配PCDEV 使用的内存 */ /* 内存块的个数PCDEV已经写死为128个，模块不能指定个数，只能指定每个的大小 */
    ret = PPM_PcdevIndSetBuffInit(&buf_info);
    if (ret) {
        diag_error("pcdev init buff failed,ret:0x%x\n", ret);
        return;
    }

    ret = bsp_pcdev_ioctl(g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_IND_PORT_HANDLE], PCDEV_IOCTL_SET_READ_BUFF,
                          (void *)&buf_info);
    if (ret) {
        diag_error("pcdev ioctl error,ret:0x%x\n", ret);
        return;
    }

    /* 注册OM使用的PCDEV写数据回调函数 */
    ret = bsp_pcdev_ioctl(g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_IND_PORT_HANDLE], PCDEV_IOCTL_SET_READ_CB,
                          ppm_pcdev_ind_ap_read_cb);
    if (ret) {
        diag_error("bsp_pcdev_ioctl Failed, ret:0x%x\n", ret);
        return;
    }

    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].open_ok_end_num++;
    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].open_ok_end_slice = bsp_get_slice_value();

    diag_crit("pcdev ind port open\n");
    return;
}
/*
 * 函 数 名: ppm_pcdev_ind_disable_cb
 * 功能描述: PCIE虚拟串口disable回调
 * 输入参数: 无
 * 输出参数: 无
 * 返 回 值: 无
 */
void ppm_pcdev_ind_disable_cb(void)
{
    s32 ret = 0;

    if (g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_IND_PORT_HANDLE] != NULL) {
        ret = bsp_pcdev_close(g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_IND_PORT_HANDLE]);
        if (ret) {
            diag_error("close ind pcdev fail, ret:0x%x\n", ret);
        }
    }

    g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_IND_PORT_HANDLE] = NULL;

    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].out_num++;
    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].out_slice = bsp_get_slice_value();
    diag_crit("ind pcdev disable\n");
}
/*
 * 函 数 名: ppm_pcdev_cfg_ap_write_cb
 * 功能描述: 用于处理PCIE CDEV承载的OM CFG端口的异步发送数据的回调
 * 输入参数: pucData:   需要发送的数据内容
 *                        data_len: 数据长度
 * 输出参数: 无
 * 返 回 值: 无
 */
void ppm_pcdev_cfg_ap_write_cb(char *virt_addr, char *phy_addr, s32 size)
{
    if (size < 0) {
        g_ppm_cp_agent_ctrl.cfg_write_len = 0;
    } else {
        g_ppm_cp_agent_ctrl.cfg_write_len = (u32)size;
    }

    osl_sem_up(&g_ppm_cp_agent_ctrl.cfg_sync_sem);

    return;
}

u32 ppm_pcdev_cfg_ap_send(unsigned char *virt_addr, u32 size)
{
    pcdev_wr_async_info_s w_info = {};
    s32 ret = 0;

    if (g_ppm_cp_agent_ctrl.cp_state != PPM_PCDEV_DEV_LINK_UP) {
        diag_error("cp is not ready, cp_state:0x%x\n", g_ppm_cp_agent_ctrl.cp_state);
        return ERR_MSP_PCDEV_LINK_DOWN;
    }

    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].rcv_tool_num++;
    g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].rcv_tool_len += size;

    OM_ACPU_DEBUG_CHANNEL_TRACE(0, (u8 *)virt_addr, size, OM_ACPU_CFG_AP2MDM, OM_ACPU_DATA);

    w_info.p_vaddr = virt_addr;
    w_info.size = size;
    w_info.p_paddr = NULL;

    ret = bsp_pcdev_ioctl(g_ppm_cp_agent_ctrl.p_handle[CP_AGENT_CFG_PORT_HANDLE], PCDEV_IOCTL_WRITE_ASYNC, &w_info);
    if (MDRV_OK == ret) /* 当前发送成功 */
    {
        /* 等待数据发送完成 */
        diag_debug("Ap2Mdm ret:0x%x\n", ret);
        osl_sem_down(&g_ppm_cp_agent_ctrl.cfg_sync_sem);
        if (g_ppm_cp_agent_ctrl.cfg_write_len != size) {
            g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].write_async_err_num++;
            g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].write_async_err_len += size;
            diag_error("pcdev readdone size:0x%x is diff from send size:0x%x\n", g_ppm_cp_agent_ctrl.cfg_write_len, size);
            return CPM_SEND_ERR;
        }

        diag_debug("Ap2Mdm 3\n");
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].write_async_ok_num++;
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].write_async_ok_len += size;

        return CPM_SEND_OK;
    } else /* 数据发送失败，可能会丢失工具配置 */
    {
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].write_async_err_num++;
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].write_async_err_len += size;
        diag_error("send data to modem fail, ret:0x%x, length:0x%x\n", ret, size);
        return CPM_SEND_ERR;
    }
}

void ppm_pcdev_cfg_suspend(void)
{
    ppm_pcdev_dev_state_e port_status = PPM_PCDEV_DEV_LINK_DOWN;
    s32 ret;

    ret = ppm_pcdev_send_icc_msg(AP_CP_REQ_CFG_PORT_STATE, sizeof(port_status), (void *)&port_status);
    if (ret) {
        diag_error("send cfg pcdev suspend msg to modem fail,ret:0x%x\n", ret);
    } else {
        diag_crit("send cfg suspend req\n");
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].suspend_req_num++;
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_CFG_PORT_HANDLE].suspend_req_slice = bsp_get_slice_value();
    }
    return;
}
void ppm_pcdev_ind_suspend(void)
{
    ppm_pcdev_dev_state_e port_status = PPM_PCDEV_DEV_LINK_DOWN;
    s32 ret;

    ret = ppm_pcdev_send_icc_msg(AP_CP_REQ_IND_PORT_STATE, sizeof(port_status), (void *)&port_status);
    if (ret) {
        diag_error("send ind pcdev suspend msg to modem fail,ret:0x%x\n", ret);
    } else {
        diag_crit("send ind suspend req\n");
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].suspend_req_num++;
        g_ppm_cp_agent_ctrl.cp_agent_debug_info[CP_AGENT_IND_PORT_HANDLE].suspend_req_slice = bsp_get_slice_value();
    }
    return;
}

/*
 * 函 数 名: ppm_pcdev_rcv_task
 * 功能描述: Pcdev接收工具数据任务
 * 输入参数:
 * 输出参数: 无
 * 返 回 值: 无
 */
int ppm_pcdev_rcv_task(void *para)
{
    u32 ret;
    s32 len;
    unsigned long lock_level;
    rw_buffer_s rw_buffer;

    for (;;) {
        osl_sem_down(&(g_ppm_cp_agent_ctrl.sem_id));

        COVERITY_TAINTED_SET((void *)&(g_ppm_cp_agent_ctrl.ring_buf.buf));

        diag_get_data_buffer(g_ppm_cp_agent_ctrl.ring_buf, &rw_buffer);
        if ((rw_buffer.size + rw_buffer.rb_size) == 0)
        {
            continue;
        }
        len = rw_buffer.size + rw_buffer.rb_size;

        ret = (u32)diag_ring_buffer_get(g_ppm_cp_agent_ctrl.ring_buf, rw_buffer,
                                g_ppm_cp_agent_ctrl.send_buf, len);
        if (ret)
        {
            spin_lock_irqsave(&g_ppm_cp_agent_ctrl.buf_lock, lock_level);
            diag_ring_buffer_flush(g_ppm_cp_agent_ctrl.ring_buf);
            spin_unlock_irqrestore(&g_ppm_cp_agent_ctrl.buf_lock, lock_level);

            continue;
        }

        ppm_cp_agent_dump_record(len);

        ret = (u32)ppm_pcdev_cfg_ap_send(g_ppm_cp_agent_ctrl.send_buf, len);
        if (ret) {
            diag_error("send data to modem fail,ret:0x%x\n", ret);
        }
    }
    
    return 0;
}

/*
 * 函 数 名: ppm_pcdev_rcv_tool_data
 * 功能描述: OM配置信息接收函数
 * 输入参数: pucBuffer:数据内容
 *                         length:数据长度
 * 输出参数: 无
 * 返 回 值: 无
 */
u32 ppm_pcdev_rcv_tool_data(u8 *data, u32 len)
{
    unsigned long lock;
    rw_buffer_s rw_buffer;
    u32 ret;

    if (g_ppm_cp_agent_ctrl.cp_state != PPM_PCDEV_DEV_LINK_UP) {
        diag_error("cp is not ready, cp_state:0x%x\n", g_ppm_cp_agent_ctrl.cp_state);
        return ERR_MSP_PCDEV_LINK_DOWN;
    }

    spin_lock_irqsave(&g_ppm_cp_agent_ctrl.buf_lock, lock);
    diag_get_idle_buffer(g_ppm_cp_agent_ctrl.ring_buf, &rw_buffer);
    if ((rw_buffer.size + rw_buffer.rb_size) < len) {
         spin_unlock_irqrestore(&g_ppm_cp_agent_ctrl.buf_lock, lock);
        diag_error("no space\n");
        g_ppm_cp_agent_ctrl.cp_agent_tool_debug_info.buff_full_num++;
        g_ppm_cp_agent_ctrl.cp_agent_tool_debug_info.buff_full_len += len;
        return ERR_MSP_GET_WRITE_BUFF_FAIL;

    }

    ret = (u32)diag_ring_buffer_put(g_ppm_cp_agent_ctrl.ring_buf, rw_buffer, data, (s32)len);
    spin_unlock_irqrestore(&g_ppm_cp_agent_ctrl.buf_lock, lock);
    COVERITY_TAINTED_SET((VOID *)&(g_ppm_cp_agent_ctrl.ring_buf.buf));
    if (ret) {
        g_ppm_cp_agent_ctrl.cp_agent_tool_debug_info.ringbuff_put_err_num++;
        g_ppm_cp_agent_ctrl.cp_agent_tool_debug_info.ringbuff_put_err_len += len;
        return ret; 
    }

    osl_sem_up(&(g_ppm_cp_agent_ctrl.sem_id));
    return ERR_MSP_SUCCESS;
}

static inline s32 PPM_PcdevIccCb(u32 channel_id, u32 len, void *context)
{
    ap_cp_msg_s icc_data = {};
    u32 ret = 0;

    if (channel_id != (ICC_CHN_APLUSB_IFC << 16 | APLUSB_IFC_FUNC_PPM)) {
        diag_error("channel id is err, channel_id:0x%x\n", channel_id);
        return ERR_MSP_INVALID_ID;
    }

    if (len > sizeof(icc_data)) {
        diag_error("icc len is invalid, 0x%x\n", len);
        return ERR_MSP_INALID_LEN_ERROR;
    }

    ret = (u32)bsp_icc_read(ICC_CHN_APLUSB_IFC << 16 | APLUSB_IFC_FUNC_PPM, (u8 *)&icc_data, len);
    if (ret != len) {
        diag_error("read icc fail, ret:0x%x\n", ret);
        return BSP_ERROR;
    }

    switch (icc_data.msg_id) {
        case CP_AP_REQ_PORT_SWITCH:
            ppm_ap_port_switch_read_cb((void *)&icc_data);
            break;
        case CP_AP_REQ_CFG_PORT_STATE:
            ppm_pcdev_cfg_status_cb((void *)&icc_data);
            break;
        case CP_AP_REQ_CONN_STATE:
            ppm_pcdev_conn_state((void *)&icc_data);
            break;

        default:
            diag_error("msg id is error, msg_id:0x%x\n", icc_data.msg_id);
            return ERR_MSP_INVALID_ID;
    }

    return ERR_MSP_SUCCESS;
}

void ppm_pcdev_conn_state(void *context)
{
    ap_cp_conn_state_msg_s *conn_state = (ap_cp_conn_state_msg_s *)context;

    if (CONN_STATE_CONNECT == conn_state->state) {
        g_ppm_cp_agent_ctrl.conn_state = conn_state->state;
        diag_crit("rev diag connect msg\n");
    } else if (CONN_STATE_DISCONNECT == conn_state->state) {
        g_ppm_cp_agent_ctrl.conn_state = conn_state->state;
        diag_crit("rev diag disconnect msg\n");
    } else {
        diag_error("rev diag state error, state:0x%x\n", conn_state->state);
    }
}
void ppm_pcdev_event_reg(void)
{
    s32 ret;

    ret = bsp_icc_event_register((ICC_CHN_APLUSB_IFC << 16) | APLUSB_IFC_FUNC_PPM, (read_cb_func)PPM_PcdevIccCb,
                                 (void *)NULL, (void *)NULL, (void *)NULL);
    if (ret) {
        diag_error("icc_event_register fail, channel id:0x%x 0x%x\n", (ICC_CHN_APLUSB_IFC << 16) | APLUSB_IFC_FUNC_PPM,
                   ret);
        return;
    }

    diag_debug("register icc event success\n");

    return;
}

u32 ppm_pcdev_send_icc_msg(u32 msg_id, u32 len, void *context)
{
    ap_cp_msg_s msg = {};
    u32 ret = 0;
    u32 send_len = 0;

    if (len > PPM_PCDEV_ICC_MSG_LEN_MAX) {
        diag_error("msg len error, length:0x%x\n", len);
        return ERR_MSP_INALID_LEN_ERROR;
    }

    msg.msg_id = msg_id;
    msg.length = len;
    if (memcpy_s(msg.msg_data, sizeof(msg.msg_data), context, len)) {
        diag_error("memcpy_s error\n");
        return ERR_MSP_MEMCPY_S_ERROR;
    }

    send_len = sizeof(msg.msg_id) + sizeof(msg.length) + len;
    ret = (u32)bsp_icc_send(ICC_CPU_APLUSB, (ICC_CHN_APLUSB_IFC << 16) | APLUSB_IFC_FUNC_PPM, (u8 *)&msg, send_len);
    if (send_len != ret) {
        diag_error("send ready to ap fail, ret:0x%x\n", ret);
        return ERR_MSP_DIAG_SEND_MSG_FAIL;
    }

    return ERR_MSP_SUCCESS;
}

/*
 * 函 数 名: ppm_pcdev_port_init
 * 功能描述: PCIE承载的虚拟端口通道的初始化:包括OM IND、OM CNF等端口
 * 输入参数: 无
 * 输出参数: 无
 * 返 回 值: BSP_OK   - 初始化成功
 *                     BSP_ERROR  - 初始化失败
 */
u32 ppm_pcdev_port_init(void)
{
    OSL_TASK_ID task_id;
    u32 ret = 0;
    u8 reset_data[] = {
        0x7e, 0x00, 0x12, 0x00, 0x01, 0x03, 0xf9, 0x79, 0xf7, 0x01, 0x4a, 0x23, 0xe6, 0x29,
        0x00, 0x40, 0x01, 0x10, 0x10, 0x00, 0x00, 0x00, 0x1c, 0x00, 0x01, 0x00, 0x00, 0x40,
        0x01, 0x10, 0xfb, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x71, 0xe7, 0x7e,
    };

    g_ppm_cp_agent_ctrl.cp_state = PPM_PCDEV_DEV_LINK_DOWN;

    /* cpagent ring buff init */
    g_ppm_cp_agent_ctrl.send_buf = (char *)osl_malloc(CP_AGENT_RCV_PKT_SIZE);
    if (g_ppm_cp_agent_ctrl.send_buf == NULL) {
        diag_error("malloc send buff fail\n");
        return ERR_MSP_INIT_FAILURE;
    }

    g_ppm_cp_agent_ctrl.ring_buf = diag_ring_buffer_create(CP_AGENT_RCV_BUFFER_SIZE);
    if (NULL == g_ppm_cp_agent_ctrl.ring_buf) {

        diag_error("creat ringBuffer fail\n");
        return ERR_MSP_INIT_FAILURE;
    }

    osl_sem_init(0, &(g_ppm_cp_agent_ctrl.sem_id));
    spin_lock_init(&g_ppm_cp_agent_ctrl.buf_lock);

    /* 注册OM配置数据接收自处理任务 */
    ret = (u32)osl_task_init("rev_task", 76, 8096, (OSL_TASK_FUNC)ppm_pcdev_rcv_task, NULL, &task_id);
    if (ret) {
        diag_error("create rev task fail\n");
        return ERR_MSP_INIT_FAILURE;
    }

    pcie_icc_valid_register(ppm_pcdev_event_reg);

    /* PCIE CDEV 承载的OM主动上报端口的初始化 */
    ret = mdrv_pcdev_reg_enumdonecb(ppm_pcdev_ind_enum_done_cb);
    if (ret) {
        diag_error("reg ind pcdev enum done cb fail,ret:0x%x\n", ret);
        return ret;
    }

    ret = mdrv_pcdev_reg_disablecb(ppm_pcdev_ind_disable_cb);
    if (ret) {
        diag_error("reg ind pcdev disable cb fail,ret:0x%x\n", ret);
        return ret;
    }

    /* PCIE CDEV 承载的OM配置端口的初始化 */
    osl_sem_init(0, &g_ppm_cp_agent_ctrl.cfg_sync_sem);
    cpm_logic_rcv_reg(CPM_OM_CFG_COMM, (cpm_rcv_cb)ppm_pcdev_rcv_tool_data);
    ret = mdrv_pcdev_reg_enumdonecb(ppm_pcdev_cfg_enum_done_cb);
    if (ret) {
        diag_error("reg cfg pcdev enum done cb fail,ret:0x%x\n", ret);
        return ret;
    }

    ret = mdrv_pcdev_reg_disablecb(PPM_PcdevCfgDisableCb);
    if (ret) {
        diag_error("reg cfg pcdev disable cb fail,ret:0x%x\n", ret);
        return ret;
    }

    g_ppm_cp_agent_ctrl.reset_buff = (char *)osl_malloc(CP_AGENT_MODEM_RESET_MSG_LEN);
    if (NULL == g_ppm_cp_agent_ctrl.reset_buff) {
        diag_error("malloc reset buff fail\n");
        return ERR_MSP_DIAG_ALLOC_MALLOC_FAIL;
    }

    memcpy_s(g_ppm_cp_agent_ctrl.reset_buff, CP_AGENT_MODEM_RESET_MSG_LEN, reset_data, sizeof(reset_data));

    ret = (u32)bsp_reset_cb_func_register("DIAG", ppm_cp_agent_modem_reset_cb, 0, DRV_RESET_CB_PIOR_DIAG);
    if (ret) {
        diag_error("register reset cb fail, ret:0x%x\n", ret);
    }

    ret = ppm_cp_agent_socp_init();
    if (ret) {
        diag_error("cp agent socp init failed\n");
    }

    g_ppm_cp_agent_ctrl.dump_area =
        (ppm_cp_agent_dump_s *)bsp_dump_register_field(DUMP_MODEMAP_DIAG_PPM, "diag_ppm",
                                                       PPM_CP_AGENT_DUMP_PACKET_NUM * sizeof(ppm_cp_agent_dump_s), 0);

    if (g_ppm_cp_agent_ctrl.dump_area == NULL) {
        diag_error("register diag ppm field alloc failed\n");
    }

    diag_crit("cp agent init ok\n");
    return BSP_OK;
}
int ppm_cp_agent_send_reset_data(void)
{
    u32 ret = ERR_MSP_SUCCESS;
    u8 *phy_addr = NULL;

    /* if diag is connect report reset msg, other no report */
    if ((CONN_STATE_CONNECT == g_ppm_cp_agent_ctrl.conn_state) && (g_ppm_cp_agent_ctrl.reset_buff != NULL)) {
        phy_addr = (u8 *)virt_to_phys(g_ppm_cp_agent_ctrl.reset_buff);

        ret = cpm_com_send(CPM_OM_CFG_COMM, g_ppm_cp_agent_ctrl.reset_buff, phy_addr, CP_AGENT_MODEM_RESET_MSG_LEN);
        if ((ret != CPM_SEND_AYNC) && (ret != CPM_SEND_OK)) {
            diag_error("send modem reset msg fail, ret:0x%x\n", ret);
        } else {
            diag_crit("send modem reset msg success\n");
        }
    }

    return ERR_MSP_SUCCESS;
}

int ppm_cp_agent_modem_reset_cb(drv_reset_cb_moment_e param, int user_data)
{
    int ret = ERR_MSP_INVALID_ID;

    if (param == MDRV_RESET_CB_BEFORE) {
        ret = ppm_cp_agent_send_reset_data();
        g_ppm_cp_agent_ctrl.conn_state = CONN_STATE_DISCONNECT;
    } else if (param == MDRV_RESET_CB_AFTER) {
        ret = ppm_pcdev_send_icc_msg(AP_CP_REQ_PORT_SYNC, sizeof(g_diag_port_cfg.enPortNum), (void *)&g_diag_port_cfg.enPortNum);
        if (ret) {
            diag_error("send port sync req fail,ret:0x%x\n", ret);
        }
    }

    return ret;
}

void ppm_pcdev_debug_info_show(unsigned int type)
{
    diag_crit("cp state:0x%x\n", g_ppm_cp_agent_ctrl.cp_state);

    if ((type != CP_AGENT_IND_PORT_HANDLE) && (type != CP_AGENT_CFG_PORT_HANDLE)) {
        diag_error("type error, ind type 0, cfg type 1\n");
    }

    diag_crit("open pcdev handle num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].open_num);
    diag_crit("open pcdev handle slice:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].open_slice);
    diag_crit("open pcdev handle ok num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].open_ok_num);
    diag_crit("open pcdev handle ok slice:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].open_ok_slice);
    diag_crit("open pcdev handle ok end num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].open_ok_end_num);
    diag_crit("open pcdev handle ok end slice:0x%x\n\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].open_ok_end_slice);

    diag_crit("pcdev disable num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].out_num);
    diag_crit("pcdev disable slice:0x%x\n\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].out_slice);

    diag_crit("cp suspend num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].cp_suspend_num);
    diag_crit("cp suspend slice:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].cp_suspend_slice);
    diag_crit("cp ready num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].cp_ready_num);
    diag_crit("cp ready slice:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].cp_ready_slice);
    diag_crit("cp state err num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].cp_state_err_num);
    diag_crit("cp state err slice:0x%x\n\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].cp_state_err_slice);

    diag_crit("send suspend req num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].suspend_req_num);
    diag_crit("send suspend req slice:0x%x\n\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].suspend_req_slice);

    diag_crit("cpm send err num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].send_err_num);
    diag_crit("cpm send err len:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].send_err_len);
    diag_crit("cpm send func is null num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].ppm_discard_num);
    diag_crit("cpm send func is null len:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].ppm_discard_len);
    diag_crit("cpm send parm err num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].ppm_get_virt_err);
    diag_crit("cpm send parm err len:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].ppm_get_virt_send_len);

    diag_crit("rev cp data num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].rcv_data_num);
    diag_crit("rev cp data len:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].rcv_data_len);
    diag_crit("get rd buff fail num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].get_buff_err_num);
    diag_crit("send data sum num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].send_data_num);
    diag_crit("send data sum len:0x%x\n\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].send_real_len);
    diag_crit("rls buff num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].rls_buff_num);
    diag_crit("rls buff len:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].rls_buff_len);
    diag_crit("rls buff err num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].read_buff_free_err_num);
    diag_crit("rls buff err len:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].read_buff_free_err_len);
    diag_crit("read done err num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].read_done_err_num);
    diag_crit("read done err len:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].read_done_err_len);

    diag_crit("rev tools data num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].rcv_tool_num);
    diag_crit("rev tools data len:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].rcv_tool_len);
    diag_crit("write async to cp Ok num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].write_async_ok_num);
    diag_crit("write async to cp Ok len:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].write_async_ok_len);
    diag_crit("write async to cp ok num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].write_async_err_num);
    diag_crit("write async to cp ok len:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_debug_info[type].write_async_err_len);

    return;
}

void ppm_pcdev_cfg_info_show(void)
{
    diag_crit("ring buff not enough num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_tool_debug_info.buff_full_num);
    diag_crit("ring buff not enough len:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_tool_debug_info.buff_full_len);
    diag_crit("put buff err num:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_tool_debug_info.ringbuff_put_err_num);
    diag_crit("put buff err len:0x%x\n", g_ppm_cp_agent_ctrl.cp_agent_tool_debug_info.ringbuff_put_err_len);

    return;
}

/*
 * 函 数 名: ppm_cp_agent_dump_record
 * 功能描述: 记录从pcdev收到的信息到dump中
 * 输入参数:  记录长度
 * 输出参数: 无
 */
void ppm_cp_agent_dump_record(u32 length)
{
    static u32 total_len = 0;
    static u32 pkt_num = 0;
    ppm_cp_agent_dump_s *dump_area = NULL;

    if (g_ppm_cp_agent_ctrl.dump_area != NULL) {
        dump_area = g_ppm_cp_agent_ctrl.dump_area + pkt_num % PPM_CP_AGENT_DUMP_PACKET_NUM;
        total_len += length;
        pkt_num++;
        dump_area->slice = bsp_get_slice_value();
        dump_area->total_len = total_len;
        dump_area->pkt_len = length;
        dump_area->total_pkt = pkt_num;
    }
}
