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
#include <osl_spinlock.h>
#include <osl_types.h>
#include <bsp_dump.h>
#include <bsp_om_enum.h>
#include "dump_mdmext_debug.h"

#undef THIS_MODU
#define THIS_MODU mod_dump

dump_queue_s *g_dump_debug_queue = NULL;
spinlock_t g_debug_lock;

void *dump_mdmext_queue_init(dump_queue_s *queue, u32 element_num)
{
    dump_queue_s *que_buf = queue;

    queue->magic = DUMP_QUEUE_MAGIC_NUM;
    queue->max_num = element_num;
    queue->front = 0;
    queue->rear = 0;
    queue->num = 0;
    queue->data = (u32 *)(uintptr_t)((uintptr_t)queue + sizeof(dump_queue_s));

    return que_buf;
}
/*
 * 功能描述: 入队
 */
__inline__ s32 dump_mdmext_queue_in(dump_queue_s *queue, u32 element)
{
    if (queue->num == queue->max_num) {
        return -1;
    }

    queue->data[queue->rear] = element;
    queue->rear = (queue->rear + 1) % queue->max_num;
    queue->num++;

    return 0;
}

/*lint -save -e730 -e718 -e746*/
__inline__ s32 dump_mdmext_queue_loop_in(dump_queue_s *queue, u32 element)
{
    if (unlikely(queue->num < queue->max_num)) {
        return dump_mdmext_queue_in(queue, element);
    } else {
        queue->data[queue->rear] = element;
        queue->rear = (queue->rear + 1) % queue->max_num;
        queue->front = (queue->front + 1) % queue->max_num;
    }

    return 0;
}

void dump_mdmext_debug_init(void)
{
    u8 *addr = NULL;
    addr = bsp_dump_register_field(DUMP_MODEMAP_DEBUG, "mdmap_debug",DUMP_MAMP_DEGBU_SIZE, 0);
    if (addr == NULL) {
        dump_error("dump debug init fail\n");
        return;
    }
    g_dump_debug_queue = dump_mdmext_queue_init((dump_queue_s *)((uintptr_t)(void *)(addr)),
                                                (DUMP_MAMP_DEGBU_SIZE - sizeof(dump_queue_s)) >> 2);
    if (g_dump_debug_queue == NULL) {
        dump_error("dump debug init fail\n");
        return;
    }
    spin_lock_init(&g_debug_lock);
}

void dump_mdmext_debug_record(u32 step, u32 data)
{
    unsigned long flags;
    if (g_dump_debug_queue != NULL) {
        spin_lock_irqsave(&g_debug_lock, flags);
        dump_mdmext_queue_loop_in(g_dump_debug_queue, step);
        dump_mdmext_queue_loop_in(g_dump_debug_queue, data);
        spin_unlock_irqrestore(&g_debug_lock, flags);
    }
}
