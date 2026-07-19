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

/*lint --e{762,760}*/
#ifndef __DUMP_MDMEXT_UART_H_
#define __DUMP_MDMEXT_UART_H_
#ifdef __cplusplus
extern "C" {
#endif

#include "bsp_softtimer.h"
#include "bsp_nvim.h"
#include "bsp_icc.h"
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/pm_wakeup.h>
#include "osl_spinlock.h"

/* -----------------------OFFSET OF REGISTER------------------------ */
#define UART_REGOFFSET_RBR 0x00  /* 接收数据寄存器 */
#define UART_REGOFFSET_THR 0x00  /* 发送数据寄存器 */
#define UART_REGOFFSET_FR 0x18   /* 标签寄存器 */
#define UART_REGOFFSET_IBRD 0x24 /* 波特率寄存器 */
#define UART_REGOFFSET_FBRD 0x28
#define UART_REGOFFSET_CR 0x30    /* 控制寄存器 */
#define UART_REGOFFSET_IFLS 0x34  /* 中断fifo level选择寄存器 */
#define UART_REGOFFSET_ICR 0x44   /* 中断清除寄存器 */
#define UART_REGOFFSET_LCR_H 0x2C /* 线控寄存器 */
#define UART_REGOFFSET_IMSC 0x38  /* 中断屏蔽设置/清除选择寄存器 */
#define UART_REGOFFSET_MIS 0x40   /* 屏蔽后的中断状态寄存器 */

#define UART_DR_OE (1 << 11)
#define UART_DR_BE (1 << 10)
#define UART_DR_PE (1 << 9)
#define UART_DR_FE (1 << 8)
#define UART_DR_ERROR (UART_DR_OE | UART_DR_BE | UART_DR_PE | UART_DR_FE)

/* -------------------IFLS BITS FIELD----------------------------- */

#define UART_IFLS_RX_DEF_ONETWO 0x10 /* 接收发送水线为FIFO-1/2 */
#define UART_IFLS_RX_DEF_3_4 0x20    /* 接收发送水线为FIFO-1/2 */
#define UART_IFLS_RX_DEF_7_8 0x22    /* 接收发送水线为FIFO-1/2 */
#define UART_IFLS_RX_DEF_RST 0x160
#define UART_IFLS_RX_RST_SEL 0x164

#define UART_ARM_LCR_DLS_8BITS 0x60 /* 数据长度选择,8bits */
/* -------------------IER BITS FIELD----------------------------- */
#define UART_DISABLE 0x00    /* uart禁能 */
#define UART_ENABLE 0x01     /* uart使能 */
#define UART_TX_ENABLE 0x100 /* 发送使能 */
#define UART_RX_ENABLE 0x200 /* 接收使能 */
#define UART_RTSEN 0x4000    /* 接收使能 */
#define UART_FR_CTS 0x001

#define UART_CR_CTSEN 0x8000   /* CTS hardware flow control */
#define UART_CR_RTSEN 0x4000   /* RTS hardware flow control */
#define UART_CR_OUT2 0x2000    /* OUT2 */
#define UART_CR_OUT1 0x1000    /* OUT1 */
#define UART_CR_RTS 0x0800     /* RTS */
#define UART_CR_DTR 0x0400     /* DTR */
#define UART_CR_RXE 0x0200     /* receive enable */
#define UART_CR_TXE 0x0100     /* transmit enable */
#define UART_CR_LBE 0x0080     /* loopback enable */
#define UART_CR_IIRLP 0x0004   /* SIR low power mode */
#define UART_CR_SIREN 0x0002   /* SIR enable */
#define UART_CR_UARTEN 0x0001  /* UART enable */
#define UART_CR_UARTDIS 0x0000 /* uart disable */

#define UART_IRQ_CLR 0xFF /* 清除所有中断 */

#define UART_LCR_ODD 0x02        /* 奇校验使能 */
#define UART_LCR_PEN_NONE 0x00   /* set no parity */
#define UART_LCR_STOP_1BITS 0x00 /* 停止位个数,1bit */

#define UART_LCR_DEFAULTVALUE 0x00 /* LCR默认值 */
#define UART_LCR_FIFO_ENABLE 0x10  /* Enable both FIFOs */
#define UART_LCR_FIFO_DISABLE 0x00 /* Disable both FIFOs */
/* -------------------FR BITS FIELD----------------------------- */
#define UART_FR_UART_BUSY 0x08    /* UART忙标志   */
#define UART_FR_RX_FIFO_EMP 0x10  /* 接收FIFIO为空 */
#define UART_FR_TX_FIFO_FULL 0x20 /* 发送FIFO为满标志   */
#define UART_FR_RX_FIFO_FULL 0x40 /* 接收FIFO满标志   */
#define UART_FR_TX_FIFO_EMP 0x80  /* 发送FIFO空标志   */

/* -------------------IMSC BITS FIELD----------------------------- */
#define UART_RX_IRQ_ENABLE 0x10      /* 接收中断使能 */
#define UART_TX_IRQ_ENABLE 0x20      /* 发送中断使能 */
#define UART_TIMEOUT_IRQ_ENABLE 0x40 /* 接收超时中断使能 */
#define UART_ALL_IRQ_DISABLE 0x00

#define UART_RX_IRQ_CLEAR 0x10      /* 接收中断 */
#define UART_TIMEOUT_IRQ_CLEAR 0x40 /* 接收超时中断 */

/* -------------------IIR BITS FIELD----------------------------- */
#define UART_IIR_THR_INTERRUPT 0x20 /* 发送中断 */
#define UART_ARMIP_REV_VALID 0x10   /* 接收线数据有效 */
#define UART_ARMIP_REV_TIMEOUT 0x40 /* 接收超时    */
#define UART_IRQ_MARK 0xf0          /* 中断掩码 */

#define DUMP_UART_ERR_MAX 100
/*****************************************************************************
  2 宏定义
*****************************************************************************/
#define UART_RECV_BUF_SIZE (128)
#define UART_RECV_BUF_MAX_SIZE (1024 * 1024)
#define GPIO_HIGH 1
#define GPIO_LOW 0

#define DUMP_MDMEXT_UART_SETBITS(regval, pos, bits, val) \
    (regval = (regval & (~((((u32)1 << (bits)) - 1) << (pos)))) | ((u32)((val) & (((u32)1 << (bits)) - 1)) << (pos)))

/*****************************************************************************
  3 枚举定义
*****************************************************************************/

typedef int (*uart_transfer)(void *data, unsigned int length);
typedef irqreturn_t (*uart_gpio_irq)(void);

struct uart_recv_stru {
    volatile unsigned int read;
    volatile unsigned int write;
    volatile unsigned int total_num;
    volatile unsigned int max_size;
    spinlock_t recv_lock;
    unsigned char data[UART_RECV_BUF_MAX_SIZE];
};

struct uart_port_cfg {
    void *base_addr;
    void *rst_ip_addr;
    u32 rst_ip_reg[3];
    unsigned int clk;
    unsigned int irq_num;
    unsigned int baudrate;
    uart_transfer recv_hook;
    struct uart_recv_stru circ_buf;
};

struct dump_mdmext_uart_ctrl_s {
    struct uart_port_cfg uart_port;
    struct semaphore recv_task_sem;
    spinlock_t send_mutex;
    unsigned int wakeup_gpio;
    spinlock_t config_lock;
    u32 init_flag;
    uart_gpio_irq gpio_irq_handler;
};
#if (defined(CONFIG_EXTRA_OM_UART) && defined(CONFIG_MODEM_MINI_DUMP))
int dump_mdmext_uart_send_bytes(void *data, u32 size);
int dump_mdmext_uart_register_gpio_irq_handler(uart_gpio_irq gpio_handler);
int dump_mdmext_uart_handler_register(uart_transfer recv_data);
int dump_mdmext_uart_resume(void);
int dump_mdmext_uart_enable(void);
int dump_mdmext_uart_driver_init(void);
int dump_mdmext_uart_read_bytes_sync(char *data,u32 length);
int dump_mdmext_uart_clear_recv_buf(void);
int dump_mdmext_uart_irq_disable(void);
int dump_mdmext_uart_get_recv_data(u8 **data, u32 *len);
#else
static inline int dump_mdmext_uart_clear_recv_buf(void){return BSP_OK;}
#endif

#ifdef __cplusplus
}
#endif
#endif
