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
#include <linux/dma-mapping.h>
#include <linux/of_device.h>
#include <linux/jiffies.h>
#include <linux/atomic.h>
#include <asm/io.h>
#include <bsp_pcie.h>
#include <bsp_slice.h>
#include "../../adrv/adrv.h"
#include "dump_mdmext_area.h"
#include "dump_mdmext_pcie_comm.h"
#include "dump_mdmext_debug.h"
#include "dump_mdmext_core.h"
#include "dump_mdmext_comm.h"
#undef THIS_MODU
#define THIS_MODU mod_dump

struct dump_mdmext_area_ctrl_info_s g_dump_mdmext_area_ctrl;

void dump_mdmext_save_rdr_baseinfo(u32 rdr_mod_id, const char* desc, u32 desc_len)
{
    struct dump_mdmext_struct_s * dump_mdmext_stru = g_dump_mdmext_area_ctrl.virt_backup_addr;

    if(dump_mdmext_stru != NULL ) {
        dump_error("save global info\n");
        dump_mdmext_stru->base_info.modid = rdr_mod_id;
        dump_mdmext_stru->base_info.timestamp = bsp_get_slice_value();
        if(desc != NULL && desc_len != 0)
        if(EOK != memcpy_s(dump_mdmext_stru->base_info.e_desc,sizeof(dump_mdmext_stru->base_info.e_desc),desc,desc_len)){
            dump_error("err\n");
        }
    }
}
void dump_mdmext_rdr_tophead_int(void)
{
    struct dump_mdmext_struct_s * dump_mdmext_stru = g_dump_mdmext_area_ctrl.virt_backup_addr;
    if(dump_mdmext_stru != NULL){
        dump_mdmext_stru->area_info[0].length = DUMP_MDMEXT_AREA_PHONE_AP_SIZE;
        dump_mdmext_stru->area_info[0].offset = DUMP_MDMEXT_BASEINFO_SIZE;
        dump_mdmext_stru->top_head.area_number = 1;
    }

}

void dump_mdmext_save_backup_mntn(const char* path)
{
    char file_name[128] = {0};
    dump_error("enter save back mntn\n");
    if(0 > snprintf_s(file_name, sizeof(file_name), sizeof(file_name) - 1,"%s%s", path, "modem_dump_backup.bin")){
        dump_error("format err\n");
        return;
    }

    if(g_dump_mdmext_area_ctrl.virt_backup_addr != NULL ) {
        (void)dump_mdmext_save_file(file_name,(void*)(uintptr_t)(g_dump_mdmext_area_ctrl.virt_backup_addr),DUMP_MDMEXT_AREA_SIZE,DUMP_MDMEXT_AREA_SIZE,false);
        dump_error("save back mntn\n");
    }

}

u32 dump_mdmext_get_area_info(u64 sub_sys, struct dump_mdmext_area_mntn_addr_info_s *area_info)
{
    UNUSED(sub_sys);
    if (!g_dump_mdmext_area_ctrl.initState) {
        return -1;
    }

    area_info->vaddr = (void *)g_dump_mdmext_area_ctrl.virt_backup_addr + DUMP_MDMEXT_BASEINFO_SIZE;
    area_info->paddr = (void *)(uintptr_t)g_dump_mdmext_area_ctrl.phy_backup_addr + DUMP_MDMEXT_BASEINFO_SIZE;
    area_info->len = DUMP_MDMEXT_AREA_PHONE_AP_SIZE;

    return 0;
}

void dump_mdmext_fill_pcie_status(bool status)
{
    void *dst_addr = NULL;
    void *src_addr = NULL;
    int i = 0;
    u32 value;
    u32 start_slice = 0;

    dump_error("status :0x%x,slice :0x%x\n", status, bsp_get_slice_value());
    if (status) /* 建链 */
    {
        /* pcie bar 内存获取 */
        g_dump_mdmext_area_ctrl.phy_base_addr = bsp_pcie_rc_get_bar_addr(PCIE_BAR_DUMP);
        if (!g_dump_mdmext_area_ctrl.phy_base_addr) {
            dump_error("get bar addr failed,%d\n", PCIE_BAR_DUMP);
            return;
        }
        g_dump_mdmext_area_ctrl.base_len = bsp_pcie_rc_get_bar_size(PCIE_BAR_DUMP);
        g_dump_mdmext_area_ctrl.virt_base_addr =
            (struct dump_mdmext_struct_s *)ioremap(g_dump_mdmext_area_ctrl.phy_base_addr,
                                                   g_dump_mdmext_area_ctrl.base_len);

        if (NULL == g_dump_mdmext_area_ctrl.virt_base_addr)
            dump_error("memory map failed!\n");
        else {
            dump_eng_err("virt addr :0x%p,phy addr :0x%lx,length :0x%lx\n", g_dump_mdmext_area_ctrl.virt_base_addr,
                         g_dump_mdmext_area_ctrl.phy_base_addr, g_dump_mdmext_area_ctrl.base_len);
            if (NULL == g_dump_mdmext_area_ctrl.virt_backup_addr) {
                return;
            }
            /* ep data copy to rc */
            start_slice = bsp_get_slice_value();
            src_addr = (void *)g_dump_mdmext_area_ctrl.virt_base_addr;
            dst_addr = (void *)g_dump_mdmext_area_ctrl.virt_backup_addr;
            dump_error("base info,src :0x%p,dst :0x%p,len : 0x%x\n", src_addr, dst_addr, DUMP_MDMEXT_BASEINFO_SIZE);
            for (i = 0; i < DUMP_MDMEXT_BASEINFO_SIZE; i += 4) {
                value = readl(src_addr + i);
                *(u32 *)(dst_addr + i) = value;
            }
            dump_error("base info init success,slice 0x%x\n", bsp_get_slice_value() - start_slice);
        }
    } else {
        if (NULL != g_dump_mdmext_area_ctrl.virt_base_addr)
            iounmap(g_dump_mdmext_area_ctrl.virt_base_addr);
        g_dump_mdmext_area_ctrl.phy_base_addr = 0;
        g_dump_mdmext_area_ctrl.virt_base_addr = NULL;
        g_dump_mdmext_area_ctrl.base_len = 0;
    }
    atomic_set(&g_dump_mdmext_area_ctrl.pcieState, status);
    return;
}
int dump_mdmext_get_dma_rc_addr(struct dump_mdmext_dma_rc_addr_info_s *area_info)
{
    if (!g_dump_mdmext_area_ctrl.initState) {
        return -1;
    }

    if (NULL != area_info) {
        area_info->paddr = g_dump_mdmext_area_ctrl.dma_rc_phy_addr;
        area_info->len = g_dump_mdmext_area_ctrl.dma_rc_size;
        area_info->vaddr = g_dump_mdmext_area_ctrl.dma_rc_addr;
        return 0;
    }
    return -1;
}

int dump_mdmext_backup_mntn_data(void)
{
    void *dst_addr = NULL;
    void *src_addr = NULL;
    int i = 0;
    u32 value;
    u32 start_slice = 0;

    if (!atomic_read(&g_dump_mdmext_area_ctrl.pcieState)) {
        dump_error("pcie is out link!\n");
        return -1;
    }

    if (NULL == g_dump_mdmext_area_ctrl.virt_base_addr || NULL == g_dump_mdmext_area_ctrl.virt_backup_addr) {
        dump_error("virt_base_addr is null!\n");
        return -1;
    }

    dump_error("pcie wakeup start [0x%x]\n", bsp_get_slice_value());
    if (bsp_pcie_rc_vote_lock_timeout(PCIE_USER_DUMP, msecs_to_jiffies(DUMP_MDMEXT_PCIE_VOTE_TIME))) {
        dump_error("pcie wakeup end   [0x%x]\n", bsp_get_slice_value());
        dump_error("wakeup pcie error!\n");
        return -1;
    }
    dump_error("pcie wakeup end   [0x%x]\n", bsp_get_slice_value());
    /* rc data copy to ep */
    start_slice = bsp_get_slice_value();
    src_addr = (void *)g_dump_mdmext_area_ctrl.virt_backup_addr + DUMP_MDMEXT_BASEINFO_SIZE;
    dst_addr = (void *)g_dump_mdmext_area_ctrl.virt_base_addr + DUMP_MDMEXT_BASEINFO_SIZE;
    dump_eng_err("src :0x%p,dst :0x%p,len : 0x%x\n", src_addr, dst_addr, DUMP_MDMEXT_AREA_PHONE_AP_SIZE);
    for (i = 0; i < DUMP_MDMEXT_AREA_PHONE_AP_SIZE; i += 4) {
        if (atomic_read(&g_dump_mdmext_area_ctrl.pcieState)) {
            value = *(u32 *)(src_addr + i);
            writel(value, (dst_addr + i));
        }
    }

    dump_error("rc data copy to ep success,slice 0x%x\n", bsp_get_slice_value() - start_slice);
    /* ep data copy to rc */
    start_slice = bsp_get_slice_value();
    src_addr = (void *)g_dump_mdmext_area_ctrl.virt_base_addr;
    dst_addr = (void *)g_dump_mdmext_area_ctrl.virt_backup_addr;
    dump_eng_err("base info,src :0x%p,dst :0x%p,len : 0x%x\n", src_addr, dst_addr, DUMP_MDMEXT_BASEINFO_SIZE);
    for (i = 0; i < DUMP_MDMEXT_BASEINFO_SIZE; i += 4) {
        if (atomic_read(&g_dump_mdmext_area_ctrl.pcieState)) {
            value = readl(src_addr + i);
            *(u32 *)(dst_addr + i) = value;
        }
    }
    /* ep data copy to rc */
    start_slice = bsp_get_slice_value();
    src_addr = (void *)g_dump_mdmext_area_ctrl.virt_base_addr;
    dst_addr = (void *)g_dump_mdmext_area_ctrl.virt_backup_addr;
    dump_eng_err("mdmkernel info,src :0x%p,dst :0x%p,len : 0x%x\n", src_addr, dst_addr,
                 (DUMP_MDMEXT_DUMP_BAR_SIZE - DUMP_MDMEXT_AREA_SIZE));
    for (i = DUMP_MDMEXT_AREA_SIZE; i < DUMP_MDMEXT_DUMP_BAR_SIZE; i += 4) {
        if (atomic_read(&g_dump_mdmext_area_ctrl.pcieState)) {
            value = readl(src_addr + i);
            *(u32 *)(dst_addr + i) = value;
        }
    }
    dump_error("ep data copy to rc success,slice 0x%x\n", bsp_get_slice_value() - start_slice);
    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_BACKUP_DATA2MNTN, bsp_get_slice_value());

    return 0;
}
void dump_mdmext_area_reset(void)
{
    void *dst_addr = NULL;
    u32 len = 0;

    len = DUMP_MDMEXT_DUMP_BAR_SIZE - DUMP_MDMEXT_AREA_SIZE;
    dst_addr = (void *)g_dump_mdmext_area_ctrl.virt_backup_addr + DUMP_MDMEXT_AREA_SIZE;
    if (memset_s(dst_addr, (DUMP_MDMEXT_DUMP_BAR_SIZE - DUMP_MDMEXT_AREA_SIZE), 0, len)) {
        dump_error("error!\n");
    }
    dump_error("finished!\n");
    return;
}

void dump_mdmext_backup_mntn_data_to_dma_rc(void)
{
    void *src_addr = NULL;
    void *dst_addr = NULL;
    if (!g_dump_mdmext_area_ctrl.initState) {
        dump_error("init state error");
        return;
    }

    src_addr = (void *)g_dump_mdmext_area_ctrl.virt_backup_addr + DUMP_MDMEXT_BASEINFO_SIZE;
    dst_addr = (void *)g_dump_mdmext_area_ctrl.dma_rc_addr;
    if (memcpy_s(dst_addr, g_dump_mdmext_area_ctrl.dma_rc_size, src_addr, DUMP_MDMEXT_AREA_PHONE_AP_SIZE)) {
        dump_error("error!\n");
        return;
    }
    dump_error("success!\n");

    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_BACKUP_MNTN2_DMA_RC, bsp_get_slice_value());
    return;
}

void dump_mdmext_fill_mntn_addr(struct dump_mdmext_area_mntn_addr_info_s *area_info)
{
    if (NULL != area_info) {
        g_dump_mdmext_area_ctrl.phy_base_addr = (unsigned long)(uintptr_t)area_info->paddr;
        g_dump_mdmext_area_ctrl.virt_base_addr = area_info->vaddr;
        g_dump_mdmext_area_ctrl.base_len = area_info->len;
    } else {
        dump_error("area_info is null\n");
    }
    return;
}

void dump_mdmext_get_mntn_addr_info(struct dump_mdmext_area_mntn_addr_info_s *area_info)
{
    area_info->paddr = (void *)(uintptr_t)g_dump_mdmext_area_ctrl.phy_base_addr;
    area_info->vaddr = g_dump_mdmext_area_ctrl.virt_base_addr;
    area_info->len = g_dump_mdmext_area_ctrl.base_len;
    return;
}
void dump_mdmext_get_backup_mntn_addr_info(struct dump_mdmext_area_mntn_addr_info_s *area_info)
{
    area_info->paddr = (void *)(uintptr_t)g_dump_mdmext_area_ctrl.phy_backup_addr;
    area_info->vaddr = g_dump_mdmext_area_ctrl.virt_backup_addr;
    area_info->len = g_dump_mdmext_area_ctrl.backup_len;
    return;
}

int dump_mdmext_get_syserr_para(u32 *modid, u32 *arg1, u32 *arg2)
{
    if (!atomic_read(&g_dump_mdmext_area_ctrl.pcieState)) {
        dump_error("pcieState is error\n");
        return -1;
    }
    if (NULL != modid)
        *modid = (u32)readl((void *)(&g_dump_mdmext_area_ctrl.virt_base_addr->base_info.modid));
    if (NULL != arg1)
        *arg1 = (u32)readl((void *)(&g_dump_mdmext_area_ctrl.virt_base_addr->base_info.arg1));
    if (NULL != arg2)
        *arg2 = (u32)readl((void *)(&g_dump_mdmext_area_ctrl.virt_base_addr->base_info.arg2));
    if ((modid != NULL) && (arg1 != NULL) && (arg2 != NULL)) {
        dump_error("modid= 0x%x arg1= 0x%x arg2= 0x%x\n", *modid, *arg1, *arg2);
    }

    return 0;
}

int dump_mdmext_get_save_flag(u32 *status)
{
    if (!atomic_read(&g_dump_mdmext_area_ctrl.pcieState)) {
        dump_error("pcieState is error\n");
        return -1;
    }
    if (NULL != status) {
        *status = (u32)readl((void *)(&g_dump_mdmext_area_ctrl.virt_base_addr->base_info.savefile_flag));
        dump_error("status is  0x%x\n", *status);
    }

    return 0;
}

int dump_mdmext_get_reboot_flag(u32 *reboot_flag, u32 *start_flag, u32 *e_type)
{
    if (!atomic_read(&g_dump_mdmext_area_ctrl.pcieState)) {
        dump_error("pcieState is error\n");
        return -1;
    }
    if (NULL != reboot_flag)
        *reboot_flag = (u32)readl((void *)(&g_dump_mdmext_area_ctrl.virt_base_addr->base_info.reboot_flag));
    if (NULL != start_flag)
        *start_flag = (u32)readl((void *)(&g_dump_mdmext_area_ctrl.virt_base_addr->base_info.start_flag));
    if (NULL != e_type)
        *e_type = (u32)readl((void *)(&g_dump_mdmext_area_ctrl.virt_base_addr->base_info.e_type));
    if ((reboot_flag != NULL) && (start_flag != NULL) && (e_type != NULL)) {
        dump_error("reboot_flag= 0x%x start_flag= 0x%x e_type= 0x%x\n", *reboot_flag, *start_flag, *e_type);
    }

    return 0;
}
#ifdef CONFIG_ARM64

static int dump_mdmext_probe(struct platform_device *pdev)
{
    void *pVirtAdd = NULL;
    dma_addr_t ulAddress = 0;

    dma_set_mask_and_coherent(&pdev->dev, DMA_BIT_MASK(64)); /*lint !e598 !e648*/

    g_dump_mdmext_area_ctrl.dma_rc_size = 0xa00000; /* 申请10M空间 */
    pVirtAdd = dma_alloc_coherent(&pdev->dev, g_dump_mdmext_area_ctrl.dma_rc_size, &ulAddress, GFP_KERNEL);

    if (pVirtAdd == NULL) {
        dump_error("dma_alloc_coherent fail,size :0x%x\n", g_dump_mdmext_area_ctrl.dma_rc_size);
        return -1;
    }
    g_dump_mdmext_area_ctrl.dma_rc_addr = pVirtAdd;
    g_dump_mdmext_area_ctrl.dma_rc_phy_addr = (u64)ulAddress;

    dump_eng_err("rc dma addr: virt(0x%p),phy(0x%llx)\n", g_dump_mdmext_area_ctrl.dma_rc_addr,
                 g_dump_mdmext_area_ctrl.dma_rc_phy_addr);

    return 0;
}

static int dump_mdmext_remove(struct platform_device *pdev)
{
    return 0;
}

static const struct of_device_id dump_mdmext_match_table[] = {
    { .compatible = "hisilicon,smntn_type" },
    {},
};

static struct platform_driver dump_mdmext_driver = {
    .probe = dump_mdmext_probe,
    .remove = dump_mdmext_remove,
    .driver = {
        .name = "dump_mdmext",
        .of_match_table = dump_mdmext_match_table,
    },
};

static int __init dump_mdmext_dev_init(void)
{
    int ret;

    ret = platform_driver_register(&dump_mdmext_driver);

    return ret;
}

#else
int dump_mdmext_dev_init(void)
{
    void *pVirtAdd = NULL;
    dma_addr_t ulAddress = 0;
    g_dump_mdmext_area_ctrl.dma_rc_size = 0xa00000; /* 申请10M空间 */

    pVirtAdd = dma_alloc_coherent(NULL, g_dump_mdmext_area_ctrl.dma_rc_size, &ulAddress, GFP_KERNEL);
    if (pVirtAdd == NULL) {
        dump_error("dma_alloc_coherent fail,size :0x%x\n", g_dump_mdmext_area_ctrl.dma_rc_size);
        return -1;
    }
    g_dump_mdmext_area_ctrl.dma_rc_addr = pVirtAdd;
    g_dump_mdmext_area_ctrl.dma_rc_phy_addr = (u64)ulAddress;

    dump_eng_err("rc dma addr: virt(0x%p),phy(0x%llx)\n", g_dump_mdmext_area_ctrl.dma_rc_addr,
                 g_dump_mdmext_area_ctrl.dma_rc_phy_addr);

    return 0;
}
#endif
s32 dump_mdmext_area_init(u64 addr, u32 length)
{
    if (g_dump_mdmext_area_ctrl.initState) {
        return 0;
    }

    if (addr && length) {
        g_dump_mdmext_area_ctrl.virt_backup_addr = (struct dump_mdmext_struct_s *)ioremap_wc(addr, length);
    } else {
        /* 临时内存申请 大小512k，对应bar空间配置大小 */
        g_dump_mdmext_area_ctrl.virt_backup_addr = (struct dump_mdmext_struct_s *)kmalloc(DUMP_MDMEXT_DUMP_BAR_SIZE,
                                                                                          GFP_KERNEL);
    }

    if (g_dump_mdmext_area_ctrl.virt_backup_addr == NULL) {
        dump_error("mem fail\n");
        return -1;
    }
    if (memset_s(g_dump_mdmext_area_ctrl.virt_backup_addr, DUMP_MDMEXT_AREA_SIZE, 0, DUMP_MDMEXT_AREA_SIZE)) {
        bsp_debug("er\n");
    }
    g_dump_mdmext_area_ctrl.phy_backup_addr = (unsigned long)addr;
    g_dump_mdmext_area_ctrl.backup_len = length;

    (void)dump_mdmext_dev_init();

    dump_mdmext_rdr_tophead_int();

    g_dump_mdmext_area_ctrl.initState = true;

    dump_error("ok\n");
    return 0;
}
