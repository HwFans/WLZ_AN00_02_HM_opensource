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

#include <linux/fs.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/slab.h>
#include <linux/platform_device.h>
#include <linux/module.h>
#include <linux/string.h>

#include <securec.h>
#include <bsp_pcie.h>

enum cmd_index {
    CMD_INDEX_FAULT = 0,
    CMD_INDEX_FASTBOOT = 1,
    CMD_INDEX_KERNEL = 2,
    CMD_INDEX_NUM
};

enum status_from_fastboot {
    STATUS_FAULT = 0,
    STATUS_FASTBOOT = 1,
    STATUS_KERNEL = 2,
    STATUS_MAX
};

static unsigned int fastboot_status = STATUS_FAULT;
static struct class *pcie_fb_class;

void pcie_fb_send_filename(const char *cmd, unsigned int size);

static ssize_t pdump_show(struct device *pdev, struct device_attribute *attr, char *buf)
{
    return 0;
}

static ssize_t pdump_store(struct device *pdev, struct device_attribute *attr, const char *buff, size_t size)
{
    char cmd[32] = {0};
    int ret;

    if (pdev == NULL || attr == NULL || buff == NULL || (size >= 32)) {
        return -1;
    }

    ret = strncpy_s(cmd, sizeof(cmd), buff, size);
    if (ret) {
        printk(KERN_ERR "strncpy_s failed, line:%d\n", __LINE__);
    }

    printk(KERN_ERR "adb cmd:%s, size:%d\n", cmd, size);

    pcie_fb_send_filename(cmd, sizeof(cmd));

    return size;
}

static DEVICE_ATTR(pdump, S_IRUGO | S_IWUSR, pdump_show, pdump_store);

static struct device_attribute *pdump_attributes[] = { &dev_attr_pdump, NULL };

static int pcie_fb_create_device(struct device *dev)
{
    struct device_attribute **attrs = pdump_attributes;
    struct device_attribute *attr = NULL;
    int err;

    dev = device_create(pcie_fb_class, NULL, MKDEV(0, 0), NULL, "pdump0");
    if (IS_ERR(dev)) {
        return PTR_ERR(dev);
    }

    while ((attr = *attrs++)) {
        err = device_create_file(dev, attr);
        if (err) {
            device_destroy(pcie_fb_class, dev->devt);
            return err;
        }
    }
    return 0;
}

int pcie_fb_sysfs_init(void)
{
    struct device *dev = NULL;
    int err;

    pcie_fb_class = class_create(THIS_MODULE, "pdump");
    if (IS_ERR(pcie_fb_class)) {
        return PTR_ERR(pcie_fb_class);
    }

    dev = kzalloc(sizeof(struct device), GFP_KERNEL);
    if (dev == NULL) {
        err = -ENOMEM;
        goto err_dev;
    }

    err = pcie_fb_create_device(dev);
    if (err) {
        printk(KERN_ERR "<%s>: failed to create android device %d\n", __func__, err);
        goto err_create;
    }
    return 0;

err_create:
    kfree(dev);
err_dev:
    class_destroy(pcie_fb_class);
    return err;
}

void pcie_fb_show_status(void)
{
    if (fastboot_status == STATUS_FASTBOOT) {
        printk(KERN_ERR "status fastboot\n");
    } else if (fastboot_status == STATUS_KERNEL) {
        printk(KERN_ERR "status kernel\n");
    } else {
        printk(KERN_ERR "status fault\n");
    }
}

void pcie_fb_send_filename(const char *cmd, unsigned int size)
{
    struct pcie_trans_msg_info send_msg = {0};

    send_msg.msi_id = PCIE_MSI_ID_FB_CMD;
    send_msg.cmd_len = size;
    send_msg.cmd_data_addr = (void *)cmd;

    if (fastboot_status == STATUS_FASTBOOT) {
        if (bsp_pcie_rc_send_msg(&send_msg)) {
            printk(KERN_ERR "<%s> send msg err!\n", __func__);
            return;
        }

        printk(KERN_ERR "<%s> send msg succ!\n", __func__);
    } else {
        printk(KERN_ERR "<%s> b not in fastboot, cmd can't excute!\n", __func__);
    }
}

void pdump_test(void)
{
    char cmd[16] = "ap_ddr";

    pcie_fb_send_filename(cmd, sizeof(cmd));
}

/* 获取B5000侧处于fastboot或kernel */
irqreturn_t pcie_fb_get_status(int irq, void *dev_info)
{
    unsigned int status = 0;
    struct pcie_trans_msg_info recv_msg = {0};

    recv_msg.cmd_data_addr = (void *)(&status);
    if (bsp_pcie_rc_read_msg(&recv_msg)) {
        return IRQ_HANDLED;
    }
    bsp_pcie_rc_read_clear();

    if (status == CMD_INDEX_FASTBOOT) {
        fastboot_status = STATUS_FASTBOOT;
    } else if (status == CMD_INDEX_KERNEL) {
        fastboot_status = STATUS_KERNEL;
    } else {
        fastboot_status = STATUS_FAULT;
    }

    return IRQ_HANDLED;
}

static int pcie_fb_rc_init(void)
{
    int ret = 0;

    ret = pcie_fb_sysfs_init();
    if (ret) {
        printk(KERN_ERR "pcie_fb_sysfs_init fail\n");
        return -1;
    } else {
        printk(KERN_ERR "pcie_fb_sysfs_init succ\n");
    }

    ret = bsp_pcie_receive_msi_request(PCIE_MSI_ID_FB_CMD, pcie_fb_get_status, "pcie_fb_get_status", NULL);
    if (ret) {
        printk(KERN_ERR "[pdump] register msi request fail\n");
        return -1;
    }
    printk(KERN_ERR "[pdump] register msi request succ\n");

    return 0;
}

int pcie_fb_init(void)
{
    printk(KERN_ERR "pdump init start\n");
    pcie_fb_rc_init();
    printk(KERN_ERR "pdump init ok\n");
    return 0;
}
EXPORT_SYMBOL(pcie_fb_init);

#ifndef CONFIG_HISI_BALONG_MODEM_MODULE
module_init(pcie_fb_init);
#endif

MODULE_DESCRIPTION("Pcie Driver");
MODULE_LICENSE("GPL");

