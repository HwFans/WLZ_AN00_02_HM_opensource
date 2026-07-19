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
#include <osl_sem.h>
#include <osl_malloc.h>
#include <mdrv_om_common.h>
#include <uapi/linux/module.h>
#include <bsp_dump.h>
#include "bsp_slice.h"
#include <bsp_om_enum.h>
#include "dump_mdmext_ko_dump.h"
#include "dump_mdmext_debug.h"
#include "dump_mdmext_comm.h"
#include "dump_mdmext_core.h"
#undef THIS_MODU
#define THIS_MODU mod_dump

struct dump_mdmext_ko_dump_s g_dump_mdmext_ko_dump_ctrl;

void dump_mdmext_ko_dump(void)
{
#ifdef CONFIG_MODEM_FULL_DUMP
    char file_name[128] = {0};
    char *real_path = NULL;
    struct module *modem_module = g_dump_mdmext_ko_dump_ctrl.modem_module;
    dump_mdmext_core_ctrl_info_s *rdr_info = dump_get_rdr_info();

    if (NULL == modem_module)
        return;

    if (atomic_read(&rdr_info->dump_callback)) /* ¼ì²édump callbackÒÑok */
        real_path = rdr_info->log_path;
    else
        real_path = MODEM_EXC_PATH;

    if (modem_module->init_layout.size && modem_module->init_layout.base) {
        if (memset_s(file_name, sizeof(file_name), 0, sizeof(file_name))) {
           bsp_debug("er\n");
        }
        if(0 > snprintf_s(file_name, sizeof(file_name), sizeof(file_name) - 1, "%s%s", real_path, "modem_ko_init.bin")){
           return; 
        }
        (void)dump_mdmext_save_file(file_name, modem_module->init_layout.base, modem_module->init_layout.size,
                                    0xffffffff, false);
    }

    if (modem_module->core_layout.size && modem_module->core_layout.base) {
        if (memset_s(file_name, sizeof(file_name), 0, sizeof(file_name))) {
            bsp_debug("er\n");
        }
        if(0 > snprintf_s(file_name, sizeof(file_name),sizeof(file_name)-1, "%s%s", real_path, "modem_ko_core.bin")) {
            return;    
        }
        (void)dump_mdmext_save_file(file_name, modem_module->core_layout.base, modem_module->core_layout.size,
                                    0xffffffff, false);
    }

    dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_SAVE_KO_DUMP, bsp_get_slice_value());
#endif
    return;
}

int dump_mdmext_ko_dump_init(void)
{
    struct module *modem_module = NULL;
    struct module *module_dump = NULL;

    modem_module = __module_address((unsigned long)(uintptr_t)&g_dump_mdmext_ko_dump_ctrl);
    if (NULL == modem_module) {
        return -1;
    }
    g_dump_mdmext_ko_dump_ctrl.modem_module = modem_module;

    dump_error("###############################################\n");
    dump_error("module name :%s\n", modem_module->name);

    dump_eng_err("module init  addr(0x%p), size(0x%x), text size(0x%x), ro size(0x%x)\n",
                 modem_module->init_layout.base, modem_module->init_layout.size, modem_module->init_layout.text_size,
                 modem_module->init_layout.ro_size);
    dump_eng_err("module core  addr(0x%p), size(0x%x), text size(0x%x), ro size(0x%x)\n",
                 modem_module->core_layout.base, modem_module->core_layout.size, modem_module->core_layout.text_size,
                 modem_module->core_layout.ro_size);

    dump_error("###############################################\n");

    (void)bsp_dump_register_hook("modem_ko", (dump_hook)dump_mdmext_ko_dump);

    module_dump = (struct module *)bsp_dump_register_field(DUMP_MODEMAP_KO_DUMP, "modem_ko",
                                                           sizeof(struct module), 0);
    if (NULL == module_dump) {
        dump_error("malloc dump space error 0x%x!\n", sizeof(struct module));
        return -1;
    }

    if (memcpy_s(module_dump, sizeof(struct module), modem_module, sizeof(*modem_module))) {
        bsp_debug("er\n");
    }

    g_dump_mdmext_ko_dump_ctrl.initState = true;
    dump_error("ok!\n");
    return 0;
}
