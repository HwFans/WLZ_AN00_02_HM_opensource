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
#include <linux/syscalls.h>
#include "../../adrv/adrv.h"
#include <bsp_slice.h>
#include <bsp_nvim.h>
#include <bsp_pcie.h>

#include "dump_mdmext_debug.h"
#undef THIS_MODU
#define THIS_MODU mod_dump

s32 dump_mdmext_create_dir(char *path)
{
    int fd = -1;
    char *dir_name = NULL;
    u32 len = 0;
    unsigned long old_fs;

    if (path == NULL) {
        return -1;
    }
    old_fs = get_fs();
    set_fs((mm_segment_t)KERNEL_DS);

    fd = sys_access(path, 0);
    if (0 != fd) {
        dump_error("create dir path is %s\n", path);
        len = strlen(path);
        if (path[len - 1] == '/') {
            dir_name = kmalloc((len + 1), GFP_KERNEL);
            if (dir_name == NULL) {
                dump_error("fail to malloc memry \n");
                set_fs(old_fs);
                return -1;
            }
            if (memset_s(dir_name, (len + 1), '\0', (len + 1))) {
                bsp_debug("er\n");
            }
            if (memcpy_s(dir_name, (len + 1), path, (len - 1))) {
                bsp_debug("er\n");
            }
            fd = sys_mkdir(dir_name, 0775);
        } else {
            fd = sys_mkdir(path, 0775);
        }
        if (dir_name != NULL) {
            kfree(dir_name);
        }
        if (fd < 0) {
            dump_error("fail to create dir ,fd = %d\n ", fd);
            set_fs(old_fs);
            return fd;
        }
    }
    set_fs(old_fs);
    return 0;
}
/*
 * func name: dump_mdmext_save_file
 * .
 *  char*  filename,			path of watit file.
 *  void * data,                data.
 *  u32 length,                 data length
 *  u32 max_size,               file max length
 * bool append                 is append file
 *  return
 * 0  success
 */
s32 dump_mdmext_save_file(char *filename, const void *data, u32 length, u32 max_size, bool append)
{
    s32 ret;
    s32 len = 0;
    s32 fd;
    unsigned long old_fs;

    old_fs = get_fs();
    set_fs((mm_segment_t)KERNEL_DS);

    if (!sys_access(filename, 0)) /* 文件存在 */
    {
        fd = sys_open(filename, O_RDWR | O_SYNC, 0660);
        if (fd < 0) {
            dump_error("fail to open file:\n");
            dump_error("%s, fd=%d\n", filename, fd);

            set_fs(old_fs);
            return (s32)BSP_ERROR;
        }
    } else {
        fd = sys_open(filename, O_RDWR | O_CREAT | O_SYNC, 0660);
        if (fd < 0) {
            dump_error("fail to create & open file:\n");
            dump_error("%s, fd=%d\n", filename, fd);

            set_fs(old_fs);
            return (s32)BSP_ERROR;
        }
    }

    len = sys_lseek(fd, 0, SEEK_END);
    sys_lseek(fd, 0, SEEK_SET);

    if ((len + length) > max_size) {
        dump_error("%s len = %d,length = %d,max len = %d\n", filename, len, length, max_size);
        (void)sys_close((u32)fd);
        sys_unlink(filename);

        fd = sys_open(filename, O_RDWR | O_CREAT, 0660);
        if (fd < 0) {
            dump_error("open file failed:\n");
            dump_error("%s, fd=%d\n", filename, fd);

            set_fs(old_fs);
            return (s32)BSP_ERROR;
        }
    }
    if (append == true) /* 增量保存 */
    {
        sys_lseek(fd, 0, SEEK_END);
    }

    ret = sys_write(fd, data, length);
    if (ret != length) {
        dump_error("fail to write file:\n");
        dump_error("%s,ret=%d\n", filename, ret);
        (void)sys_close(fd);

        set_fs(old_fs);
        return (s32)BSP_ERROR;
    }

    (void)sys_close(fd);
    set_fs(old_fs);
    return 0;
}

/*
 * func name: dump_mdmext_create_file
 * .
 *  char*  filename,			file to create.
 *  return
 * 0  success
 */
s32 dump_mdmext_create_file(const char *filename)
{
    s32 fd;
    unsigned long old_fs;

    old_fs = get_fs();
    set_fs((mm_segment_t)KERNEL_DS);

    fd = sys_open(filename, O_RDWR | O_CREAT, 0660);
    if (fd < 0) {
        set_fs(old_fs);
        return (s32)BSP_ERROR;
    }
    (void)sys_close(fd);
    set_fs(old_fs);
    dump_error("%s create success!\n", filename);
    return 0;
}
