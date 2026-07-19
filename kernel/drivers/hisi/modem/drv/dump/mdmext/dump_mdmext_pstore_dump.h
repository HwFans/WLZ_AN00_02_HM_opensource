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

#ifndef __DUMP_MDMEXT_PSTORE_DUMP_H__
#define __DUMP_MDMEXT_PSTORE_DUMP_H__

#include <product_config.h>

#include <osl_types.h>
#include <osl_spinlock.h>
#include <bsp_dump.h>

#define DUMP_MDMEXT_PSTORE_NUM (2)
#define DUMP_MDMEXT_PSTORE_MAGIC (0x52524554)
#define DUMP_EARLY_LOC_SIZE (0x40000)
#define DUMP_EARLY_SHOW_SIZE (0x4000)
#define DUMP_EARLY_NAME_MAX (128)
struct dump_mdmext_pstore_info_s {
    u32 magic_start; /* 标识打印魔术字 */
    u32 xld_off;     /* mdm xloader print偏移 */
    u32 xld_length;  /* mdm xloader print 长度 */
    u32 fb_off;      /* mdm fastboot print偏移 */
    u32 fb_length;   /* mdm fastboot print偏移 */
    u32 resered[2];
    u32 magic_end; /* 标识打印魔术字 */
};

struct dump_mdmext_pstore_dump_s {
    bool initState;
    atomic_t volatile pcieState;
    unsigned long pstorePhyAddr;
    void *pstoreInfo;     /* pcie bar addr */
    u32 pstoreSize;       /* pcie bar size */
    void *pstoreDdrInfo;  /* mem addr */
    u32 pstoreDdrSize;    /* mem addr size */
    void *pstoreShowInfo; /* print buf addr */
    u32 pstoreShowSize;   /* *print buf size */
};
#ifdef CONFIG_EARLY_LOG
int dump_mdmext_pstore_dump_init(void);
#else
static inline int dump_mdmext_pstore_dump_init(void)
{
    return 0;
}
#endif
void dump_mdmext_kernel_log_dump(void);
void dump_mdmext_save_kernel_log(const char* path);

#endif /* __DUMP_MDMEXT_PSTORE_DUMP_H__ */
