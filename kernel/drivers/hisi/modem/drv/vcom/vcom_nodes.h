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

#ifndef __VCOM_NODES_H__
#define __VCOM_NODES_H__
#include <product_config.h>
#include <mdrv_vcom.h>

#define VCOM_MEXMSGLEN   (16384)
#define VCOM_SYNCCOM     0
#define VCOM_ASYNCOM     1
#define VCOM_THROUGH     2
#define VCOM_BINDPID     3
#define VCOM_HOTPLUG     4

#define VCOM_TYPE_PROC      0xa
#define VCOM_TYPE_VIRTUAL   0x5
#define VCOM_TYPE_AGENT     0x7

#define VCOM_STREAM  0xab
#define VCOM_MSGPKT  0x55
#define VCOM_DEBUG_CLOSE    0xcb
#ifdef CONFIG_DEBUG_PORT
#define VCOM_DEBUG_PORT    0
#else
#define VCOM_DEBUG_PORT    VCOM_DEBUG_CLOSE
#endif
struct com_name_id_map_s {
    char* name;
    enum com_id_e id;
    unsigned int type;
    unsigned int flag;
    unsigned int format;
    unsigned int bufsize;
    unsigned int closed;
};

struct bastet_modem_rab_id {
    uint16_t modem_id;
    uint16_t rab_id;
};

static const struct com_name_id_map_s com_name_id_map[] = {
    {"appvcom", COM_ID_APPVCOM_0,     VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom1", COM_ID_APPVCOM_1,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom2", COM_ID_APPVCOM_2,            VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom3", COM_ID_APPVCOM_3,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 8192, 0},
    {"appvcom4", COM_ID_APPVCOM_4,            VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom5", COM_ID_APPVCOM_5,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom6", COM_ID_APPVCOM_6,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom7", COM_ID_APPVCOM_7,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 8192, 0},
    {"appvcom8", COM_ID_APPVCOM_8,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom9", COM_ID_APPVCOM_9,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 20480, 0},
    {"appvcom10", COM_ID_APPVCOM_10,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom11", COM_ID_APPVCOM_11,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom12", COM_ID_APPVCOM_12,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom13", COM_ID_APPVCOM_13,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom14", COM_ID_APPVCOM_14,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom15", COM_ID_APPVCOM_15,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom16", COM_ID_APPVCOM_16,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom17", COM_ID_APPVCOM_17,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom18", COM_ID_APPVCOM_18,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom19", COM_ID_APPVCOM_19,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom20", COM_ID_APPVCOM_20,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom21", COM_ID_APPVCOM_21,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom22", COM_ID_APPVCOM_22,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom23", COM_ID_APPVCOM_23,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 8192, 0},
    {"appvcom24", COM_ID_APPVCOM_24,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom25", COM_ID_APPVCOM_25,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom26", COM_ID_APPVCOM_26,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom27", COM_ID_APPVCOM_27,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom28", COM_ID_APPVCOM_28,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom29", COM_ID_APPVCOM_29,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom30", COM_ID_APPVCOM_30,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom31", COM_ID_APPVCOM_31,            VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom32", COM_ID_APPVCOM_32,            VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom33", COM_ID_APPVCOM_33,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom34", COM_ID_APPVCOM_34,            VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcom35", COM_ID_APPVCOM_35,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom36", COM_ID_APPVCOM_36,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom37", COM_ID_APPVCOM_37,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom38", COM_ID_APPVCOM_38,            VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom39", COM_ID_APPVCOM_39,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom40", COM_ID_APPVCOM_40,            VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom41", COM_ID_APPVCOM_41,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom42", COM_ID_APPVCOM_42,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom43", COM_ID_APPVCOM_43,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom44", COM_ID_APPVCOM_44,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom45", COM_ID_APPVCOM_45,        VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom46", COM_ID_APPVCOM_46,        VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom47", COM_ID_APPVCOM_47,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom48", COM_ID_APPVCOM_48,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom49", COM_ID_APPVCOM_49,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom50", COM_ID_APPVCOM_50,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom51", COM_ID_APPVCOM_51,        VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom52", COM_ID_APPVCOM_52,        VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcomERRLOG", COM_ID_APPVCOM_53, VCOM_TYPE_VIRTUAL, VCOM_SYNCCOM, VCOM_STREAM, 131072, 0},
    {"appvcomTLLOG", COM_ID_APPVCOM_54, VCOM_TYPE_VIRTUAL, VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"appvcomLOG", COM_ID_APPVCOM_55, VCOM_TYPE_VIRTUAL, VCOM_SYNCCOM, VCOM_STREAM, 2097152, 0},
    {"appvcomLOG1", COM_ID_APPVCOM_56, VCOM_TYPE_VIRTUAL, VCOM_SYNCCOM, VCOM_STREAM, 2097152, 0},
    {"appvcom57", COM_ID_APPVCOM_57,          VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom58", COM_ID_APPVCOM_58,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom59", COM_ID_APPVCOM_59,        VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom60", COM_ID_APPVCOM_60,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom61", COM_ID_APPVCOM_61,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom62", COM_ID_APPVCOM_62,           VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"appvcom63", COM_ID_APPVCOM_63,         VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_STREAM, 4096, VCOM_DEBUG_PORT},
    {"nmctrlvcom", COM_ID_NMCTRLVCOM, VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_MSGPKT, 4096, 0},
    {"bastet_modem", COM_ID_BASTET,   VCOM_TYPE_VIRTUAL,  VCOM_SYNCCOM, VCOM_MSGPKT, 4096, 0},
    {"bastet_modem_io", COM_ID_BASTET_IO,   0,  VCOM_ASYNCOM, VCOM_MSGPKT, 4096, 0},
    {"simhotplug0",   COM_ID_SIMHOTPLUG_1,     VCOM_TYPE_VIRTUAL,  VCOM_HOTPLUG, VCOM_STREAM, 4096, 0},
    {"modemstatus", COM_ID_MODEMSTATUS, VCOM_TYPE_PROC,   VCOM_ASYNCOM, VCOM_STREAM, 4096, 0},
    {"modemstatus", COM_ID_MODEMSTATUS_W, 0,   VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"getslice", COM_ID_GETSLICE,    VCOM_TYPE_PROC,     VCOM_ASYNCOM, VCOM_STREAM, 4096, 0},
    {"getslice", COM_ID_GETSLICE_W,    0,     VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"portcfg",  COM_ID_PORTCFG_R,   VCOM_TYPE_PROC,     VCOM_ASYNCOM, VCOM_STREAM, 4096, 0},
    {"portcfg",  COM_ID_PORTCFG_W,   0,                  VCOM_SYNCCOM, VCOM_STREAM, 4096, 0},
    {"act",  COM_ID_ACT,             VCOM_TYPE_VIRTUAL,  VCOM_THROUGH, VCOM_MSGPKT, 4096, 0},
    {"bind_pid",  BIND_PID,          VCOM_TYPE_PROC,     VCOM_BINDPID, VCOM_STREAM, 4096, 0},
    {"rnic", COM_ID_RNIC, 0, VCOM_SYNCCOM, VCOM_STREAM, 0, 0}
};

#endif
