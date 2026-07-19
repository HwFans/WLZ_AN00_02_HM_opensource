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

#include <osl_types.h>

#include <linux/device.h>
#include <linux/of_platform.h>
#include <linux/of_reserved_mem.h>
#include <linux/of_fdt.h>
#include <linux/dma-mapping.h>

#include "OmCpAgentSocp.h"
#include "diag_system_debug.h"


/*
 * 2 全局变量定义
 */
struct platform_device *modem_socp_pdev;
static int socp_driver_probe(struct platform_device *pdev)
{
    dma_set_mask_and_coherent(&pdev->dev, DMA_BIT_MASK(64));  //lint !e598 !e648
    modem_socp_pdev = pdev;

    return BSP_OK;
}

static const struct of_device_id socp_dev_of_match[] = {
    {
        .compatible = "hisilicon,socp_balong_app",
        .data = NULL,
    },
    {},
};

static struct platform_driver socp_driver = {
        .driver = {
                   .name = "modem_socp",
                   .owner = THIS_MODULE,
                   .of_match_table = socp_dev_of_match,
        },
        .probe = socp_driver_probe,
};

/*
 * 3 外部引用声明
 */

/*
 * 4 函数实现
 */

/*
 * 函 数 名: ppm_cp_agent_socp_init
 * 功能描述: 用于获取socp的保留内存，注册设备
 * 输入参数:
 * 输出参数: 无
 * 返 回 值: BSP_ERROR/BSP_OK
 */
int ppm_cp_agent_socp_init(void)
{
    int ret;
    ret = platform_driver_register(&socp_driver);
    if (ret) {
        diag_error("ap socp register device err %x\n", ret);
        return ret;
    }

    return OK;
}
/*
 * 函 数 名: ppm_cp_agent_socp_alloc
 * 功能描述: 用于获取socp的保留内存，从dma中申请
 * 输入参数:
 *           out void* vir:虚拟地址
 *           out void* phy:物理地址
 *           out u32* size:申请内存大小
 * 输出参数: 无
 * 返 回 值: BSP_ERROR/BSP_OK
 */
void ppm_cp_agent_socp_alloc(u64 *vir, u64 *phy, u32 *size)
{
    dma_addr_t phy_addr = 0;
    u8 *virt_addr = NULL;
    
   if (NULL == modem_socp_pdev) {
        diag_error("pdev is null\n");
        return;
    }
    virt_addr = (u8 *)dma_alloc_coherent(&modem_socp_pdev->dev, (size_t)CP_AGENT_PCDEV_SOCP_BUFF_SIZE, &phy_addr,
                                      GFP_KERNEL);
    if (NULL == virt_addr) {
        diag_error("dma alloc buffer failed\n");
        return;
    }

    *vir = (uintptr_t)(u64 *)virt_addr;
    *size = CP_AGENT_PCDEV_SOCP_BUFF_SIZE;
    *phy = (uintptr_t)phy_addr;
    return;
}

