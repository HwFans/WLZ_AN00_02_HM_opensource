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
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/ctype.h>
#include <asm/uaccess.h>
#include <linux/ioctl.h>
#include <linux/poll.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/string.h>
#include <linux/semaphore.h>
#include <linux/proc_fs.h>
#include <securec.h>
#include <mdrv_vcom.h>
#include <mdrv_vcom_agent.h>
#include "vcom_nodes.h"
#include "vcom.h"
#include <bsp_icc.h>


#define THIS_MODU   mod_vcom
#define VCOM_MSGBUFLEN   (VCOM_MEXMSGLEN)
#define VCOM_SIM_CARD_IN 1
#define VCOM_SIMHOTPLUG_IOC_MAGIC		'k'
#define VCOM_SIMHOTPLUG_IOC_INFORM_CARD_INOUT	_IOWR(VCOM_SIMHOTPLUG_IOC_MAGIC, 1,int32_t)
#define VCOM_ICCID_TO_VCOMID(id) (id&0xffff)
#define VCOM_PID_LEN 10
#define VCOM_BIND_PID_CONFIG_IND 0x0006
#define ICCID_TO_VCOMID(id) (id&0xffff)
#define VCOM_WRAP(p, size) ((p>size)?(p-size):(p))

struct vcom_msg_seg {
    unsigned char* buf;
    unsigned int len;
    struct list_head list;
};

struct statx_s {
    unsigned int open;
    unsigned int release;
    unsigned int write;
    unsigned int data_written;
    unsigned int read;
    unsigned int write_file_error;
    unsigned int write_buffer_error;
    unsigned int write_pos_error;
    unsigned int write_len_error;
    unsigned int read_cb_cnt;
    unsigned int read_cnt;
    unsigned int read_byte_cnt;
    unsigned int write_cnt;
    unsigned int write_byte_cnt;
    unsigned int write_full;
    unsigned int sp_alloc_fail;
    unsigned int sp_buf_alloc_fail;
    unsigned int high_add_list;
    unsigned int low_add_list;
    unsigned int read_list_para_err;
    unsigned int high_del_list;
    unsigned int low_del_list;
    unsigned int list_both_empty;
    unsigned int read_buf_para_err;
};

struct vcom_map_s {
    char* name;
    struct cdev cdev;
    dev_t devt;
    struct class* class;
    struct file_operations* ops;
    unsigned int iccid;
    unsigned int flag;
    struct statx_s stat;
    wait_queue_head_t wait;
    struct mutex read_lock;
    struct mutex write_lock;
    spinlock_t readbuf_lock;
    unsigned int format;
    unsigned char writebuf[VCOM_MSGBUFLEN];
    unsigned char iccbuf[VCOM_MSGBUFLEN];
    unsigned char* readbuf;
    unsigned int readbuf_size;
    unsigned int rb_wp;
    unsigned int rb_rp;
    struct list_head high_list;
    struct list_head low_list;
    int (*write_buffer)(struct vcom_map_s *map, char *buf, size_t size, int flag);
    int (*read_buffer)(struct vcom_map_s *map, char __user *buf, size_t count);
    int (*idle)(struct vcom_map_s *map);
};

struct nm_msg_s {
    unsigned int enMsgId;
    unsigned int ulMsgLen;
    unsigned int ulBindPid;
};

struct vcom_ctx_s {
    struct list_head free;
    spinlock_t list_lock;
    unsigned char writebuf[VCOM_MSGBUFLEN];
    spinlock_t iccbuf_lock;
    unsigned char pid[VCOM_PID_LEN];
    struct nm_msg_s pid_msg;
    unsigned int rdcb_total;
    com_tx_cb_f extern_cb;
};

static struct file_operations vcom_dev_fops;
struct vcom_map_s *vcom_sniffer;
struct vcom_msg_seg *seg_sniffer0;
struct vcom_msg_seg *seg_sniffer1;
struct vcom_map_s* g_vcom_map;
struct vcom_ctx_s vcom_ctx = {{0}};
static int vcom_debug = 0;
static int vcom_lock = 0;
void vcom_debug_on(int on)
{
    vcom_debug = on;
}

void vcom_lock_on(int on)
{
    vcom_lock = on;
}

#define vcom_lock(lock, on) if(on){   \
                            spin_lock(lock);    \
                            }

#define vcom_unlock(lock, on) if(on){   \
                            spin_unlock(lock);    \
                            }

#define vcom_trace(x...) do {               \
                        if(vcom_debug)      \
                            pr_err(x);  \
                    }               \
                    while(0);

static int vcom_idle_buf(struct vcom_map_s *map)
{
    return map->rb_wp == map->rb_rp;
}

static int vcom_idle_list(struct vcom_map_s *map)
{
    return list_empty(&map->high_list) && list_empty(&map->low_list);
}

static int vcom_write_list(struct vcom_map_s *map, char *buf, size_t size, int flag)
{
    struct vcom_msg_seg *sp = NULL;
    unsigned long flags;
    vcom_trace("%s\n", __func__);
    if(size > 0xffff) {
        pr_err("[vcom]write size too large\n");
    }
    sp = kzalloc(sizeof(struct vcom_msg_seg), GFP_KERNEL);
    if(sp == NULL) {
        pr_err("[%s]seg mem alloc failed\n", __func__);
        map->stat.sp_alloc_fail++;
        return -1;
    }
    sp->buf = kmalloc(size, GFP_KERNEL);
    if(sp->buf == NULL) {
        kfree(sp);
        pr_err("[%s]buf mem alloc failed\n", __func__);
        map->stat.sp_buf_alloc_fail++;
        return -1;
    }
    seg_sniffer0 = sp;
    memcpy_s(sp->buf, size, buf, size);
    sp->len = size;
    vcom_trace("[%s][copy_to_user]len:%d, msg:%s\n", __func__, sp->len, sp->buf);
    spin_lock_irqsave(&map->readbuf_lock, flags);
    if(flag) {
        list_add(&sp->list, &map->high_list);
        map->stat.high_add_list++;
    } else {
        list_add(&sp->list, &map->low_list);
        map->stat.low_add_list++;
    }
    spin_unlock_irqrestore(&map->readbuf_lock, flags);
    map->stat.write_cnt++;
    map->stat.write_byte_cnt += size;
    wake_up_interruptible(&map->wait);
    return 0;
}

static int vcom_write_buffer(struct vcom_map_s *map, char *buf, size_t size, int flag)
{
    unsigned int rp = map->rb_rp;
    unsigned int wp = map->rb_wp;
    unsigned int buf_size = map->readbuf_size;
    vcom_trace("%s\n", __func__);
    if(rp > wp) {
        if((rp - wp) < size) {
            vcom_trace("[%s]read buffer full\n", __func__);
            map->stat.write_full++;
            return -1;
        }
    } else {
        if((rp + buf_size - wp) < size) {
            vcom_trace("[%s]read buffer full\n", __func__);
            map->stat.write_full++;
            return -1;
        }
    }
    vcom_trace("[%s]wp:%d, rp:%d, size:%d\n", __func__, wp, rp, buf_size);
    if(wp + size < buf_size) {
        vcom_trace("[src]%s\n", buf);
        memcpy_s(map->readbuf + wp, buf_size - wp, buf, size);
        vcom_trace("[dst]%s\n", map->readbuf + wp);
    } else {
        memcpy_s(map->readbuf + wp, buf_size - wp, buf, buf_size - wp);
        memcpy_s(map->readbuf, rp, buf + buf_size - wp, VCOM_WRAP((wp + size), buf_size));
    }
    map->rb_wp = VCOM_WRAP((wp + size), buf_size);
    vcom_trace("[%s]wp:%u, rp%u, size:%zu\n", __func__, wp, rp, size);
    map->stat.write_cnt++;
    map->stat.write_byte_cnt += size;
    wake_up_interruptible(&map->wait);
    return 0;
}

static int vcom_extern_callback(struct vcom_map_s *map, char *buf, size_t size)
{
    vcom_trace("%s\n", __func__);
    if(vcom_ctx.extern_cb) {
        return vcom_ctx.extern_cb(ICCID_TO_VCOMID(map->iccid), buf, size);
    }
    return -1;
}

static int vcom_read_list(struct vcom_map_s *map, char __user *buf, size_t count)
{
    struct vcom_msg_seg *sp = NULL;
    unsigned long flag;
    int len;
    vcom_trace("%s\n", __func__);
    if(!map || !buf) {
        pr_err("[%s]para error\n", __func__);
        map->stat.read_list_para_err++;
        return 0;
    }
    spin_lock_irqsave(&map->readbuf_lock, flag);
    if(!list_empty(&map->high_list)) {
        sp = list_first_entry(&map->high_list,
                              struct vcom_msg_seg, list);
        list_del(&sp->list);
        map->stat.high_del_list++;
    } else if(!list_empty(&map->low_list)) {
        sp = list_first_entry(&map->low_list,
                              struct vcom_msg_seg, list);
        list_del(&sp->list);
        map->stat.low_del_list++;
    } else {
        spin_unlock_irqrestore(&map->readbuf_lock, flag);
        map->stat.list_both_empty++;
        return 0;
    }
    spin_unlock_irqrestore(&map->readbuf_lock, flag);
    seg_sniffer1 = sp;
    vcom_trace("[%s][copy_to_user]len:%d, msg:%s\n", __func__, sp->len, sp->buf);
    if(copy_to_user(buf, sp->buf, sp->len)) {
        return 0;
    }
    map->stat.read_cnt++;
    map->stat.read_byte_cnt += sp->len;
    len = (int)sp->len;
    kfree(sp->buf);
    kfree(sp);
    return len;
}

static int vcom_read_buffer(struct vcom_map_s *map, char __user *buf, size_t count)
{
    ssize_t num0 = 0;
    ssize_t num1 = 0;
    char* p = buf;
    unsigned int rp;
    unsigned int wp;
    unsigned int buf_size;
    vcom_trace("%s\n", __func__);
    if(!map || !buf) {
        pr_err("[%s]para error\n", __func__);
        map->stat.read_buf_para_err++;
        return 0;
    }
    rp = map->rb_rp;
    wp = map->rb_wp;
    buf_size = map->readbuf_size;
    vcom_trace("[%s]rb_wp:0x%x, rb_rp:0x%x\n", __func__, wp, rp)
    if(wp >= rp) {
        num0 = min_t(unsigned int, count, (wp - rp));
        if(copy_to_user(p, map->readbuf + rp, num0)) {
            return 0;
        }
        rp = VCOM_WRAP((rp + num0), buf_size);
    } else {
        num0 = min_t(unsigned int, count, (buf_size - rp));
        if(copy_to_user(p, map->readbuf + rp, num0)) {
            return 0;
        }
        p += num0;
        rp = VCOM_WRAP((rp + num0), buf_size);
        if(num0 < count) {
            num1 = min_t(unsigned int, count - num0, wp);
            if(copy_to_user(p, map->readbuf, num1)) {
                return 0;
            }
            rp = VCOM_WRAP((rp + num1), buf_size);
        }
    }
    map->rb_rp = rp;
    map->stat.read_cnt++;
    map->stat.read_byte_cnt += num0 + num1;
    return num0 + num1;
}


static struct vcom_map_s * get_map(struct inode *inode)
{
    if(inode->i_cdev) {
        return  container_of(inode->i_cdev, struct vcom_map_s, cdev);
    } else {
        return  (struct vcom_map_s *)PDE_DATA(inode);
    }
}

static int vcom_open(struct inode *inode, struct file *filp)
{
    struct vcom_map_s *map = NULL;
    if(inode == NULL) {
        return -EIO;
    }
    if(filp == NULL) {
        return -ENOENT;
    }
    map = get_map(inode);
    map->stat.open++;
    return 0;
}

static int vcom_release(struct inode *inode, struct file *filp)
{
    struct vcom_map_s *map = NULL;
    if(filp == NULL) {
        return -ENOENT;
    }
    map = get_map(inode);
    map->stat.release++;
    return 0;
}

static ssize_t vcom_write(struct file *filp,
                          const char __user *buf, size_t count, loff_t *ppos)
{
    struct vcom_map_s *map = NULL;
    const unsigned char *p = buf;
    ssize_t lcnt = 0;
    unsigned int icc_id;
    int ret;
    int len;
    if(filp == NULL) {
        return -ENOENT;
    }
    map = get_map(filp->f_inode);
    if(buf == NULL) {
        map->stat.write_buffer_error++;
        return -EFAULT;
    }
    if(ppos == NULL) {
        return -EFAULT;
    }
    if(*ppos) {
        map->stat.write_pos_error++;
        return 0;
    }
    if(!count || (count > VCOM_MSGBUFLEN * 4)) {
        map->stat.write_len_error++;
        return -EIO;
    }
    map->stat.write++;
    vcom_trace("%s, type:%x\n", __func__, map->flag);
    icc_id = (map->flag == VCOM_ASYNCOM) ? map->iccid + 1 : map->iccid;
    mutex_lock(&map->write_lock);
    while(count) {
        if(count > VCOM_MSGBUFLEN) {
            len = VCOM_MSGBUFLEN;
        } else {
            len = count;
        }
        if(copy_from_user(map->writebuf, p, len)) {
            mutex_unlock(&map->write_lock);
            return -EFAULT;
        }
        vcom_trace("[%s]:%s, send(%d)\n", __func__, map->writebuf, icc_id);
        pr_info("[vcom] id:%d, write len:%d\n", map->iccid, len);
        ret = bsp_icc_send(ICC_CPU_APLUSB,
                           ICC_CHANNEL_ID_MAKEUP(ICC_CHN_APLUSB_PCIE, icc_id),
                           map->writebuf, len);
        if(ret != len) {
            pr_info("bsp_icc_send len:%d ret:%d\n", len, ret);
        }
        p += len;
        lcnt += len;
        count -= len;
    }
    mutex_unlock(&map->write_lock);
    map->stat.data_written += lcnt;
    return lcnt;
}

void vcom_icc_test(void)
{
    char *buf = "123";
    bsp_icc_send(ICC_CPU_APLUSB, ICC_CHANNEL_ID_MAKEUP(ICC_CHN_APLUSB_PCIE, 0), buf, 4);
}

static ssize_t vcom_write_bindpid(struct file *filp,
                                  const char __user *buf, size_t count, loff_t *ppos)
{
    ssize_t ret;
    struct vcom_map_s *map = NULL;
    vcom_trace("%s, count=%zu\n", __func__, count);
    if(filp == NULL) {
        return -ENOENT;
    }
    map = get_map(filp->f_inode);
    if(buf == NULL) {
        return -EFAULT;
    }
    if(ppos == NULL) {
        return -EFAULT;
    }
    if (*ppos > 0) {
        pr_err("only allow write from start.");
        return 0;
    }
    if(count >= VCOM_PID_LEN || !count) {
        pr_err("pid size illegal\n");
        return -EIO;
    }
    mutex_lock(&g_vcom_map[COM_ID_NMCTRLVCOM].write_lock);
    if(copy_from_user(vcom_ctx.pid, buf, count)) {
        mutex_unlock(&g_vcom_map[COM_ID_NMCTRLVCOM].write_lock);
        return -EFAULT;
    }
    if (kstrtoint(vcom_ctx.pid, VCOM_PID_LEN, &vcom_ctx.pid_msg.ulBindPid)) {
        pr_err("trtoi invalid\n");
        mutex_unlock(&g_vcom_map[COM_ID_NMCTRLVCOM].write_lock);
        return -EIO;
    }
    vcom_trace("ulBindPid:%u\n", vcom_ctx.pid_msg.ulBindPid);
    vcom_trace("sizeof(vcom_ctx.pid_msg):%lu\n", sizeof(vcom_ctx.pid_msg));
    vcom_ctx.pid_msg.enMsgId             = VCOM_BIND_PID_CONFIG_IND;
    vcom_ctx.pid_msg.ulMsgLen            = sizeof(unsigned int);
    ret = g_vcom_map[COM_ID_NMCTRLVCOM].write_buffer(&g_vcom_map[COM_ID_NMCTRLVCOM], (char*)&vcom_ctx.pid_msg, sizeof(vcom_ctx.pid_msg), 1);
    mutex_unlock(&g_vcom_map[COM_ID_NMCTRLVCOM].write_lock);
    if(ret) {
        return 0;
    } else {
        *ppos += sizeof(vcom_ctx.pid_msg);
        return sizeof(vcom_ctx.pid_msg);
    }
}

static ssize_t vcom_read_async(struct file *filp,
                               char __user *buf, size_t count, loff_t *ppos)
{
    struct vcom_map_s *map = NULL;
    ssize_t read_cnt = 0;
    int ret;
    if(filp == NULL) {
        return -ENOENT;
    }
    map = get_map(filp->f_inode);
    if(!buf || !ppos)
        return -EIO;
    if(*ppos > 0)
        return -EIO;
    if(!count)
        return -EIO;
    mutex_lock(&map->read_lock);
    ret = bsp_icc_send(ICC_CPU_APLUSB, ICC_CHANNEL_ID_MAKEUP(ICC_CHN_APLUSB_PCIE, map->iccid),
                       "read_async", strlen("read_async") + 1);
    if(ret != strlen("read_async") + 1) {
        mutex_unlock(&map->read_lock);
        return -EBUSY;
    }
    if(wait_event_interruptible(map->wait, !(map->idle(map)))) {
        mutex_unlock(&map->read_lock);
        return -ERESTARTSYS;
    }
    read_cnt = map->read_buffer(map, buf, count);
    vcom_trace("[%s]read_cnt = %zd\n", __func__, read_cnt);
    *ppos += read_cnt;
    mutex_unlock(&map->read_lock);
    return read_cnt;
}

static ssize_t vcom_read(struct file *filp,
                         char __user *buf, size_t count, loff_t *ppos)
{
    struct vcom_map_s *map = NULL;
    ssize_t read_cnt = 0;
    if(filp == NULL) {
        return -ENOENT;
    }
    map = get_map(filp->f_inode);
    if(buf == NULL) {
        return -EFAULT;
    }
    if(ppos == NULL) {
        return -EFAULT;
    }
    vcom_sniffer = map;
    map->stat.read++;
    mutex_lock(&map->read_lock);
    if(wait_event_interruptible(map->wait, !(map->idle(map)))) {
        mutex_unlock(&map->read_lock);
        return -ERESTARTSYS;
    }
    read_cnt = map->read_buffer(map, buf, count);
    vcom_trace("[%s]read_cnt = %zd\n", __func__, read_cnt);
    mutex_unlock(&map->read_lock);
    pr_info("[vcom] id:%d, read len:%zd\n", map->iccid, read_cnt);
    return read_cnt;
}

static ssize_t vcom_read_bindpid(struct file *filp,
                                 char __user *buf, size_t count, loff_t *ppos)
{
    struct vcom_map_s *map = NULL;
    vcom_trace("%s\n", __func__);
    if(filp == NULL) {
        return -ENOENT;
    }
    map = get_map(filp->f_inode);
    if(!buf || !ppos) {
        vcom_trace("[%s]input para invalid\n", __func__);
        return -EFAULT;
    }
    if(*ppos > 0) {
        vcom_trace("[%s]ppos not zero\n", __func__);
        return 0;
    }
    if (!count) {
        vcom_trace("[%s]count invalid\n", __func__);
        return -EIO;
    }
    map->stat.read++;
    mutex_lock(&map->write_lock);
    count = simple_read_from_buffer(buf, count, ppos, vcom_ctx.pid, strlen(vcom_ctx.pid) + 1);
    vcom_trace("[%s]vcom_ctx.pid = %s, count = %zu\n", __func__, vcom_ctx.pid, count);
    mutex_unlock(&map->write_lock);
    return count;
}

static void vcom_card_status(int card_status)
{
    return;
}

static long vcom_simhotplug_ioctl(struct file *flip, unsigned int cmd, unsigned long arg)
{
    int rc = -EFAULT;
    void __user *argp = (void __user *)arg;
    int card_status;
    if(flip == NULL) {
        return -EFAULT;
    }
    if(argp == NULL) {
        return -EFAULT;
    }
    switch (cmd) {
    case VCOM_SIMHOTPLUG_IOC_INFORM_CARD_INOUT: {
        pr_err("simhotplug_ioctl card status inout.\n");
        if (copy_from_user(&card_status, argp, sizeof(card_status))) {
            return -EFAULT;
        }
        pr_err("simhotplug_ioctl card status card_status= %d.\n", card_status);
        vcom_card_status(card_status);
        rc = 0;
        break;
    }
    default: {
        pr_err("unknown ioctl: %u\n", cmd);
        break;
    }
    }
    return rc;
}

static unsigned int vcom_poll(struct file *file, poll_table *wait)
{
    struct vcom_map_s *map = NULL;
    if(file == NULL) {
        return -EFAULT;
    }
    map = get_map(file->f_inode);
    poll_wait(file, &map->wait, wait);
    if(map->idle(map)) {
        return 0;
    } else {
        return (POLLIN | POLLRDNORM);
    }
}

static long vcom_bastet_ioctl(struct file *flip, unsigned int cmd, unsigned long arg)
{
    int rc = -EFAULT;
    int ret;
    int read_cnt;
    void __user *argp = (void __user *)arg;
    char netdev_name_from[20];
    struct bastet_modem_rab_id info;
    struct vcom_map_s *map = NULL;
    if(NULL == argp) {
        pr_err("bastet_modem ioctl argp is null.\n");
        return rc;
    }
    if(flip == NULL) {
        return -EFAULT;
    }
    map = get_map(flip->f_inode);
    if(map->iccid != COM_ID_BASTET) {
        return rc;
    }
    map = &g_vcom_map[COM_ID_BASTET_IO];
    switch (cmd) {
    case BST_MODEM_IOC_GET_MODEM_RAB_ID: {
        pr_err("bastet_modem ioctl get modem rab id.\n");
        if (copy_from_user(&netdev_name_from, argp, sizeof(netdev_name_from)))
            break;
        mutex_lock(&map->read_lock);
        ret = bsp_icc_send(ICC_CPU_APLUSB, ICC_CHANNEL_ID_MAKEUP(ICC_CHN_APLUSB_PCIE, COM_ID_BASTET_IO),
                           netdev_name_from, sizeof(netdev_name_from));
        if(ret != sizeof(netdev_name_from)) {
            mutex_unlock(&map->read_lock);
            return -EBUSY;
        }
        if(wait_event_interruptible(map->wait, !(map->idle(map)))) {
            mutex_unlock(&map->read_lock);
            return -ERESTARTSYS;
        }
        read_cnt = map->read_buffer(map, (char*)&info, sizeof(info));
        vcom_trace("[%s]read_cnt = %d\n", __func__, read_cnt);
        if (copy_to_user(argp, &info, sizeof(info))) {
            pr_err("[%s]copy_to_user failed\n", __func__);
        }
        rc = 0;
        mutex_unlock(&map->read_lock);
        break;
    }
    default: {
        pr_err("unknown ioctl: %u", cmd);
        break;
    }
    }
    return rc;
}


int vcom_bastet_ioctl_test(void)
{
    int ret;
    int read_cnt;
    char* netdev_name_from = "rmnet0";
    struct bastet_modem_rab_id info;
    struct vcom_map_s *map = &g_vcom_map[COM_ID_BASTET_IO];
    unsigned int cmd = BST_MODEM_IOC_GET_MODEM_RAB_ID;
    pr_err("id:%x\n", map->iccid);
    switch (cmd) {
    case BST_MODEM_IOC_GET_MODEM_RAB_ID: {
        pr_err("bastet_modem ioctl get modem rab id.\n");
        mutex_lock(&map->read_lock);
        pr_err("bsp_icc_send:%x.\n", ICC_CHANNEL_ID_MAKEUP(ICC_CHN_APLUSB_PCIE, map->iccid));
        ret = bsp_icc_send(ICC_CPU_APLUSB, ICC_CHANNEL_ID_MAKEUP(ICC_CHN_APLUSB_PCIE, map->iccid),
                           netdev_name_from, 7);
        if(ret != sizeof(netdev_name_from)) {
            mutex_unlock(&map->read_lock);
            return 0;
        }
        if(wait_event_interruptible(map->wait, !(map->idle(map)))) {
            mutex_unlock(&map->read_lock);
            return -ERESTARTSYS;
        }
        read_cnt = map->read_buffer(map, (char*)&info, sizeof(info));
        vcom_trace("[%s]read_cnt = %d\n", __func__, read_cnt);
        vcom_trace("modem_id:%d, rab_id:%d\n", info.modem_id, info.rab_id);
        mutex_unlock(&map->read_lock);
        break;
    }
    default: {
        pr_err("unknown ioctl: %u", cmd);
        break;
    }
    }
    return 0;
}


static struct file_operations vcom_dev_fops = {
    .owner = THIS_MODULE,
    .open = vcom_open,
    .write = vcom_write,
    .read = vcom_read,
    .release = vcom_release,
    .poll = vcom_poll,
    .unlocked_ioctl = vcom_bastet_ioctl,
};

static struct file_operations vcom_dev_fops_async = {
    .owner = THIS_MODULE,
    .open = vcom_open,
    .write = vcom_write,
    .read = vcom_read_async,
    .release = vcom_release,
    .poll = vcom_poll,
};

static struct file_operations vcom_dev_fops_bindpid = {
    .owner = THIS_MODULE,
    .open = vcom_open,
    .write = vcom_write_bindpid,
    .read = vcom_read_bindpid,
    .release = vcom_release,
    .poll = vcom_poll,
};

static struct file_operations vcom_dev_fops_hotplug = {
    .owner = THIS_MODULE,
    .unlocked_ioctl = vcom_simhotplug_ioctl,
};

static int vcom_icc_readcb(unsigned int id, unsigned int size, void* context)
{
    struct vcom_map_s* map = NULL;
    unsigned int mapid = id & 0xffff;
    int ret;
    vcom_trace("%s id:0x%x, size:%d\n", __func__, id, size);
    if(size > VCOM_MSGBUFLEN || size < 0 || mapid >= COM_ID_BOTTOM) {
        return -1;
    }
    map = &g_vcom_map[mapid];
    vcom_ctx.rdcb_total++;
    map->stat.read_cb_cnt++;
    if(size != bsp_icc_read(id, map->iccbuf, size)) {
        pr_err("[%s]bsp_icc_read error\n", __func__);
        return -1;
    }
    if(com_name_id_map[mapid].closed == VCOM_DEBUG_CLOSE) {
        return 0;
    }
    vcom_trace("[bsp_icc_read][%d]%s\n", size, map->iccbuf);
    if (COM_ID_RNIC == mapid) {
        ret = vcom_extern_callback(map, map->iccbuf, size);
    } else {
        vcom_trace("map format = %x\n", map->format);
        ret = map->write_buffer(map, map->iccbuf, size, 0);
    }
    return ret;
}

static struct file_operations* vcom_ops_setup(unsigned int idx)
{
    switch(com_name_id_map[idx].flag) {
    case VCOM_SYNCCOM:
        return &vcom_dev_fops;
    case VCOM_ASYNCOM:
        return &vcom_dev_fops_async;
    case VCOM_THROUGH:
        return &vcom_dev_fops;
    case VCOM_BINDPID:
        return &vcom_dev_fops_bindpid;
    case VCOM_HOTPLUG:
        return &vcom_dev_fops_hotplug;
    default:
        pr_err("vcom_ops_setup: idx = %x, flag = %x\n", idx, com_name_id_map[idx].flag);
        return NULL;
    }
}

void vcom_map_status(unsigned int index)
{
    struct vcom_map_s* map = NULL;
    char* p = NULL;
    unsigned int i;
    unsigned int j = 0;
    if(index >= COM_ID_BOTTOM) {
        pr_err("[%s]index invalid\n", __func__);
        return;
    }
    map = &g_vcom_map[index];
    pr_err("readbuf wp:0x%x\n", map->rb_wp);
    pr_err("readbuf rp:0x%x\n", map->rb_rp);
    pr_err("readbuf size:0x%x\n", map->readbuf_size);
    if(map->readbuf != NULL) {
        p = kmalloc(map->readbuf_size + 1, GFP_KERNEL);
        if(p == NULL) {
            return;
        }
        for(i = map->rb_rp; i != map->rb_wp;) {
            p[j++] = map->readbuf[i];
            i = (i + 1) % map->readbuf_size;
        }
        p[j] = '\0';
        pr_err("[buf to read]%s\n", p);
        kfree(p);
    } else {
        pr_err("readbuf null\n");
    }
    pr_err("[stat]open:%d\n", map->stat.open);
    pr_err("[stat]release:%d\n", map->stat.release);
    pr_err("[stat]write:%d\n", map->stat.write);
    pr_err("[stat]data_written:%d\n", map->stat.data_written);
    pr_err("[stat]read:%d\n", map->stat.read);
    pr_err("[stat]write_file_error:%d\n", map->stat.write_file_error);
    pr_err("[stat]write_buffer_error:%d\n", map->stat.write_buffer_error);
    pr_err("[stat]write_len_error:%d\n", map->stat.write_len_error);
    pr_err("[stat]read_cb_cnt:%d\n", map->stat.read_cb_cnt);
    pr_err("[stat]read_cnt:%d\n", map->stat.read_cnt);
    pr_err("[stat]read_byte_cnt:%d\n", map->stat.read_byte_cnt);
    pr_err("[stat]write_cnt:%d\n", map->stat.write_cnt);
    pr_err("[stat]write_byte_cnt:%d\n", map->stat.write_byte_cnt);
    pr_err("[stat]write_full:%d\n", map->stat.write_full);
}

static void bsp_vcom_icc_reg(void)
{
    unsigned int size;
    unsigned int i;
    size = sizeof(com_name_id_map) / sizeof(*com_name_id_map);
    for(i = 0; i < size; i++) {
        if(bsp_icc_event_register(ICC_CHANNEL_ID_MAKEUP(ICC_CHN_APLUSB_PCIE, g_vcom_map[i].iccid), vcom_icc_readcb, 0, 0, 0)) {
            pr_err("[%s]bsp_icc_event_register failed\n", __func__);
        }
    }
    bsp_icc_event_register(ICC_CHANNEL_ID_MAKEUP(ICC_CHN_APLUSB_PCIE, COM_EX_ID_POWER_STATE), vcom_power_icc_readcb, 0, 0, 0);
}

int bsp_vcom_init(void)
{
    int ret;
    unsigned int i;
    dev_t devt;
    unsigned int size;
    struct device* dev = NULL;
    vcom_trace("%s\n", __func__);
#ifdef CONFIG_DEBUG_PORT
    pr_err("vcom eng mode\n");
#endif
    size = sizeof(com_name_id_map) / sizeof(*com_name_id_map);
    g_vcom_map = kvzalloc(size * sizeof(*g_vcom_map), GFP_KERNEL);
    if(g_vcom_map == NULL) {
        return -1;
    }
    ret = alloc_chrdev_region(&devt, 0, sizeof(com_name_id_map) / sizeof(*com_name_id_map), "appvcom");
    if (ret) {
        pr_err("alloc_chrdev_region error");
        kfree(g_vcom_map);
        g_vcom_map = NULL;
        return -1;
    }
    for(i = 0; i < size; i++) {
        g_vcom_map[i].name = com_name_id_map[i].name;
        vcom_trace("%s init\n", g_vcom_map[i].name);
        BUG_ON(com_name_id_map[i].id != i);
        g_vcom_map[i].iccid = i;
        g_vcom_map[i].format = com_name_id_map[i].format;
        if(g_vcom_map[i].format == VCOM_MSGPKT) {
            g_vcom_map[i].write_buffer = vcom_write_list;
            g_vcom_map[i].read_buffer = vcom_read_list;
            g_vcom_map[i].idle = vcom_idle_list;
        } else {
            g_vcom_map[i].write_buffer = vcom_write_buffer;
            g_vcom_map[i].read_buffer = vcom_read_buffer;
            g_vcom_map[i].idle = vcom_idle_buf;
        }
        g_vcom_map[i].ops = vcom_ops_setup(i);
        g_vcom_map[i].flag = com_name_id_map[i].flag;
        if(com_name_id_map[i].closed != VCOM_DEBUG_CLOSE) {
            if(VCOM_TYPE_PROC == com_name_id_map[i].type) {
                if(!proc_create_data(g_vcom_map[i].name, S_IRWXU | S_IRWXG, 0, g_vcom_map[i].ops, &g_vcom_map[i])) {
                    pr_err("proc_create_data err\n");
                    break;
                }
            } else if(VCOM_TYPE_VIRTUAL == com_name_id_map[i].type) {
                g_vcom_map[i].devt = devt + i;
                cdev_init(&g_vcom_map[i].cdev, g_vcom_map[i].ops);
                ret = cdev_add(&g_vcom_map[i].cdev, g_vcom_map[i].devt, 1);
                if(ret) {
                    pr_err("cdev_add err\n");
                    break;
                }
                g_vcom_map[i].class = class_create(THIS_MODULE, g_vcom_map[i].name);
                dev = device_create(g_vcom_map[i].class, NULL, g_vcom_map[i].devt, NULL, g_vcom_map[i].name);
                if (IS_ERR(dev)) {
                    pr_err("device_create err\n");
                }
            }
        }
        g_vcom_map[i].readbuf_size = com_name_id_map[i].bufsize;
        if(g_vcom_map[i].readbuf_size) {
            g_vcom_map[i].readbuf = kvzalloc(g_vcom_map[i].readbuf_size, GFP_KERNEL);
            if(!g_vcom_map[i].readbuf) {
                pr_err("g_vcom_map[%d].readbuf kmalloc error\n", i);
                break;
            }
        }
        g_vcom_map[i].rb_rp = 0;
        g_vcom_map[i].rb_wp = 0;
        INIT_LIST_HEAD(&g_vcom_map[i].high_list);
        INIT_LIST_HEAD(&g_vcom_map[i].low_list);
        mutex_init(&g_vcom_map[i].write_lock);
        mutex_init(&g_vcom_map[i].read_lock);
        spin_lock_init(&g_vcom_map[i].readbuf_lock);
        init_waitqueue_head(&g_vcom_map[i].wait);
    }
    vcom_balong_power_init();
    pcie_icc_valid_register(bsp_vcom_icc_reg);
    pr_err("%s done\n", __func__);
    return 0;
}

void __exit bsp_vcom_exit(void)
{
    return;
}

int mdrv_com_txcb_reg(enum com_id_e id, com_tx_cb_f func)
{
    vcom_trace("%s\n", __func__);
    if(id != COM_ID_RNIC) {
        pr_err("com id invalid, id = %d\n", id);
        return -1;
    }
    vcom_ctx.extern_cb = func;
    return 0;
}

int mdrv_com_write(enum com_id_e id, const unsigned char* data, unsigned int s)
{
    int ret;
    vcom_trace("%s\n", __func__);
    if(data == NULL) {
        pr_err("data null\n");
        return -1;
    }
    if(s > VCOM_MEXMSGLEN) {
        pr_err("ovsersize\n");
        return -1;
    }
    if(id != COM_ID_RNIC) {
        pr_err("com id invalid, id = %d\n", id);
        return -1;
    }
    ret = bsp_icc_send(ICC_CPU_APLUSB, ICC_CHANNEL_ID_MAKEUP(ICC_CHN_APLUSB_PCIE, COM_ID_RNIC), data, s);
    return (ret == s) ? 0 : (-1);
}

#ifndef CONFIG_HISI_BALONG_MODEM_MODULE
module_init(bsp_vcom_init);
#endif




