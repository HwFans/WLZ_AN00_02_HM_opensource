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

#include <bsp_dump.h>
#include "icc_core.h"
#include <securec.h>
#include <linux/of_device.h>

#include <linux/version.h>
#include <linux/dma-mapping.h>
#include <linux/syscore_ops.h>
#undef THIS_MODU
#define THIS_MODU mod_icc
extern struct icc_control g_icc_ctrl;
extern u32 g_iccchannel_recvtimes[ICC_CHN_ID_MAX];
extern u32 g_iccchannel_sendtimes[ICC_CHN_ID_MAX];

void icc_restore_recv_channel_flag(struct icc_channel_fifo *channel_fifo)
{
    /* nothing to do */

    return;
}

s32 icc_channel_has_data(void)
{
    /*lint --e{53, 58, 56 } */
    s32 i = 0;
    u32 read = 0;
    u32 write = 0;
    struct icc_channel_fifo *fifo = NULL;
    struct icc_channel_packet packet = {0};

    for (i = 0; i < (int)ICC_CHN_ID_MAX; i++) {
        if (NULL == g_icc_ctrl.channels[i] || i == ICC_CHN_APLUSB_IFC || i == ICC_CHN_APLUSB_PCIE) {
            continue;
        }
        fifo = g_icc_ctrl.channels[i]->fifo_recv;
        read = fifo->read;
        write = fifo->write;
        if (read != write) /* has data to be handled */
        {
            icc_print_error("%s[channel-%d] stop suspend flow\n", g_icc_ctrl.channels[i]->name, i);
            if (ICC_CHN_IFC == i || ICC_CHN_MCORE_ACORE == i || ICC_CHN_MCORE_CCORE == i) {
                while (read < write) {
                    if (fifo_get(fifo, ((u32)i << 16), (u8 *)&packet, sizeof(packet), &read) != sizeof(packet)) {
                        break;
                    }
                    icc_sleep_flag_set();
                    if (icc_channel_packet_dump(&packet) != ICC_OK) {
                        break;
                    }
                    read = (read + packet.len);
                    read = (read >= fifo->size) ? (read - fifo->size) : (read);
                }
            }
            __pm_stay_awake(&g_icc_ctrl.wake_lock);
            if (!g_icc_ctrl.channels[i]->mode.union_stru.no_task) {
                if (g_icc_ctrl.channels[i]->mode.union_stru.task_shared)
                    osl_sem_up(&g_icc_ctrl.shared_task_sem);
                else
                    osl_sem_up(&(g_icc_ctrl.channels[i]->private_task_sem)); /*lint !e661 */
            }
            return ICC_BUSY; /*lint !e454 */
        }
    }

    return ICC_OK;
}
/* =====================BEGIN===================== */

#ifdef CONFIG_APLUSB_PCIE_ICC

#define PCIE_ICC_BUFFER_SIZE 1024 * 1024 * 2
extern int bsp_pcie_icc_init_callback(void);
/* =====================EP SIDE===================== */
#ifndef CONFIG_APLUSB_PCIE_ICC_RC_SIDE

unsigned long g_pcie_icc_ep_bar_phyaddr, g_pcie_icc_ep_bar_viraddr;
unsigned int g_pcie_linkdown_flag = 0;
struct platform_device *modem_pcieicc_ep_pdev;

static int pcieicc_ep_driver_probe(struct platform_device *pdev)
{
    dma_set_mask_and_coherent(&pdev->dev, DMA_BIT_MASK(64));

    modem_pcieicc_ep_pdev = pdev;

    return 0;
}

static int pcieicc_ep_driver_remove(struct platform_device *pdev)
{
    return 0;
}

static const struct of_device_id pcieicc_ep_dev_of_match[] = {
    {
        .compatible = "hisilicon,pcieicc_ep_bar_mem",
        .data = NULL,
    },
    {},
};

static struct platform_driver pcieicc_ep_driver = {
    .probe  = pcieicc_ep_driver_probe,
    .remove = pcieicc_ep_driver_remove,
    .driver = {
        .name = "pcieicc_ep_bar_mem",
        .of_match_table = pcieicc_ep_dev_of_match,
    },
};

int pcie_send_icc_msi(void)
{
    s32 ret = ICC_OK;
    if (ICC_ERR == bsp_pcie_ep_send_msi(PCIE_EP_MSI_ICC)) {
        ret = ICC_PCIE_MSI_SEND_FAIL;
        icc_print_error("pcie ep send msi failed\n");
        return ret;
    }
    return ret;
}

int pcie_icc_vote_lock(u32 channel_id)
{
    int ret = 0;
    if ((channel_id == ICC_CHN_APLUSB_IFC) || (channel_id == ICC_CHN_APLUSB_PCIE)) {
        ret = bsp_pcie_ep_vote_lock(PCIE_USER_ICC, 0x1);
    }
    return ret;
}

int pcie_icc_vote_unlock(u32 channel_id)
{
    int ret = 0;
    if ((channel_id == ICC_CHN_APLUSB_IFC) || (channel_id == ICC_CHN_APLUSB_PCIE)) {
        bsp_pcie_ep_vote_unlock(PCIE_USER_ICC);
    }
    return ret;
}

int pcie_icc_ep_msi_int(enum pcie_rc_to_ep_msi_id id, irq_handler_t handler, const char *name, void *data)
{
    s32 ret = ICC_OK;
    if (ICC_ERR == bsp_pcie_ep_msi_request(id, handler, name, data)) {
        ret = ICC_REGISTER_PCIE_MSI_CB_FAIL;
        icc_print_error("pcie ep msi request failed\n");
        return ret;
    }
    return ret;
}
void pcie_icc_msi_int(irq_handler_t handler, const char *name, void *data)
{
    pcie_icc_ep_msi_int(PCIE_RC_MSI_ICC, handler, name, data);
}

int bsp_pcie_icc_bar_config_callback(void)
{
    int ret = 0;
    dma_addr_t pcie_icc_phy_addr = 0;
    void *pcie_icc_virt_addr = NULL;

    ret = platform_driver_register(&pcieicc_ep_driver);
    if (ret != 0) {
        icc_print_error("pcieicc_ep_platform_driver_register failed\n");
        return ret;
    }
    /* malloc memory */
    pcie_icc_virt_addr = dma_alloc_coherent(&modem_pcieicc_ep_pdev->dev, PCIE_ICC_BUFFER_SIZE, &pcie_icc_phy_addr,
                                            GFP_KERNEL);

    if (pcie_icc_virt_addr == NULL) {
        icc_print_error("dma allocation memory failed");
        return ICC_ERR;
    }

    memset_s(pcie_icc_virt_addr, PCIE_ICC_BUFFER_SIZE, 0, PCIE_ICC_BUFFER_SIZE);

    /* pcie config */
    g_pcie_icc_ep_bar_phyaddr = (pcie_icc_phy_addr + BAR_SIZE_1M) & 0xfff00000;
    g_pcie_icc_ep_bar_viraddr = (uintptr_t)pcie_icc_virt_addr + (g_pcie_icc_ep_bar_phyaddr - pcie_icc_phy_addr);
    ret = bsp_pcie_ep_bar_config(PCIE_BAR_ICC, BAR_SIZE_256K, g_pcie_icc_ep_bar_phyaddr);
    if (ret) {
        icc_print_error("pcie ep ICC bar config failed\n");
    }
    return ret;
}

int pcie_icc_ep_init_callback(u32 user_id, u32 user_action_id, void *callback_args)
{
    int ret = 0;
    switch (user_action_id) {
        case PCIE_EP_CB_BAR_CONFIG:
            icc_print_error("pcie_icc_ep_init_callback bar config!\n");
            ret = bsp_pcie_icc_bar_config_callback();
            break;
        case PCIE_EP_CB_PCIE_INIT_DONE:
            icc_print_error("pcie_icc_ep_init_callback init done!\n");
            ret = bsp_pcie_icc_init_callback();
            g_pcie_linkdown_flag = 0;
            break;
        case PCIE_EP_CB_EXIT:
            g_pcie_linkdown_flag = 1;
            icc_print_error("pcie_icc_ep_init_callback eixt!\n");
            (void)bsp_pcie_ep_msi_free(PCIE_RC_MSI_ICC);
            break;
        case PCIE_EP_CB_LINKDOWN:
            g_pcie_linkdown_flag = 1;
            icc_print_error("pcie_icc_ep_init_callback linkdown!\n");
            break;
        default:
            break;
    }

    return ret;
}
int pcie_icc_callback_init(void)
{
    int ret = 0;
    struct pcie_callback_info pcie_icc_callback_info = {
        .callback = pcie_icc_ep_init_callback,
        .callback_args = NULL,
    };
    ret = bsp_pcie_ep_cb_register(PCIE_USER_ICC, &pcie_icc_callback_info);
    return ret;
}

postcore_initcall_sync(pcie_icc_callback_init);

/* =====================RC SIDE===================== */
#else

unsigned long pcie_icc_rc_bar_phyaddr, g_pcie_icc_rc_bar_viraddr;

notify pcie_icc_register_func[50] = {0};
unsigned int pcie_icc_index = 0;
unsigned int g_pcie_linkdown_flag = 1;
unsigned int g_pcie_icc_dpm_flag = 0;
void pcie_icc_valid_register(notify func)
{
    pcie_icc_register_func[pcie_icc_index++] = func;
}

void pcie_icc_notify(void)
{
    unsigned int i;
    for (i = 0; i < pcie_icc_index; i++) {
        if (pcie_icc_register_func[i] != NULL) {
            pcie_icc_register_func[i]();
        }
    }
}

int pcie_send_icc_msi(void)
{
    s32 ret = ICC_OK;
    if (ICC_ERR == bsp_pcie_rc_send_msi(PCIE_RC_MSI_ICC)) {
        ret = ICC_PCIE_MSI_SEND_FAIL;
        icc_print_error("pcie rc send msi failed\n");
        return ret;
    }
    return ret;
}

int pcie_icc_vote_lock(u32 channel_id)
{
    int ret = 0;
    if ((channel_id == ICC_CHN_APLUSB_IFC) || (channel_id == ICC_CHN_APLUSB_PCIE)) {
        ret = bsp_pcie_rc_vote_lock(PCIE_USER_ICC, 0x1);
    }
    return ret;
}

int pcie_icc_vote_unlock(u32 channel_id)
{
    int ret = 0;
    if ((channel_id == ICC_CHN_APLUSB_IFC) || (channel_id == ICC_CHN_APLUSB_PCIE)) {
        bsp_pcie_rc_vote_unlock(PCIE_USER_ICC);
    }
    return ret;
}

int pcie_icc_rc_msi_int(enum pcie_ep_to_rc_msi_id id, irq_handler_t handler, const char *name, void *data)
{
    s32 ret = ICC_OK;
    if (ICC_ERR == bsp_pcie_rc_msi_request(id, handler, name, data)) {
        ret = ICC_REGISTER_PCIE_MSI_CB_FAIL;
        icc_print_error("icc RC msi request failed\n");
        return ret;
    }
    return ret;
}
void pcie_icc_msi_int(irq_handler_t handler, const char *name, void *data)
{
    pcie_icc_rc_msi_int(PCIE_EP_MSI_ICC, handler, name, data);
}

void set_pcie_icc_first_user_flag(void)
{
    g_pcie_icc_dpm_flag = 1;
}
static struct syscore_ops pcie_icc_rcside_dpm_ops = {
    .resume = set_pcie_icc_first_user_flag,
};

int pcie_icc_rc_init(void)
{
    /* get bar addr */
    pcie_icc_rc_bar_phyaddr = bsp_pcie_rc_get_bar_addr(PCIE_BAR_ICC);
    if (!pcie_icc_rc_bar_phyaddr) {
        icc_print_error("get bar addr failed!\n");
        return ICC_ERR;
    }
    /* get bar virt addr */
    g_pcie_icc_rc_bar_viraddr = (unsigned long)(uintptr_t)ioremap(pcie_icc_rc_bar_phyaddr,
                                                     bsp_pcie_rc_get_bar_size(PCIE_BAR_ICC) + 1);
    if (!g_pcie_icc_rc_bar_viraddr) {
        icc_print_error(" rc side bar addr ioremap fail!\n");
        return ICC_ERR;
    }

    bsp_pcie_icc_init_callback();

    pcie_icc_notify();

    icc_print_error("pcie_icc_rc_init_callback finished!\n");

    return ICC_OK;
}
#define print_buff_size 200
int pcie_icc_rc_init_callback(u32 user_id, u32 user_action_id, void *callback_args)
{
    int ret = 0, i = 0;
    char print_buf[print_buff_size] = {0};
    unsigned int cnt = 0;
    switch (user_action_id) {
        case PCIE_RC_CB_ENUM_DONE:
            icc_print_error("pcie_icc_rc_init_callback enum done!\n");
            ret = pcie_icc_rc_init();
            g_pcie_linkdown_flag = 0;
            break;
        case PCIE_RC_CB_EXIT:
            g_pcie_linkdown_flag = 1;
            icc_print_error("pcie_icc_rc_init_callback eixt!\n");
            (void)bsp_pcie_rc_msi_free(PCIE_EP_MSI_ICC);
            break;
        case PCIE_RC_CB_LINKDOWN:
            g_pcie_linkdown_flag = 1;
            icc_print_error("pcie_icc_rc_init_callback linkdown!\n");
            break;
        case PCIE_RC_CB_RESUME:
            icc_print_info("[C SR]PCIE_IFC recvtimes is:%d, PCIE_VCOM recvtimes is:%d.\n",
                           g_iccchannel_recvtimes[ICC_CHN_APLUSB_IFC], g_iccchannel_recvtimes[ICC_CHN_APLUSB_PCIE]);
            cnt += snprintf_s((char *)print_buf, (size_t)print_buff_size, (size_t)(print_buff_size - 1),
                              "[C SR]PCIE_ICC channels sendtimes:");
            for (i = 0; i < ICC_CHN_ID_MAX; i++) {
                if (cnt >= print_buff_size) {
                    return -1;
                }
                cnt += snprintf_s((char *)print_buf + cnt, (size_t)(print_buff_size - cnt),
                                  (size_t)(print_buff_size - cnt - 1), "%d,", g_iccchannel_sendtimes[i]);
            }
            if (cnt >= print_buff_size) {
                return -1;
            }
            cnt += snprintf_s((char *)print_buf + cnt, (size_t)(print_buff_size - cnt),
                              (size_t)(print_buff_size - cnt - 1), "\n");
            icc_print_info("%s", print_buf);
            break;
        default:
            break;
    }

    return ret;
}

int pcie_icc_callback_init(void)
{
    int ret = 0;
    struct pcie_callback_info pcie_icc_callback_info = {
        .callback = pcie_icc_rc_init_callback,
        .callback_args = NULL,
    };
    icc_print_error("[pcie_icc] init begin\n");
    register_syscore_ops(&pcie_icc_rcside_dpm_ops);
    ret = bsp_pcie_rc_cb_register(PCIE_USER_ICC, &pcie_icc_callback_info);
    return ret;
}

#ifndef CONFIG_HISI_BALONG_MODEM_MODULE
postcore_initcall_sync(pcie_icc_callback_init);
#endif

#endif
#endif

/* =====================END===================== */

void icc_shared_sem_init(void)
{
    osl_sem_init(ICC_SEM_FULL, &g_icc_ctrl.shared_task_sem);
}

void icc_private_sem_init(osl_sem_id *private_sem)
{
    osl_sem_init(ICC_SEM_FULL, private_sem);
}

int icc_shared_task_init(void)
{
    return osl_task_init("icc_shared", ICC_TASK_SHARED_PRI, ICC_TASK_STK_SIZE, icc_task_shared_func,
                         NULL,                                /*lint !e611 */
                         (void *)&g_icc_ctrl.shared_task_id); /*lint !e611 */
}

void icc_system_error(u32 mod_id, u32 arg1, u32 arg2, char *data, u32 length)
{
    system_error(mod_id, arg1, arg2, data, length);
}

int icc_pm_notify(struct notifier_block *nb, unsigned long event, void *dummy)
{
    if (event == PM_SUSPEND_PREPARE) {
        return icc_channel_has_data();
    }

    return ICC_OK;
}

static void icc_pm_notify_init(void)
{
    errno_t err = EOK;
    err = memset_s(&g_icc_ctrl.pm_notify, sizeof(g_icc_ctrl.pm_notify), 0, sizeof(g_icc_ctrl.pm_notify));
    if (err != EOK) {
        return;
    }
    g_icc_ctrl.pm_notify.notifier_call = icc_pm_notify;
    register_pm_notifier(&g_icc_ctrl.pm_notify);
}

void icc_wake_lock_init(struct wakeup_source *lock, const char *name)
{
    wakeup_source_init(lock, name);
}
void icc_wake_lock(struct wakeup_source *lock)
{
    __pm_stay_awake(lock); /*lint !e454 */
} /*lint !e454 */
void icc_wake_unlock(struct wakeup_source *lock)
{
    __pm_relax(lock); /*lint !e455 */
}

extern s32 bsp_reset_ccpu_status_get(void);

int icc_ccore_is_reseting(u32 cpuid)
{
#ifdef CONFIG_APLUSB_PCIE_ICC_RC_SIDE
    if ((0 == bsp_reset_ccpu_status_get()) && (ICC_CPU_APLUSB == cpuid))
#else
    if ((0 == bsp_reset_ccpu_status_get()) && ((ICC_CPU_MODEM == cpuid)||(ICC_CPU_NRCCPU == cpuid)))
#endif
    {
        return 1;
    }

    return ICC_OK;
}

s32 bsp_icc_channel_reset(drv_reset_cb_moment_e stage, int usrdata)
{
    struct icc_channel *channel = NULL;
    u32 i = 0;
    // int len = 0;
    if (MDRV_RESET_RESETTING == stage) {
        for (i = ICC_CHN_ACORE_CCORE_MIN; i < ICC_CHN_ACORE_CCORE_MAX; i++) {
            channel = g_icc_ctrl.channels[i];
            if (NULL == channel) {
                continue;
            }
            channel->fifo_send->read = 0;
            channel->fifo_send->write = 0;
            channel->fifo_recv->read = 0;
            channel->fifo_recv->write = 0;
        }
        // 新增Acore 和NRcore 之间的通道处理
        for (i = ICC_CHN_IQI; i <= ICC_STATIC_CHN_ID_MAX; i++) {
            if ((i == ICC_CHN_APLUSB_IFC) || (i == ICC_CHN_APLUSB_PCIE) || (i == ICC_CHN_ACORE_HIFI)) {
                continue;
            }
            if (g_icc_ctrl.channels[i]) {
                // 新增的IQI 通道单独处理
                g_icc_ctrl.channels[i]->fifo_send->read = 0;
                g_icc_ctrl.channels[i]->fifo_send->write = 0;
                g_icc_ctrl.channels[i]->fifo_recv->read = 0;
                g_icc_ctrl.channels[i]->fifo_recv->write = 0;
            }
        }
    }
    return ICC_OK;
}

void bsp_icc_channel_uninit(u32 real_channel_id)
{
    struct icc_channel *channel = NULL;

    channel = g_icc_ctrl.channels[real_channel_id];

    if ((!channel->mode.union_stru.task_shared) && (!channel->mode.union_stru.no_task)) {
        kthread_stop(channel->private_task_id);
        (void)osl_sema_delete(&channel->private_task_sem);
    }

    if (!channel->mode.union_stru.ipc_shared) {
        (void)bsp_ipc_int_disable((ipc_int_lev_e)channel->ipc_recv_irq_id);
        (void)bsp_ipc_int_disconnect((ipc_int_lev_e)channel->ipc_recv_irq_id);
    }

    icc_safe_free(channel->vector);
    (void)memset_s(channel->fifo_send, sizeof(struct icc_channel_fifo) + channel->fifo_send->size, 0,
                   sizeof(struct icc_channel_fifo) + channel->fifo_send->size); /*lint !e665 */
    icc_safe_free(channel);
}

void icc_wakeup_flag_set(void)
{
    g_icc_ctrl.wake_up_flag = 1;
}

void icc_sleep_flag_set(void)
{
    g_icc_ctrl.sleep_flag = 1;
}

u32 bsp_icc_channel_status_get(u32 real_channel_id, u32 *channel_stat)
{
    struct icc_channel *channel = g_icc_ctrl.channels[real_channel_id];

    if (NULL == channel) {
        *channel_stat = ICC_CHN_CLOSED;
        return *channel_stat;
    }

    *channel_stat = channel->state;
    return *channel_stat;
}

int icc_pm_init(void)
{
    (void)icc_pm_notify_init();
    return ICC_OK;
}

EXPORT_SYMBOL(bsp_icc_channel_status_get);
EXPORT_SYMBOL(icc_channel_has_data);
