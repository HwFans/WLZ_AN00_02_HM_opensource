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
/*lint --e{438,525,539,550,570,628,701,713,718,732,734,737,746,813} */
#include <of.h>
#include "securec.h"
#include "osl_types.h"
#include "osl_sem.h"
#include "osl_bio.h"
#include "osl_thread.h"
#include "bsp_sysctrl.h"
#include "bsp_dump.h"
#include "bsp_slice.h"
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/kthread.h>
#include <linux/sched.h>
#include <linux/jiffies.h>
#include <linux/gpio.h>
#include <linux/gpio-fan.h>
#include <linux/of_gpio.h>
#include <linux/atomic.h>
#include <linux/timer.h>
#include <linux/pm_wakeup.h>
#include <linux/clk.h>
#include <linux/suspend.h>
#include <product_config.h>
#include "dump_mdmext_uart_comm.h"
#include "dump_mdmext_uart.h"
#include "dump_mdmext_debug.h"
#undef THIS_MODU
#define THIS_MODU mod_dump

struct dump_mdmext_uart_ctrl_s g_dump_mdmext_uart_ctrl = {
    {0},
};
u32 g_uart_err_cnt = 0;
int dump_mdmext_uart_irq_disable(void)
{
    if (g_dump_mdmext_uart_ctrl.uart_port.irq_num) {
        disable_irq_nosync(g_dump_mdmext_uart_ctrl.uart_port.irq_num);
    }
    return BSP_OK;
}

int bsp_dump_mdmext_uart_irq_enable(void)
{
    if (g_dump_mdmext_uart_ctrl.uart_port.irq_num) {
        enable_irq(g_dump_mdmext_uart_ctrl.uart_port.irq_num);
    }
    return BSP_OK;
}
static inline void dump_mdmext_clear_cnt(void)
{
    g_uart_err_cnt = 0;
}
static void dump_mdmext_uart_try_close(void)
{
    void *base_addr = g_dump_mdmext_uart_ctrl.uart_port.base_addr;
    if (base_addr == NULL || dump_mdmext_uart_check_work_mode(UART_SERVICE_DUMP == true)) {
        return;
    }
    if (g_uart_err_cnt < DUMP_UART_ERR_MAX) {
        g_uart_err_cnt++;
        return;
    }
    disable_irq_nosync(g_dump_mdmext_uart_ctrl.uart_port.irq_num);
    writel(0x7FF & ~(UART_ARMIP_REV_VALID | UART_ARMIP_REV_TIMEOUT),
           base_addr + UART_REGOFFSET_ICR);
    writel(UART_DISABLE, base_addr + UART_REGOFFSET_CR);
    enable_irq(g_dump_mdmext_uart_ctrl.uart_port.irq_num);
    dump_mdmext_clear_cnt();
    bsp_err("close uart");
}
int dump_mdmext_uart_get_recv_data(u8 **data, u32 *len)
{
    u32 read;
    u32 write;
    u32 total_num;
    struct uart_recv_stru *circ_buf = &g_dump_mdmext_uart_ctrl.uart_port.circ_buf;

    if (data == NULL || len == NULL) {
        dump_error("error param\n");
        return BSP_ERROR;
    }
    write = circ_buf->write;
    read = circ_buf->read;
    total_num = circ_buf->total_num;

    if (total_num) {
        if (write > read) {
            *len = write - read;
            *data = circ_buf->data + read;
            circ_buf->read = write;
            return BSP_OK;
        }
    }
    dump_ok("no data in buf\n");
    *len = 0;
    return BSP_ERROR;
}

int dump_mdmext_uart_clear_recv_buf(void)
{
    struct uart_recv_stru *circ_buf = &g_dump_mdmext_uart_ctrl.uart_port.circ_buf;
    circ_buf->read = 0;
    circ_buf->write = 0;
    circ_buf->total_num = 0;
    if (memset_s(circ_buf->data, sizeof(circ_buf->data), 0, sizeof(circ_buf->data))) {
        dump_debug("err\n");
    }
    dump_mdmext_clear_cnt();
    dump_error("clear all uart buf\n");
    return BSP_OK;
}
int dump_mdmext_uart_register_gpio_irq_handler(uart_gpio_irq gpio_handler)
{
    if (gpio_handler == NULL) {
        dump_error("handler is null\n");
        return BSP_ERROR;
    }
    g_dump_mdmext_uart_ctrl.gpio_irq_handler = gpio_handler;
    return BSP_OK;
}

static irqreturn_t dump_mdmext_uart_modem_gpio_handler(int irq, void *dev)
{
    if (g_dump_mdmext_uart_ctrl.gpio_irq_handler) {
        return g_dump_mdmext_uart_ctrl.gpio_irq_handler();
    } else {
        dump_error("no handler\n");
    }
    return IRQ_HANDLED;
}

int dump_mdmext_uart_ip_reset(void)
{
    u32 value;
    u32 newval;
    void *addr = NULL;
    if (!g_dump_mdmext_uart_ctrl.init_flag) {
        return BSP_ERROR;
    }
    addr = ioremap((phys_addr_t)(uintptr_t)g_dump_mdmext_uart_ctrl.uart_port.rst_ip_addr, 0x1000);
    if (addr != NULL) {
        value = readl(((void *)((uintptr_t)addr + g_dump_mdmext_uart_ctrl.uart_port.rst_ip_reg[0])));
        newval = DUMP_MDMEXT_UART_SETBITS(value, g_dump_mdmext_uart_ctrl.uart_port.rst_ip_reg[2],
                                          g_dump_mdmext_uart_ctrl.uart_port.rst_ip_reg[2], 1);
        writel(newval, ((void *)((uintptr_t)addr + g_dump_mdmext_uart_ctrl.uart_port.rst_ip_reg[0])));

        value = readl(((void *)((uintptr_t)addr + g_dump_mdmext_uart_ctrl.uart_port.rst_ip_reg[1])));
        newval = DUMP_MDMEXT_UART_SETBITS(value, g_dump_mdmext_uart_ctrl.uart_port.rst_ip_reg[2],
                                          g_dump_mdmext_uart_ctrl.uart_port.rst_ip_reg[2], 1);
        writel(newval, ((void *)((uintptr_t)addr + g_dump_mdmext_uart_ctrl.uart_port.rst_ip_reg[1])));
        iounmap(addr);
        dump_ok("rst ok\n");
    }
    return BSP_OK;
}

s32 dump_mdmext_uart_set_clk_rate(u32 clock_rt)
{
    s32 ret;
    struct clk *clock_get = NULL;
    unsigned int rate = 0;

    clock_get = clk_get(NULL, "clk_uart0");
    if (IS_ERR(clock_get)) {
        dump_ok("get clk_uart0 failed!\n");
        return BSP_ERROR;
    }

    rate = clk_get_rate(clock_get);
    dump_ok("currenr uart clk rate %d\n", rate);
    clk_disable_unprepare(clock_get);
    ret = clk_set_rate(clock_get, clock_rt);
    clk_prepare_enable(clock_get);
    rate = clk_get_rate(clock_get);
    dump_ok("adjust clk rate %d\n", rate);

    return ret;
}

int dump_mdmext_uart_config(struct uart_port_cfg *uart_port,u32 clk)
{
    unsigned long lock_flag = 0;
    u32 ul_divisor;
    unsigned int fbrd = 0;

    if (unlikely(NULL == uart_port || uart_port->base_addr == NULL)) {
        dump_error("uart_port is null\n");
        return BSP_ERROR;
    }

    spin_lock_irqsave(&g_dump_mdmext_uart_ctrl.config_lock, lock_flag);
    writel(UART_DISABLE, uart_port->base_addr + UART_REGOFFSET_CR);
    writel(UART_IFLS_RX_RST_SEL, uart_port->base_addr + UART_REGOFFSET_IFLS);
    writel(UART_IRQ_CLR, uart_port->base_addr + UART_REGOFFSET_ICR);
    ul_divisor = clk / (u32)(16 * uart_port->baudrate);
    writel(ul_divisor, uart_port->base_addr + UART_REGOFFSET_IBRD);
    dump_ok("ul_divisor=%x\n", ul_divisor);

    /*
     *fbrd:(clk % (16 * baud)) / (16 * baud) * 64 + 0.5
     */
    fbrd = clk % (16 * uart_port->baudrate);
    fbrd *= (1UL << 6);
    fbrd *= 2;
    fbrd += 16 * uart_port->baudrate;
    fbrd /= (u32)(2 * 16 * uart_port->baudrate);
    writel(fbrd, uart_port->base_addr + UART_REGOFFSET_FBRD);
    dump_ok("fbrd=%x\n", fbrd);

    writel((UART_LCR_PEN_NONE | UART_LCR_STOP_1BITS | UART_ARM_LCR_DLS_8BITS | UART_LCR_FIFO_ENABLE),
           uart_port->base_addr + UART_REGOFFSET_LCR_H);
    writel(UART_RX_IRQ_ENABLE | UART_TIMEOUT_IRQ_ENABLE, uart_port->base_addr + UART_REGOFFSET_IMSC);
    writel(UART_CR_TXE | UART_CR_RXE | UART_CR_RTS | UART_CR_RTSEN | UART_CR_CTSEN | UART_CR_UARTEN,
           uart_port->base_addr + UART_REGOFFSET_CR);

    spin_unlock_irqrestore(&g_dump_mdmext_uart_ctrl.config_lock, lock_flag);
    return BSP_OK;
}
int dump_mdmext_uart_channel_init(struct uart_port_cfg *uart_port)
{
    s32 clock_rate = 0;
    u32 clk = 0;
    s32 ret;

    if (unlikely(NULL == uart_port || uart_port->base_addr == NULL)) {
        dump_error("uart_port is null\n");
        return BSP_ERROR;
    }
    clk = uart_port->clk;
    /* 将uart时钟设置到期望的频率上 */
    clock_rate = dump_mdmext_uart_set_clk_rate(clk);
    if (unlikely(clock_rate)) {
        dump_error("set clk rate err\n");
        return BSP_ERROR;
    }

    /* 复位uart的ip */
    ret = dump_mdmext_uart_ip_reset();
    if (ret) {
        return BSP_ERROR;
    }

    return dump_mdmext_uart_config(uart_port,clk);
}

int dump_mdmext_uart_send_bytes(void *data, u32 size)
{
    u8 *data_temp = NULL;
    u32 regval = 0;
    unsigned long flags;
    struct uart_port_cfg *uart_port = &g_dump_mdmext_uart_ctrl.uart_port;

    if (unlikely(!g_dump_mdmext_uart_ctrl.init_flag)) {
        dump_error("has not init\n");
        return BSP_ERROR;
    }

    if (unlikely(data == NULL || size == 0)) {
        dump_error("buf is null\n");
        return BSP_ERROR;
    }

    data_temp = data;
    spin_lock_irqsave(&g_dump_mdmext_uart_ctrl.send_mutex, flags);
    while (size) {
        regval = readl(uart_port->base_addr + UART_REGOFFSET_FR);
        if (UART_FR_CTS == (regval & (UART_FR_TX_FIFO_FULL | UART_FR_CTS))) {
            writel(*data_temp, uart_port->base_addr + UART_REGOFFSET_THR);
            data_temp++;
            size--;
        }
    }
    spin_unlock_irqrestore(&g_dump_mdmext_uart_ctrl.send_mutex, flags);

    return BSP_OK;
}

static int dump_mdmext_uart_recv_char(struct uart_port_cfg *uap)
{
    unsigned char ch = 0;
    unsigned int status = 0;
    unsigned int tail = 0;
    unsigned int max_count = UART_RECV_BUF_MAX_SIZE;

    while (0 != max_count--) {
        status = readl(uap->base_addr + UART_REGOFFSET_FR);
        if (status & UART_FR_RX_FIFO_EMP) {
            break;
        }

        status = readl(uap->base_addr + UART_REGOFFSET_RBR);
        if (status & UART_DR_ERROR) {
            dump_mdmext_uart_try_close();
            return BSP_ERROR;
        }
        ch = (u8)(status & 0xFF);
        tail = uap->circ_buf.write;
        uap->circ_buf.data[tail] = ch;
        uap->circ_buf.total_num++;
        tail = ((tail + 1) == UART_RECV_BUF_MAX_SIZE) ? 0 : (tail + 1);
        uap->circ_buf.write = tail;
        if (uap->circ_buf.write == uap->circ_buf.read) {
            return BSP_ERROR;
        }
    }

    if (max_count == 0) {
        return BSP_ERROR;
    }
    return BSP_OK;
}

int dump_mdmext_uart_check_vaild_len(u32 exp_len)
{
    volatile u32 write = 0;
    volatile u32 this_size = 0;
    struct uart_recv_stru *circ_buf = &g_dump_mdmext_uart_ctrl.uart_port.circ_buf;
    if (exp_len == 0) {
        return BSP_OK;
    }
    if (circ_buf->total_num == 0) {
        return BSP_ERROR;
    }
    if (circ_buf->write == circ_buf->read) {
        return BSP_ERROR;
    }
    write = circ_buf->write;

    if (circ_buf->read < write) {
        this_size = write - circ_buf->read;
        if (this_size >= exp_len) {
            return BSP_OK;
        }
    } else {
        this_size = UART_RECV_BUF_MAX_SIZE - circ_buf->read;
        if (this_size + write > exp_len) {
            return BSP_OK;
        }
    }
    return BSP_ERROR;
}

int dump_mdmext_uart_copy_data(char *data, u32 length)
{
    s32 ret;
    volatile u32 write = 0;
    volatile u32 this_size = 0;
    struct uart_recv_stru *circ_buf = &g_dump_mdmext_uart_ctrl.uart_port.circ_buf;

    if (unlikely(data == NULL || length == 0)) {
        return BSP_ERROR;
    }
    write = circ_buf->write;
    if (circ_buf->read < write) {
        this_size = write - circ_buf->read;
        if (this_size >= length) {
            ret = memcpy_s(data, length, circ_buf->data + circ_buf->read, length);
            if (ret) {
                dump_error("copy data err ret%x\n", ret);
                return BSP_ERROR;
            }

            circ_buf->read += length;
            circ_buf->read %= UART_RECV_BUF_MAX_SIZE;
            return BSP_OK;
        }
    } else {
        this_size = UART_RECV_BUF_MAX_SIZE - circ_buf->read;
        if (this_size + write > length) {
            /* read指针剩余的数据满足要求 */
            if (this_size > length) {
                if (ret = memcpy_s(data, length, (circ_buf->data + circ_buf->read), length)) {
                    dump_error("copy data err ret%x\n", ret);
                    return BSP_ERROR;
                }
            } else { /* read指针到结束不满足数据要求，需要循环拷贝 */
                if (ret = memcpy_s(data, length, (circ_buf->data + circ_buf->read), this_size)) {
                    dump_error("copy data err ret%x\n", ret);
                    return BSP_ERROR;
                }
                if (ret = memcpy_s(data + this_size, length - this_size, circ_buf->data, length - this_size)) {
                    dump_error("copy data err ret%x\n", ret);
                    return BSP_ERROR;
                }
            }
            circ_buf->read += length;
            circ_buf->read %= UART_RECV_BUF_MAX_SIZE;
            return BSP_OK;
        }
    }
    return BSP_ERROR;
}

int dump_mdmext_uart_read_bytes_sync(char *data, u32 length)
{
    u32 i = 0;
    volatile u32 write = 0;
    volatile u32 this_size = 0;
    struct uart_recv_stru *circ_buf = NULL;
    unsigned long flags;
    s32 ret = BSP_ERROR;
    struct uart_port_cfg *uart_port = &g_dump_mdmext_uart_ctrl.uart_port;
    circ_buf = &g_dump_mdmext_uart_ctrl.uart_port.circ_buf;
    if (unlikely(data == NULL || length == 0)) {
        dump_error("error param\n");
        return BSP_ERROR;
    }
    spin_lock_irqsave(&uart_port->circ_buf.recv_lock, flags);

    if (BSP_OK == dump_mdmext_uart_check_vaild_len(length)) {
        ret = dump_mdmext_uart_copy_data(data, length);
        spin_unlock_irqrestore(&uart_port->circ_buf.recv_lock, flags);
    } else {
        spin_unlock_irqrestore(&uart_port->circ_buf.recv_lock, flags);
        for (i = 0; i < 1000; i++) {
            msleep(10);
            spin_lock_irqsave(&uart_port->circ_buf.recv_lock, flags);
            if (BSP_OK == dump_mdmext_uart_check_vaild_len(length)) {
                ret = dump_mdmext_uart_copy_data(data, length);
                if (ret == BSP_OK) {
                    spin_unlock_irqrestore(&uart_port->circ_buf.recv_lock, flags);
                    break;
                }
            }
            spin_unlock_irqrestore(&uart_port->circ_buf.recv_lock, flags);
        }
    }
    return ret;
}

static irqreturn_t dump_mdmext_uart_irq_handler(int irq, void *arg)
{
    u32 status = 0;
    unsigned long flags;
    struct uart_port_cfg *uart_port = &g_dump_mdmext_uart_ctrl.uart_port;
    if (uart_port->base_addr == NULL) {
        return IRQ_NONE;
    }
    status = readl(uart_port->base_addr + UART_REGOFFSET_MIS);
    spin_lock_irqsave(&uart_port->circ_buf.recv_lock, flags);
    if (status) {
        do {
            writel(status & ~(UART_ARMIP_REV_VALID | UART_ARMIP_REV_TIMEOUT),
                   uart_port->base_addr + UART_REGOFFSET_ICR);
            if (status & (UART_ARMIP_REV_VALID | UART_ARMIP_REV_TIMEOUT)) {
                (void)dump_mdmext_uart_recv_char(uart_port);
                break;
            }

            status = readl(uart_port->base_addr + UART_REGOFFSET_MIS);
        } while (status != 0);
    }

    spin_unlock_irqrestore(&uart_port->circ_buf.recv_lock, flags);
    return IRQ_HANDLED;
}

int dump_mdmext_uart_gpio_init(void)
{
    int ret = BSP_OK;

    struct device_node *node = NULL;

    node = of_find_compatible_node(NULL, NULL, "hisilicon,pb_uart");
    if (node == NULL) {
        dump_error("get cpcp node fail\n");
        return BSP_ERROR;
    }

    ret = of_property_read_u32(node, "wakeup_gpio", &g_dump_mdmext_uart_ctrl.wakeup_gpio);
    if (ret) {
        dump_error("of_property_read_u32, ret %d. \n", ret);
        return BSP_ERROR;
    }

    dump_error("modem2ap :0x%x\n", g_dump_mdmext_uart_ctrl.wakeup_gpio);

    ret = gpio_request(g_dump_mdmext_uart_ctrl.wakeup_gpio, "uart-notifyap");
    if (ret) {
        dump_error("gpio request failed, ret %d. \n", ret);
        return BSP_ERROR;
    }

    ret = gpio_direction_input(g_dump_mdmext_uart_ctrl.wakeup_gpio);
    if (ret) {
        dump_error("gpio_direction_input failed, ret %d. \n", ret);
        gpio_free(g_dump_mdmext_uart_ctrl.wakeup_gpio);
        return BSP_ERROR;
    }

    ret = request_threaded_irq(gpio_to_irq(g_dump_mdmext_uart_ctrl.wakeup_gpio), dump_mdmext_uart_modem_gpio_handler,
                               NULL, IRQF_TRIGGER_RISING, "dump_uart_gpio2ap", NULL);
    if (ret) {
        dump_error("request interrupt failed, ret %d. \n", ret);
        gpio_free(g_dump_mdmext_uart_ctrl.wakeup_gpio);
        return BSP_ERROR;
    }
    return BSP_OK;
}

int dump_mdmext_uart_enable(void)
{
    s32 ret;
    ret = dump_mdmext_uart_channel_init(&g_dump_mdmext_uart_ctrl.uart_port);
    if (ret) {
        dump_error("enable uart error\n");
        return BSP_ERROR;
    }

    return BSP_OK;
}
__init int dump_mdmext_uart_port_init(void)
{
    u32 ret = BSP_OK;
    struct device_node *node = NULL;
    u32 uart_base_addr = 0;

    spin_lock_init(&g_dump_mdmext_uart_ctrl.uart_port.circ_buf.recv_lock);
    spin_lock_init(&g_dump_mdmext_uart_ctrl.config_lock);
    spin_lock_init(&g_dump_mdmext_uart_ctrl.send_mutex);
    sema_init(&g_dump_mdmext_uart_ctrl.recv_task_sem, 0);

    node = of_find_compatible_node(NULL, NULL, "hisilicon,pb_uart");
    if (node == NULL) {
        dump_error("get cpcp node fail\n");
        return BSP_ERROR;
    }

    ret = of_property_read_u32(node, "uart_base_addr", &uart_base_addr);
    ret |= (u32)of_property_read_u32(node, "clock", &g_dump_mdmext_uart_ctrl.uart_port.clk);
    ret |= (u32)of_property_read_u32(node, "band", &g_dump_mdmext_uart_ctrl.uart_port.baudrate);
    ret |= (u32)of_property_read_u32(node, "rst_ip_addr", &g_dump_mdmext_uart_ctrl.uart_port.rst_ip_addr);
    ret |= (u32)of_property_read_u32_array(node, "rst_ip_reg", g_dump_mdmext_uart_ctrl.uart_port.rst_ip_reg,
                                      ARRAY_SIZE(g_dump_mdmext_uart_ctrl.uart_port.rst_ip_reg));
    if (ret) {
        dump_error("read dts error");
        return BSP_ERROR;
    }

    if (uart_base_addr != 0) {
        g_dump_mdmext_uart_ctrl.uart_port.base_addr = ioremap(uart_base_addr, 0x1000);
        if (g_dump_mdmext_uart_ctrl.uart_port.base_addr == NULL) {
            dump_error("get base addr fail\n");
            return BSP_ERROR;
        }
    }
    g_dump_mdmext_uart_ctrl.uart_port.irq_num = (u32)irq_of_parse_and_map(node, 0);
    if (g_dump_mdmext_uart_ctrl.uart_port.irq_num == 0) {
        dump_error("get irq fail\n");
        return BSP_ERROR;
    }
    dump_error("irq_num=0x%x", g_dump_mdmext_uart_ctrl.uart_port.irq_num);
    ret = (u32)request_irq(g_dump_mdmext_uart_ctrl.uart_port.irq_num, (irq_handler_t)dump_mdmext_uart_irq_handler, 0,
                      "modem_uart_channel", NULL);
    if (ret) {
        dump_error("request irq err\n");
    } else {
        dump_mdmext_uart_irq_disable();
    }
    return (int)ret;
}
#ifdef CONFIG_PM
static int dump_mdmext_suspend(struct device *dev)
{
    unsigned long flags;
    struct uart_port_cfg *uart_port = &g_dump_mdmext_uart_ctrl.uart_port;
    bsp_err("sup+\n");
    if (uart_port->base_addr == NULL) {
        bsp_err("sup out\n");
        return BSP_OK;
    }
    spin_lock_irqsave(&uart_port->circ_buf.recv_lock, flags);
    writel(UART_DISABLE, uart_port->base_addr + UART_REGOFFSET_CR);
    writel(UART_IRQ_CLR, uart_port->base_addr + UART_REGOFFSET_ICR);
    writel(UART_DISABLE, uart_port->base_addr + UART_REGOFFSET_IMSC);
    spin_unlock_irqrestore(&uart_port->circ_buf.recv_lock, flags);
    bsp_err("sup-\n");
    return BSP_OK;
}
static int dump_mdmext_resume(struct device *dev)
{
    struct uart_port_cfg *uart_port = &g_dump_mdmext_uart_ctrl.uart_port;
    bsp_info("resu+\n");
    if (uart_port->base_addr == NULL) {
        bsp_err("resu out\n");
        return BSP_OK;
    }
    writel(UART_RX_IRQ_ENABLE | UART_TIMEOUT_IRQ_ENABLE, uart_port->base_addr + UART_REGOFFSET_IMSC);
    writel(UART_CR_TXE | UART_CR_RXE | UART_CR_RTS | UART_CR_RTSEN | UART_CR_CTSEN | UART_CR_UARTEN,
       uart_port->base_addr + UART_REGOFFSET_CR);
    bsp_err("resu-\n");
    return BSP_OK;
}
static const struct dev_pm_ops dump_pltfm_pm_ops = {
    .suspend = dump_mdmext_suspend,
    .resume = dump_mdmext_resume,
};

#define DUMP_RC_PM_OPS (&dump_pltfm_pm_ops)
#else
#define DUMP_RC_PM_OPS NULL
#endif

static const struct of_device_id dump_uart_match[] = {
    { .compatible = "hisilicon,pb_uart" },
    {},
};

static struct platform_driver dump_uart_driver = {
    .driver	= {
        .name = "dump_uart",
        .of_match_table = dump_uart_match,
        .pm = DUMP_RC_PM_OPS,
    },
};
__init int dump_mdmext_uart_driver_init(void)
{
    s32 ret;

    ret = dump_mdmext_uart_port_init();
    if (ret != BSP_OK) {
        dump_error("dump_mdmext_uart_port_init\n");
        return BSP_ERROR;
    }

    g_dump_mdmext_uart_ctrl.init_flag = 1;

    ret = dump_mdmext_uart_enable();
    if (ret != BSP_OK) {
        dump_error("dump_mdmext_uart_enable\n");
        return BSP_ERROR;
    }

    ret = dump_mdmext_uart_gpio_init();
    if (ret != BSP_OK) {
        dump_error("dump_mdmext_uart_port_init\n");
        return BSP_ERROR;
    }
    ret = platform_driver_register(&dump_uart_driver);
    if (ret) {
        dump_error("dump_uart_driver err\n");
        return BSP_ERROR;
    }
    dump_ok("dump_mdmext_uart_driver_init ok\n");
    return BSP_OK;
}
