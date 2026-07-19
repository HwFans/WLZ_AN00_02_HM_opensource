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
#ifndef __BSP_PM_OM_H__
#define __BSP_PM_OM_H__

#ifdef __cplusplus
extern "C" {
#endif

#define pmom_pr_debug(fmt, ...) (bsp_debug("<%s> " fmt, __FUNCTION__, ##__VA_ARGS__))
#define pmom_pr_warn(fmt, ...) (bsp_wrn("<%s> " fmt, __FUNCTION__, ##__VA_ARGS__))
#define pmom_pr_info(fmt, ...) (bsp_info("<%s> " fmt, __FUNCTION__, ##__VA_ARGS__))
#define pmom_pr_err(fmt, ...) (bsp_err("<%s> " fmt, __FUNCTION__, ##__VA_ARGS__))
#define pmom_print(fmt, ...) (bsp_err(fmt, ##__VA_ARGS__))

#define CAT_BUFSIZ (8192)

/* Ä£¿é´íÎóÂë */
#define PM_OM_OK (0)
#define PM_OM_ERR (-1)
#define PM_OM_ERR_FULL (-2)
#define PM_OM_ERR_INIT (-3)
#define PM_OM_ERR_LOG_OFF (-4)
#define PM_OM_ERR_MOD_OFF (-5)
#define PM_OM_ERR_FW_TRI (-6)
#define PM_OM_ERR_LEN_LIMIT (-7)

#define PM_OM_BIT_64(x) ((u64)(((u64)0x1) << ((u32)(x))))

static inline u32 __attribute__((unused)) pm_om_log_mod_is_off(u64 mod_sw_bitmap, u32 mod_id)
{
    return (0 == (mod_sw_bitmap & PM_OM_BIT_64(mod_id)));
}

static inline void __attribute__((unused)) pm_om_log_mod_off(u64 *mod_sw_bitmap, u32 mod_id)
{
    (*mod_sw_bitmap) &= (~(PM_OM_BIT_64(mod_id)));
}

static inline void __attribute__((unused)) pm_om_log_mod_on(u64 *mod_sw_bitmap, u32 mod_id)
{
    (*mod_sw_bitmap) |= (PM_OM_BIT_64(mod_id));
}

static inline void __attribute__((unused)) pm_om_log_sw_set(u64 *mod_sw_bitmap, u64 value)
{
    (*mod_sw_bitmap) = value;
}
#ifdef __cplusplus
}
#endif

#endif /* __BSP_PM_OM_H__ */
