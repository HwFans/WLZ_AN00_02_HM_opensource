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

#ifndef __DUMP_MDMEXT_AREA_H__
#define __DUMP_MDMEXT_AREA_H__

#include <product_config.h>
#include <osl_types.h>
#include <linux/sched.h>
#include <linux/time.h>
#include <linux/atomic.h>

#define DUMP_MDMEXT_BASEINFO_SIZE (0x400)
#define DUMP_MDMEXT_AREA_PHONE_AP_SIZE (0x20000)
#define DUMP_MDMEXT_AREA_SIZE (DUMP_MDMEXT_AREA_PHONE_AP_SIZE + DUMP_MDMEXT_BASEINFO_SIZE)

/* 临时内存申请 大小512k，对应bar空间配置大小 */
#define DUMP_MDMEXT_DUMP_BAR_SIZE (0x80000)

#define DUMP_MDMEXT_LOG_BUF_OFFSET (DUMP_MDMEXT_DUMP_BAR_SIZE)
#define DUMP_MDMEXT_LOG_BUF_SIZE (0x20000)

enum mntn_sub_sys_e {
    MNTN_SUB_SYS_PHONE_MODEM = 0xd,
    MNTN_SUB_SYS_RDR = 0xe,
    MNTN_SUB_SYS_MAX
};
#define RDR_SUB_SYSTEM(n) (1 << (n))
enum rdr_subsys_list_e {
    RDR_SYS_PHONE_MODEM = RDR_SUB_SYSTEM(MNTN_SUB_SYS_PHONE_MODEM),
    RDR_SYS_RDR = RDR_SUB_SYSTEM(MNTN_SUB_SYS_RDR),
    RDR_SYS_MAX = RDR_SUB_SYSTEM(MNTN_SUB_SYS_MAX)
};

enum {
    DUMP_MDMEXT_SAVE_FILE_NORMAL = 0x0,
    DUMP_MDMEXT_SAVE_FILE_NEED = 0xAABBCCDD,
    DUMP_MDMEXT_SAVE_FILE_END = 0x5A5A5A5A
};

enum {
    DUMP_MDMEXT_START_POWER_ON = 0,
    DUMP_MDMEXT_START_REBOOT = 0x5A5A1111,
    DUMP_MDMEXT_START_EXCH = 0x5A5A2222
};

#define DUMP_MDMEXT_TOP_HEAD_MAGIC (0x4e524d53)
struct dump_mdmext_top_head_s {
    u32 magic;
    u32 version;
    u32 area_number;
    u32 reserve;
    u8 build_time[32];
    u8 product_name[32];
    u8 product_version[32];
    u8 verion_uuid[40];
};
struct dump_mdmext_base_info_s {
    u32 modid;
    u32 arg1;
    u32 arg2;
    u32 e_core;
    u32 e_type;
    u32 start_flag;
    u32 savefile_flag;
    u32 reboot_flag;
    u8 e_module[16];
    u8 e_desc[48];
    u32 timestamp;
    u8 datetime[24];
};

struct dump_mdmext_area_s {
    u32 offset; /* offset from area, unit is bytes(1 bytes) */
    u32 length; /* unit is bytes */
};

struct dump_mdmext_pcie_msg_s {
    u32 magic;
    u32 msgflag;
    u32 msgdirection; /* 0x5a:a->b,0xa5:b->a */
    u32 msg_type;
    u32 msg_len;
};

struct dump_mdmext_struct_s {
    struct dump_mdmext_top_head_s top_head;
    struct dump_mdmext_base_info_s base_info;
    struct dump_mdmext_area_s area_info[MNTN_SUB_SYS_MAX];
    struct dump_mdmext_pcie_msg_s msg_info;
    u8 padding2[DUMP_MDMEXT_BASEINFO_SIZE - sizeof(struct dump_mdmext_top_head_s) -
                sizeof(struct dump_mdmext_area_s) * MNTN_SUB_SYS_MAX - sizeof(struct dump_mdmext_base_info_s) -
                sizeof(struct dump_mdmext_pcie_msg_s)];
};

struct dump_mdmext_area_mntn_addr_info_s {
    void *vaddr;
    void *paddr;
    u32 len;
};

struct dump_mdmext_dma_rc_addr_info_s {
    void *vaddr;
    u64 paddr;
    u32 len;
};

struct dump_mdmext_area_ctrl_info_s {
    bool initState;

    atomic_t volatile pcieState;

    struct dump_mdmext_struct_s *virt_base_addr;
    unsigned long phy_base_addr;
    unsigned long base_len;

    struct dump_mdmext_struct_s *virt_backup_addr; /* AP 侧临时dump区间内存，虚拟地址 */
    unsigned long phy_backup_addr;                 /* AP 侧临时dump区间内存，物理地址 */
    unsigned long backup_len;                      /* AP 侧临时dump区间内存长度 32k */

    void *dma_rc_addr;
    u64 dma_rc_phy_addr;
    u64 dma_rc_size;
};
void dump_mdmext_save_backup_mntn(const char* path);
u32 dump_mdmext_get_area_info(u64 sub_sys, struct dump_mdmext_area_mntn_addr_info_s *area_info);
void dump_mdmext_fill_pcie_status(bool status);
int dump_mdmext_backup_mntn_data(void);
void dump_mdmext_backup_mntn_data_to_dma_rc(void);
void dump_mdmext_fill_mntn_addr(struct dump_mdmext_area_mntn_addr_info_s *area_info);
void dump_mdmext_get_mntn_addr_info(struct dump_mdmext_area_mntn_addr_info_s *area_info);
int dump_mdmext_get_syserr_para(u32 *modid, u32 *arg1, u32 *arg2);
int dump_mdmext_get_save_flag(u32 *status);
int dump_mdmext_get_reboot_flag(u32 *reboot_flag, u32 *start_flag, u32 *e_type);
int dump_mdmext_get_dma_rc_addr(struct dump_mdmext_dma_rc_addr_info_s *addr_info);
void dump_mdmext_area_reset(void);
s32 dump_mdmext_area_init(u64 addr, u32 length);
void dump_mdmext_get_backup_mntn_addr_info(struct dump_mdmext_area_mntn_addr_info_s *area_info);
void dump_mdmext_save_rdr_baseinfo(u32 rdr_mod_id,const char* desc,u32 desc_len);

#endif
