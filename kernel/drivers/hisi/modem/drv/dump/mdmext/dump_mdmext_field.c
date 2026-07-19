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
#include <osl_types.h>
#include <osl_list.h>
#include <osl_spinlock.h>
#include <bsp_pcie.h>
#include <bsp_dump_mem.h>
#include "dump_mdmext_field.h"
#include "dump_mdmext_area.h"

#include "dump_mdmext_pcie_comm.h"
#include "dump_mdmext_debug.h"
#undef THIS_MODU
#define THIS_MODU mod_dump

struct dump_field_ctrl_info_s g_st_field_ctrl;

bool dump_is_blacklist_filed(u32 filedid)
{
    return false;
}

/*
 * 功能描述: 申请field信息
 *         1. 不带地址注册，传入参数时virt_addr,phy_addr必须传0，成功返回dump注册地址
 *         2. 两种注册方式，都将在dump划分内存，对于自带地址的注册方式，在系统异常时，由dump模块做数据拷贝
 *         3. 每个注册区域需要由使用者传入对应的版本号，高8位为主版本号，低8位为次版本号
 */
u8 *bsp_dump_register_field(u32 field_id, const char *name,u32 length, u16 version_id)
{
    struct dump_area_s *area_info = NULL;
    u8 *ret = NULL;
    u32 index = 0;
    u32 i = 0;
    unsigned long flags = 0;
    dump_field_map_s *pfiled = NULL;

    struct dump_field_ctrl_info_s *field_ctrl = &g_st_field_ctrl;

    if (!g_st_field_ctrl.init_flag) {
        dump_error("fail to init dump mem\n");
        return NULL;
    }

    if (unlikely((!name) || (!((field_id >= DUMP_MODEMAP_FIELD_BEGIN) && (field_id <= DUMP_MODEMAP_FIELD_END))))) {
        dump_error("invaild param\n");
        return NULL;
    }

    if (true == dump_is_blacklist_filed(field_id)) {
        dump_fetal("field id is in blacklist 0x%x\n", field_id);
        return NULL;
    }

    spin_lock_irqsave(&field_ctrl->lock, flags);

    area_info = (struct dump_area_s *)field_ctrl->virt_area_addr;
    /* 注册field个数超出最大范围 */
    index = area_info->area_head.field_num;
    /* 检查是否有重复注册 */
    for (i = 0; i < index; i++) {
        if (area_info->fields[i].field_id == field_id) {
            spin_unlock_irqrestore(&field_ctrl->lock, flags);
            return (u8 *)area_info + area_info->fields[i].offset_addr;
        }
    }

    if (index >= DUMP_FIELD_MAX_NUM) {
        spin_unlock_irqrestore(&field_ctrl->lock, flags);
        dump_error("there is not enough id\n");
        return NULL;
    }

    /* 剩余空间不足 */
    if (field_ctrl->free_length < length) {
        spin_unlock_irqrestore(&field_ctrl->lock, flags);
        dump_error("there is not enough space\n");
        return NULL;
    }

    ret = (u8 *)area_info + field_ctrl->free_offset;
    DUMP_FIXED_FIELD(((void *)&(area_info->fields[index])), (field_id), (name), (field_ctrl->free_offset), (length),
                     version_id);
    area_info->area_head.field_num++;
    pfiled = &(area_info->fields[index]);

    field_ctrl->free_length -= length;
    field_ctrl->free_offset += length;
    field_ctrl->field_num++;

    area_info->area_head.field_num = field_ctrl->field_num;

    spin_unlock_irqrestore(&field_ctrl->lock, flags);

    return ret;
}
/*
 * 功能描述: 获取field的地址
 */
u8 *bsp_dump_get_field_addr(u32 field_id)
{
    u32 i = 0;
    u8 *addr = NULL;
    struct dump_area_s *parea = (struct dump_area_s *)g_st_field_ctrl.virt_area_addr;
    if (unlikely(parea == NULL)) {
        dump_error("parea is error\n");
        return NULL;
    }
    /* search field addr by field id */
    for (i = 0; i < parea->area_head.field_num; i++) {
        if (field_id == parea->fields[i].field_id) {
            addr = (u8 *)parea + parea->fields[i].offset_addr;
            return addr;
        }
    }

    return NULL;
}

s32 dump_mdmext_filed_init(void)
{
    struct dump_mdmext_area_mntn_addr_info_s area_info = { NULL, NULL, 0 };
    if (unlikely(g_st_field_ctrl.init_flag)) {
        return 0;
    }

    (void)dump_mdmext_get_area_info(RDR_SYS_PHONE_MODEM, &area_info);
    if (area_info.vaddr == NULL || area_info.paddr == NULL || area_info.len == 0) {
        dump_error("area_info is error\n");
        return -1;
    }

    spin_lock_init(&g_st_field_ctrl.lock);

    g_st_field_ctrl.virt_area_addr = area_info.vaddr;
    g_st_field_ctrl.total_length = DUMP_MDMEXT_AREA_PHONE_AP_SIZE;
    g_st_field_ctrl.free_offset = sizeof(struct dump_area_s);
    g_st_field_ctrl.free_length = DUMP_MDMEXT_AREA_PHONE_AP_SIZE - sizeof(struct dump_area_s);

    if (memset_s(g_st_field_ctrl.virt_area_addr, sizeof(*g_st_field_ctrl.virt_area_addr), 0,
                 sizeof(*g_st_field_ctrl.virt_area_addr))) {
        bsp_debug("er\n");
    }

    g_st_field_ctrl.virt_area_addr->area_head.magic_num = DUMP_LEVEL1_AREA_MAGICNUM;

    if (memcpy_s(g_st_field_ctrl.virt_area_addr->area_head.name, sizeof(g_st_field_ctrl.virt_area_addr->area_head.name),
                 EXTMDMAP_AREA_NAME, strlen(EXTMDMAP_AREA_NAME))) {
        bsp_debug("er\n");
    }

    g_st_field_ctrl.virt_area_addr->area_head.field_num = 0;

    g_st_field_ctrl.init_flag = true;

    dump_ok("ok\n");

    return 0;
}

s32 bsp_dump_mem_init(void)
{
    return 0;
}

u8 *bsp_dump_get_field_map(u32 field_id)
{
    u32 i = 0;
    struct dump_area_s *parea = (struct dump_area_s *)g_st_field_ctrl.virt_area_addr;

    if (parea == NULL) {
        dump_error("parea is error\n");
        return NULL;
    }

    /* search field map by field id */
    for (i = 0; i < parea->area_head.field_num; i++) {
        if (field_id == parea->fields[i].field_id) {
            return (u8 *)&parea->fields[i];
        }
    }

    return NULL;
}

EXPORT_SYMBOL_GPL(bsp_dump_register_field);
EXPORT_SYMBOL_GPL(bsp_dump_get_field_addr);
