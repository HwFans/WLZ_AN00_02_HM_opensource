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

/*lint --e{528,537,715} */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/poll.h>
#include <linux/cdev.h>
#include <linux/platform_device.h>
#include <osl_spinlock.h>
#include "mdrv_errno.h"
#include <bsp_om_enum.h>
#include <bsp_reset.h>
#include <bsp_dump.h>
#include <bsp_slice.h>
#include <linux/ctype.h>
#include "bsp_llt.h"
#include <securec.h>
#include <bsp_icc.h>
#include <bsp_power_state.h>
#include <bsp_print.h>
#define THIS_MODU mod_onoff
struct balong_power_plat_data {
    u32 modem_state;
    u32 modem_reset0;
    u32 modem_reset1;
    u32 modem_reset2;
    state_cb cb;
};
#define MODEM_RESET_NUM 3
struct modem_reset_priv_s {
    char* name;
    dev_t devt;
    struct cdev reset_cdev;
    struct class* class;
    unsigned int modem_reset_stat;
    unsigned int flag;
    state_cb cb;
    wait_queue_head_t wait;
};

struct modem_reset_priv_s mdm_rst_priv[MODEM_RESET_NUM] = {
    [0] = {
        .name = "modem0_reset",
        .modem_reset_stat = MODEM_READY,
        .flag = 0,
    },
    [1] = {
        .name = "modem1_reset",
        .modem_reset_stat = MODEM_READY,
        .flag = 0,
    },
    [2] = {
        .name = "modem2_reset",
        .modem_reset_stat = MODEM_READY,
        .flag = 0,
    },
};

static struct balong_power_plat_data* balong_driver_plat_data = NULL;

/*To make modem poweroff called only once when there are two rilds.*/
spinlock_t modem_power_spinlock;


int bsp_set_modem_state(enum modem_state_node node, unsigned int state)
{
    if (balong_driver_plat_data == NULL) {
        pr_err("Balong_power %s:%d not init.\n", __FUNCTION__, __LINE__);
        return -EINVAL;
    }
    if (state >= MODEM_INVALID) {
        pr_err("Balong_power %s:%d invalid state 0x%x.\n", __FUNCTION__, __LINE__, state);
        return -EINVAL;
    }
    switch(node) {
    case modem_state_e:
        balong_driver_plat_data->modem_state = state;
        break;
    case modem_reset0_e:
        mdm_rst_priv[0].modem_reset_stat = state;
        mdm_rst_priv[0].flag = 1;
        wake_up_interruptible(&mdm_rst_priv[0].wait);
        break;
    case modem_reset1_e:
        mdm_rst_priv[1].modem_reset_stat = state;
        mdm_rst_priv[1].flag = 1;
        wake_up_interruptible(&mdm_rst_priv[1].wait);
        break;
    case modem_reset2_e:
        mdm_rst_priv[2].modem_reset_stat = state;
        mdm_rst_priv[2].flag = 1;
        wake_up_interruptible(&mdm_rst_priv[2].wait);
        break;
    default:
        return -1;
    }
    if (balong_driver_plat_data->modem_state == MODEM_READY) {
        pr_err("Balong_power  set state %d ,time slice %d\n",  state, bsp_get_elapse_ms());
    } else {
        pr_err("Balong_power  set state %d\n", state);
    }
    return 0;
}

int bsp_modem_state_cb_register(state_cb cb)
{
    if(balong_driver_plat_data != NULL) {
        balong_driver_plat_data->cb = cb;
    }
    return 0;
}

int vcom_power_icc_readcb(unsigned int id, unsigned int size, void* p)
{
    pr_err("[vcom_power_icc_readcb] id = 0x%x, size=%d\n", id, size);
    if(size != sizeof(balong_driver_plat_data->modem_state)) {
        return -1;
    }
    if(size != bsp_icc_read(id, (unsigned char*)&balong_driver_plat_data->modem_state, size)) {
        pr_err("[%s]bsp_icc_read error\n", __func__);
        return -1;
    }
    return 0;
}

static ssize_t balong_power_get(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t len;
    if (balong_driver_plat_data == NULL) {
        pr_err("Balong_power %s:%d not init.\n", __FUNCTION__, __LINE__);
        return 0;
    }
    if (balong_driver_plat_data->modem_state >= MODEM_INVALID) {
        pr_err("Balong_power : %s:%d Invalid state 0x%x now is set.\n", __FUNCTION__, __LINE__, balong_driver_plat_data->modem_state);
        return 0;
    }
    len = snprintf_s(buf, strlen(modem_state_str[balong_driver_plat_data->modem_state]) + 2, strlen(modem_state_str[balong_driver_plat_data->modem_state]) + 1,
                     "%s\n", modem_state_str[balong_driver_plat_data->modem_state]);
    return len;
}
EXPORT_SYMBOL_GPL(balong_power_get);

ssize_t modem_reset_set(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    if(balong_driver_plat_data != NULL) {
        if(balong_driver_plat_data->cb) {
            return balong_driver_plat_data->cb(buf, count);
        }
    }
    return (ssize_t)count;
}

ssize_t modem_state_write(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return (ssize_t)count;
}
EXPORT_SYMBOL_GPL(modem_state_write);
/*lint -save -e* */
static DEVICE_ATTR(state, 0660, balong_power_get, modem_reset_set);
static DEVICE_ATTR(modem_state, 0660, balong_power_get, modem_state_write);
/*lint -restore */

static int __init bsp_power_probe(struct platform_device *pdev)
{
    int ret = 0;
    balong_driver_plat_data = pdev->dev.platform_data;
    ret |= device_create_file(&(pdev->dev), &dev_attr_state);
    ret |= device_create_file(&(pdev->dev), &dev_attr_modem_state);
    if (ret) {
        pr_err("fail to creat modem boot sysfs\n");
        return ret;
    }
    return ret;
}

static struct balong_power_plat_data  balong_power_plat_data = {
    .modem_state = MODEM_NOT_READY,
    .modem_reset0 = MODEM_READY,
    .modem_reset1 = MODEM_READY,
    .modem_reset2 = MODEM_READY,
};

static struct platform_device balong_power_device = {
    .name = "balong_power",
    .id = -1,
    .dev = {
        .platform_data = &balong_power_plat_data,
    },/*lint !e785*/
};/*lint !e785*/

static struct platform_driver balong_power_drv = {
    .probe      = bsp_power_probe,
    .driver     = {
        .name     = "balong_power",
        .owner    = THIS_MODULE,/*lint !e64*/
    },/*lint !e785*/
};/*lint !e785*/

static int modem_reset_open(struct inode *inode, struct file *filp)
{
    int i = 0;
    if(inode == NULL) {
        return -EIO;
    }
    if(filp == NULL) {
        return -ENOENT;
    }
    for (i = 0; i < MODEM_RESET_NUM; i++) {
        if (MINOR(mdm_rst_priv[i].devt) == iminor(inode)) {
            filp->private_data = &mdm_rst_priv[i];
            pr_err("Balong_power %s:%d init. devt:%d\n", __FUNCTION__, __LINE__, mdm_rst_priv[i].devt);
            return 0;
        }
    }
    return 0;
}

static int modem_reset_release(struct inode *inode, struct file *filp)
{
    if(filp == NULL) {
        return -ENOENT;
    }
    return 0;
}
static ssize_t modem_reset_read(struct file *filp,
                                char __user *buf, size_t count, loff_t *ppos)
{
    ssize_t len = 0;
    struct modem_reset_priv_s *priv = NULL;
    if(filp == NULL) {
        return -ENOENT;
    }
    if(buf == NULL) {
        return -EFAULT;
    }
    if(ppos == NULL) {
        return -EFAULT;
    }
    priv = (struct modem_reset_priv_s *)filp->private_data;
    if (priv == NULL) {
        pr_err("Balong_power %s:%d not init.\n", __FUNCTION__, __LINE__);
        return 0;
    }
    if (priv->modem_reset_stat >= MODEM_INVALID) {
        pr_err("Balong_power : %s:%d Invalid state 0x%x now is set.\n", __FUNCTION__, __LINE__, priv->modem_reset_stat);
        return 0;
    }
    if(wait_event_interruptible(priv->wait, priv->flag)) {
        return -ERESTARTSYS;
    }
    priv->flag = 0;
    len = strlen(modem_state_str[priv->modem_reset_stat]) + 1;
    printk(KERN_ERR "Balong_power pos:%llu, count:%zu, len:%zd\n", *ppos, count, len);
    if (*ppos > 0) {
        printk(KERN_ERR "Balong_power ppos is %llu\n", *ppos);
        return 0;
    }
    if (count < len) {
        printk(KERN_ERR "Balong_power usr count need larger ,count is 0x%zd\n", len);
        return -EFAULT;
    }
    if(copy_to_user(buf, modem_state_str[priv->modem_reset_stat], len)) {
        printk(KERN_ERR "Balong_power copy to user fail\n");
        return -EFAULT;
    }
    return len;
}

static unsigned int modem_reset_poll(struct file *filp, poll_table *wait)
{
    struct modem_reset_priv_s *priv = filp->private_data;
    if (priv != NULL) {
        printk(KERN_ERR "Balong_power wait before\n");
        poll_wait(filp, &priv->wait, wait);
        printk(KERN_ERR "Balong_power wait after\n");
    }
    printk(KERN_ERR "Balong_power wait after1\n");
    return (POLLIN | POLLRDNORM);
}

static struct file_operations modem_reset_fops = {
    .owner = THIS_MODULE,
    .open = modem_reset_open,
    .read = modem_reset_read,
    .release = modem_reset_release,
    .poll = modem_reset_poll,
};

int vcom_balong_power_init(void)
{
    int ret;
    unsigned int i;
    dev_t devt;
    struct device* dev = NULL;
    ret = platform_device_register(&balong_power_device);
    if(ret) {
        pr_err("register his_modem boot device failed.\n");
        return ret;
    }
    spin_lock_init(&modem_power_spinlock);
    ret = platform_driver_register(&balong_power_drv);  /*lint !e64*/
    if(ret) {
        pr_err("register his_modem boot driver failed.\n");
        platform_device_unregister(&balong_power_device);
    }
    ret = alloc_chrdev_region(&devt, 0, 3, "modem_reset");
    if (ret) {
        pr_err("alloc_chrdev_region error");
        return -1;
    }
    for(i = 0; i < 3; i++) {
        pr_err("init %s\n", mdm_rst_priv[i].name);
        init_waitqueue_head(&mdm_rst_priv[i].wait);
        mdm_rst_priv[i].devt = MKDEV(MAJOR(devt), i);
        cdev_init(&mdm_rst_priv[i].reset_cdev, &modem_reset_fops);
        ret = cdev_add(&mdm_rst_priv[i].reset_cdev, mdm_rst_priv[i].devt, 1);
        if(ret) {
            pr_err("cdev_add err\n");
            break;
        }
        mdm_rst_priv[i].class = class_create(THIS_MODULE, mdm_rst_priv[i].name);
        if(!mdm_rst_priv[i].class ) {
            return -1;
        }
        pr_err("devt =  %d\n", mdm_rst_priv[i].devt);
        dev = device_create(mdm_rst_priv[i].class, NULL, mdm_rst_priv[i].devt, &mdm_rst_priv[i], mdm_rst_priv[i].name);
        if (IS_ERR(dev)) {
            pr_err("device_create err\n");
        }
    }
    return ret;
}


