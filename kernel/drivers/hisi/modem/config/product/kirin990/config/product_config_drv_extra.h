/* MD5: d2b20727b9e40efa69c7c2e4c59e4463*/
/*
 * copyright (C) Huawei Technologies Co., Ltd. 2012-2015. All rights reserved.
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

#if !defined(__PRODUCT_CONFIG_DRV_EXTRA_H__)
#define __PRODUCT_CONFIG_DRV_EXTRA_H__

#ifndef MODULE_EXTRA_MODEM
#define MODULE_EXTRA_MODEM 
#endif 

#ifndef ENABLE_BUILD_VARS
#define ENABLE_BUILD_VARS 
#endif 

#ifndef FEATURE_UPGRADE_TL
#define FEATURE_UPGRADE_TL 
#endif 

#ifndef PRODUCT_NAME
#define PRODUCT_NAME "kirin990" 
#endif 

#ifndef PRODUCT_CFG_CHIP_SOLUTION_NAME
#define PRODUCT_CFG_CHIP_SOLUTION_NAME "Balong" 
#endif 

#ifndef CCPU_OS
#define CCPU_OS RTOSCK_SMP 
#endif 

#ifndef HCC_VERSION
#define HCC_VERSION 7.3 
#endif 

#ifndef PLATFORM
#define PLATFORM kirin990 
#endif 

#ifndef PLATFORM_HISI_BALONG
#define PLATFORM_HISI_BALONG kirin990 
#endif 

#ifndef CONFIG_VERSION_STUB
#endif 

#ifndef HW_VERSION_STUB
#define HW_VERSION_STUB 0x36F5FC08 
#endif 

#ifndef CONFIG_VERSION_EXTRA_MODEM_A
#define CONFIG_VERSION_EXTRA_MODEM_A 
#endif 

#ifndef CONFIG_PLAT_PORTING				
#endif 

#ifndef BSP_CONFIG_EDA
#endif 

#ifndef BSP_CONFIG_EMU
#endif 

#ifndef BSP_CONFIG_HI3650
#define BSP_CONFIG_HI3650 
#endif 

#ifndef BSP_CONFIG_PHONE_TYPE
#define BSP_CONFIG_PHONE_TYPE 
#endif 

#ifndef BSP_CONFIG_HI3660
#define BSP_CONFIG_HI3660 
#endif 

#ifndef BSP_CONFIG_BOARD_ASIC
#define BSP_CONFIG_BOARD_ASIC 
#endif 

#ifndef BSP_CONFIG_BOARD_SFT
#endif 

#ifndef BSP_HAS_SEC_FEATURE
#endif 

#ifndef CONFIG_SMART_SYSTEM_MODEM
#endif 

#ifndef CONFIG_FASTBOOT_DEBUG
#endif 

#ifndef CONFIG_OF
#define CONFIG_OF 
#endif 

#ifndef FEATURE_BALONG_MODEM_ATE
#define FEATURE_BALONG_MODEM_ATE 
#endif 

#ifndef CONFIG_RINGBUFFER_STUB
#endif 

#ifndef CONFIG_CONSOLE_STUB
#endif 

#ifndef CCPU_CORE_NUM
#define CCPU_CORE_NUM 2 
#endif 

#ifndef CCPU_LLRAM_BASE_ADDR
#define CCPU_LLRAM_BASE_ADDR 0xE0800000 
#endif 

#ifndef CCPU_LLRAM_BASE_SIZE
#define CCPU_LLRAM_BASE_SIZE 0x40000 
#endif 

#ifndef CCPU_SRAM_SIZE
#define CCPU_SRAM_SIZE 0x3000 
#endif 

#ifndef DFC_LLRAM_BASE_ADDR
#define DFC_LLRAM_BASE_ADDR (CCPU_LLRAM_BASE_ADDR + CCPU_SRAM_SIZE) 
#endif 

#ifndef DFC_LLRAM_SIZE
#define DFC_LLRAM_SIZE 0x35800 
#endif 

#ifndef MAILBOX_LLRAM_BASE_ADDR
#define MAILBOX_LLRAM_BASE_ADDR DFC_LLRAM_BASE_ADDR 
#endif 

#ifndef MAILBOX_LLRAM_SIZE
#define MAILBOX_LLRAM_SIZE 0x8000 
#endif 

#ifndef CPU_VIEW_LLRAM_ADDR
#define CPU_VIEW_LLRAM_ADDR ((MAILBOX_LLRAM_BASE_ADDR) + (MAILBOX_LLRAM_SIZE)) 
#endif 

#ifndef CPU_VIEW_LLRAM_SIZE
#define CPU_VIEW_LLRAM_SIZE 0x8000 
#endif 

#ifndef LL2_LLRAM_BASE_ADDR
#define LL2_LLRAM_BASE_ADDR ((CPU_VIEW_LLRAM_ADDR) + (CPU_VIEW_LLRAM_SIZE)) 
#endif 

#ifndef LL2_LLRAM_SIZE
#define LL2_LLRAM_SIZE 0x25800 
#endif 

#ifndef CONFIG_CCPU_HAS_LLRAM
#define CONFIG_CCPU_HAS_LLRAM 
#endif 

#ifndef CCPU_LLRAM_ADDR
#define CCPU_LLRAM_ADDR (DFC_LLRAM_BASE_ADDR + DFC_LLRAM_SIZE) 
#endif 

#ifndef CCPU_LLRAM_SIZE
#define CCPU_LLRAM_SIZE (CCPU_LLRAM_BASE_SIZE - CCPU_SRAM_SIZE - DFC_LLRAM_SIZE) 
#endif 

#ifndef HI_SRAM_MEM_ADDR
#define HI_SRAM_MEM_ADDR CCPU_LLRAM_BASE_ADDR 
#endif 

#ifndef HI_SRAM_SIZE
#define HI_SRAM_SIZE CCPU_SRAM_SIZE 
#endif 

#ifndef DRV_SRAM_ADDR
#define DRV_SRAM_ADDR (HI_SRAM_MEM_ADDR) 
#endif 

#ifndef DRV_SRAM_SIZE
#define DRV_SRAM_SIZE 0x2000 
#endif 

#ifndef CPHY_SRAM_ADDR
#define CPHY_SRAM_ADDR ((DRV_SRAM_ADDR) + (DRV_SRAM_SIZE)) 
#endif 

#ifndef CPHY_SRAM_SIZE
#define CPHY_SRAM_SIZE 0x800 
#endif 

#ifndef CPHY_LPC_SRAM_ADDR
#define CPHY_LPC_SRAM_ADDR ( CPHY_SRAM_ADDR ) 
#endif 

#ifndef CPHY_LPC_SRAM_SIZE
#define CPHY_LPC_SRAM_SIZE 0x40 
#endif 

#ifndef CPHY_1X_DATA_MBX_SRAM_ADDR
#define CPHY_1X_DATA_MBX_SRAM_ADDR ( (CPHY_LPC_SRAM_ADDR) + (CPHY_LPC_SRAM_SIZE) ) 
#endif 

#ifndef CPHY_1X_DATA_MBX_SRAM_SIZE
#define CPHY_1X_DATA_MBX_SRAM_SIZE 0x40 
#endif 

#ifndef CPHY_HRPD_DATA_MBX_SRAM_ADDR
#define CPHY_HRPD_DATA_MBX_SRAM_ADDR ( (CPHY_1X_DATA_MBX_SRAM_ADDR) + (CPHY_1X_DATA_MBX_SRAM_SIZE) ) 
#endif 

#ifndef CPHY_HRPD_DATA_MBX_SRAM_SIZE
#define CPHY_HRPD_DATA_MBX_SRAM_SIZE 0x40 
#endif 

#ifndef GPHY_SRAM_ADDR
#define GPHY_SRAM_ADDR ((CPHY_SRAM_ADDR) + (CPHY_SRAM_SIZE)) 
#endif 

#ifndef GPHY_SRAM_SIZE
#define GPHY_SRAM_SIZE 0x40 
#endif 

#ifndef CONFIG_CCPU_HAS_TCM
#define CONFIG_CCPU_HAS_TCM 
#endif 

#ifndef CCPU_ITCM_ADDR
#define CCPU_ITCM_ADDR 0x0 
#endif 

#ifndef CCPU_ITCM_SIZE
#define CCPU_ITCM_SIZE 0x8000 
#endif 

#ifndef CCPU_ITCM_SIZE_CFG
#define CCPU_ITCM_SIZE_CFG (0x6u<<0x2) 
#endif 

#ifndef CCPU_DTCM_ADDR
#define CCPU_DTCM_ADDR (CCPU_ITCM_ADDR + CCPU_ITCM_SIZE) 
#endif 

#ifndef CCPU_DTCM_SIZE
#define CCPU_DTCM_SIZE 0x4000 
#endif 

#ifndef CCPU_DTCM_SIZE_CFG
#define CCPU_DTCM_SIZE_CFG (0x5u<<0x2) 
#endif 

#ifndef CONFIG_NVIM
#define CONFIG_NVIM 
#endif 

#ifndef FEATURE_NV_FLASH_ON
#endif 

#ifndef FEATURE_NV_EMMC_ON
#define FEATURE_NV_EMMC_ON 
#endif 

#ifndef FEATURE_NV_LFILE_ON
#endif 

#ifndef FEATURE_NV_RFILE_ON
#endif 

#ifndef FEATURE_NV_NO_MODEMNVM_SYS
#define FEATURE_NV_NO_MODEMNVM_SYS 
#endif 

#ifndef FEATURE_NV_SEC_ON
#define FEATURE_NV_SEC_ON 
#endif 

#ifndef EFUSE_HUK_BIT_START
#define EFUSE_HUK_BIT_START 1679 
#endif 

#ifndef ENABLE_BUILD_SOCP
#endif 

#ifndef FEATURE_SOCP_ADDR_64BITS
#define FEATURE_SOCP_ADDR_64BITS 
#endif 

#ifndef DIAG_BBP_WRPTR_OFFSET
#endif 

#ifndef SOCP_DECODE_ENABLE
#define SOCP_DECODE_ENABLE 
#endif 

#ifndef CONFIG_DIAG_SYSTEM
#define CONFIG_DIAG_SYSTEM 
#endif 

#ifndef CONFIG_FILEBROSWER
#endif 

#ifndef DIAG_SYSTEM_A_PLUS_B_CP
#endif 

#ifndef DIAG_SYSTEM_A_PLUS_B_AP
#define DIAG_SYSTEM_A_PLUS_B_AP 
#endif 

#ifndef ENABLE_BUILD_OM
#define ENABLE_BUILD_OM 
#endif 

#ifndef CONFIG_EXTRA_OM_UART
#define CONFIG_EXTRA_OM_UART 
#endif 

#ifndef CONFIG_EXTRA_MODEM_SIM
#define CONFIG_EXTRA_MODEM_SIM 
#endif 

#ifndef FEATURE_DELAY_MODEM_INIT
#define FEATURE_DELAY_MODEM_INIT FEATURE_ON 
#endif 

#ifndef CONFIG_RFS_SERVER
#define CONFIG_RFS_SERVER 
#endif 

#ifndef CONFIG_BALONG_PCIE_DEV
#define CONFIG_BALONG_PCIE_DEV 
#endif 

#ifndef CONFIG_BALONG_PCIE_DEV_TEST
#endif 

#ifndef CONFIG_BALONG_PCIE_DEV_PM
#define CONFIG_BALONG_PCIE_DEV_PM 
#endif 

#ifndef CONFIG_BALONG_PCIE_DEV_PM_TEST
#endif 

#ifndef CONFIG_MODEM_BOOT
#define CONFIG_MODEM_BOOT 
#endif 

#ifndef CONFIG_UART_BOOT
#define CONFIG_UART_BOOT 
#endif 

#ifndef CONFIG_XLOADER_DBG
#define CONFIG_XLOADER_DBG 
#endif 

#ifndef CONFIG_MLOADER_HOT_PATCH
#define CONFIG_MLOADER_HOT_PATCH 
#endif 

#ifndef CONFIG_BALONG_ADC
#define CONFIG_BALONG_ADC 
#endif 

#ifndef CONFIG_EFUSE
#define CONFIG_EFUSE 
#endif 

#ifndef CONFIG_EXTRA_ONOFF
#define CONFIG_EXTRA_ONOFF 
#endif 

#ifndef CONFIG_RFILE_ON
#define CONFIG_RFILE_ON 
#endif 

#ifndef CONFIG_FASTBOOT_LOAD_XLOADER
#endif 

#ifndef CONFIG_EXTRA_SLICE_SYNC
#define CONFIG_EXTRA_SLICE_SYNC 
#endif 

#ifndef CONFIG_BALONG_MODEM_GLOBAL_RESET
#define CONFIG_BALONG_MODEM_GLOBAL_RESET 
#endif 

#ifndef CONFIG_BALONG_MODEM_PMU_GPIO
#define CONFIG_BALONG_MODEM_PMU_GPIO 
#endif 

#ifndef CONFIG_MODULE_TIMER
#define CONFIG_MODULE_TIMER 
#endif 

#ifndef CONFIG_EXTRA_TIMERSLICE
#define CONFIG_EXTRA_TIMERSLICE 
#endif 

#ifndef CONFIG_EXTRA_PM_OM
#define CONFIG_EXTRA_PM_OM 
#endif 

#ifndef CONFIG_EXTRA_S_MEMORY
#define CONFIG_EXTRA_S_MEMORY 
#endif 

#ifndef CONFIG_VCOM_NODE
#define CONFIG_VCOM_NODE 
#endif 

#ifndef CONFIG_BALONG_PCIE_CDEV_RC
#define CONFIG_BALONG_PCIE_CDEV_RC 
#endif 

#ifndef CONFIG_PCIE_CDEV_DMA_SINGLE
#define CONFIG_PCIE_CDEV_DMA_SINGLE 
#endif 

#ifndef CONFIG_PCIE_CDEV_DMA_DOUBLE
#endif 

#ifndef CONFIG_PCDEV_BALONG_UDC
#endif 

#ifndef CONFIG_PCDEV_DEBUG
#define CONFIG_PCDEV_DEBUG 
#endif 

#ifndef CONFIG_BALONG_WETH
#define CONFIG_BALONG_WETH 
#endif 

#ifndef CONFIG_ICC
#define CONFIG_ICC 
#endif 

#ifndef CONFIG_APLUSB_PCIE_ICC
#define CONFIG_APLUSB_PCIE_ICC 
#endif 

#ifndef CONFIG_APLUSB_PCIE_ICC_RC_SIDE
#define CONFIG_APLUSB_PCIE_ICC_RC_SIDE 
#endif 

#ifndef EXTRA_MODEM_DDRTEST
#define EXTRA_MODEM_DDRTEST 
#endif 

#ifndef CONFIG_XLOADERSPLIT
#endif 

#ifndef EXTRA_DDR_TEST_MNTN
#endif 

#ifndef MCORE_TEXT_START_ADDR
#define MCORE_TEXT_START_ADDR 0x20000000 
#endif 

#ifndef FASTBOOT_ENTRY
#define FASTBOOT_ENTRY 0x4fe00000 
#endif 

#ifndef FASTBOOT_DDR_ENTRY
#define FASTBOOT_DDR_ENTRY 0x5FD00000 
#endif 

#ifndef PRODUCT_CFG_KERNEL_ENTRY 		
#define PRODUCT_CFG_KERNEL_ENTRY 		 0x59008000 
#endif 

#ifndef PRODUCT_KERNEL_PARAMS_PHYS		
#define PRODUCT_KERNEL_PARAMS_PHYS		 0x59000100 
#endif 

#ifndef ONCHIP_FASTBOOT_ADDR
#define ONCHIP_FASTBOOT_ADDR 0x5F900000 
#endif 

#ifndef RTX_KERNEL_ENTRY
#define RTX_KERNEL_ENTRY 0x10000000 
#endif 

#ifndef DDR_MEM_ADDR
#define DDR_MEM_ADDR 0x20000000 
#endif 

#ifndef DDR_SECMEM_SIZE
#define DDR_SECMEM_SIZE 0xDE00000 
#endif 

#ifndef DDR_MCORE_SIZE
#define DDR_MCORE_SIZE 0x8B00000 
#endif 

#ifndef DDR_TLPHY_IMAGE_SIZE
#define DDR_TLPHY_IMAGE_SIZE 0x800000 
#endif 

#ifndef DDR_GU_SIZE
#define DDR_GU_SIZE 0x40000 
#endif 

#ifndef DDR_MCORE_DTS_SIZE
#define DDR_MCORE_DTS_SIZE 0x80000 
#endif 

#ifndef DDR_CBBE_IMAGE_SIZE
#define DDR_CBBE_IMAGE_SIZE 0x000000 
#endif 

#ifndef DDR_LPHY_SDR_SIZE
#define DDR_LPHY_SDR_SIZE 0xC40000 
#endif 

#ifndef DDR_LCS_SIZE
#define DDR_LCS_SIZE 0x280000 
#endif 

#ifndef DDR_SEC_SHARED_SIZE
#define DDR_SEC_SHARED_SIZE 0x80000 
#endif 

#ifndef DDR_MCORE_ADDR
#define DDR_MCORE_ADDR ((DDR_MEM_ADDR)) 
#endif 

#ifndef DDR_TLPHY_IMAGE_ADDR
#define DDR_TLPHY_IMAGE_ADDR ((DDR_MCORE_ADDR)+(DDR_MCORE_SIZE)) 
#endif 

#ifndef DDR_GU_ADDR
#define DDR_GU_ADDR ((DDR_TLPHY_IMAGE_ADDR)+(DDR_TLPHY_IMAGE_SIZE)) 
#endif 

#ifndef DDR_MCORE_DTS_ADDR
#define DDR_MCORE_DTS_ADDR ( (DDR_GU_ADDR           ) + (DDR_GU_SIZE           ) ) 
#endif 

#ifndef DDR_CBBE_IMAGE_ADDR
#define DDR_CBBE_IMAGE_ADDR ( (DDR_MCORE_DTS_ADDR       ) + (DDR_MCORE_DTS_SIZE       ) ) 
#endif 

#ifndef DDR_LPHY_SDR_ADDR
#define DDR_LPHY_SDR_ADDR ( (DDR_CBBE_IMAGE_ADDR      ) + (DDR_CBBE_IMAGE_SIZE      ) ) 
#endif 

#ifndef DDR_LCS_ADDR
#define DDR_LCS_ADDR ( (DDR_LPHY_SDR_ADDR        ) + (DDR_LPHY_SDR_SIZE        ) ) 
#endif 

#ifndef DDR_SEC_SHARED_ADDR
#define DDR_SEC_SHARED_ADDR ( (DDR_LCS_ADDR             ) + (DDR_LCS_SIZE             ) ) 
#endif 

#ifdef MODEM_SANITIZER 
#ifndef MDM_SANTIZIER_MEM_FSC_MEM_POOL
#define MDM_SANTIZIER_MEM_FSC_MEM_POOL 0xA4000000 
#endif 

#ifndef MDM_SANTIZIER_MEM_FSC_MEM_POOL_SIZE
#define MDM_SANTIZIER_MEM_FSC_MEM_POOL_SIZE 0x4000000 
#endif 

#ifndef MDM_SANTIZIER_MEM_ADDR
#define MDM_SANTIZIER_MEM_ADDR 0xA2000000 
#endif 

#ifndef MDM_SANTIZIER_MEM_SIZE
#define MDM_SANTIZIER_MEM_SIZE 0x2000000 
#endif 

#ifndef DDR_MCORE_UNCACHE_ADDR
#define DDR_MCORE_UNCACHE_ADDR MDM_SANTIZIER_MEM_FSC_MEM_POOL 
#endif 

#ifndef DDR_MCORE_UNCACHE_SIZE
#define DDR_MCORE_UNCACHE_SIZE MDM_SANTIZIER_MEM_FSC_MEM_POOL_SIZE 
#endif 

#ifndef MODEM_SANITIZER_ADDR_OFFSET
#define MODEM_SANITIZER_ADDR_OFFSET 0x9e000000 
#endif 

#else
#ifndef DDR_MCORE_UNCACHE_SIZE
#define DDR_MCORE_UNCACHE_SIZE 0x2700000 
#endif 

#ifndef DDR_MCORE_UNCACHE_ADDR
#define DDR_MCORE_UNCACHE_ADDR (( DDR_MCORE_ADDR ) + (DDR_MCORE_SIZE) - (DDR_MCORE_UNCACHE_SIZE)) 
#endif 

#endif
#ifndef DDR_UPA_ADDR
#define DDR_UPA_ADDR DDR_GU_ADDR 
#endif 

#ifndef DDR_UPA_SIZE
#define DDR_UPA_SIZE 0x00024000 
#endif 

#ifndef DDR_CQI_ADDR
#define DDR_CQI_ADDR ((DDR_UPA_ADDR) + (DDR_UPA_SIZE)) 
#endif 

#ifndef DDR_CQI_SIZE
#define DDR_CQI_SIZE 0x00003400 
#endif 

#ifndef DDR_ZSP_UP_ADDR
#define DDR_ZSP_UP_ADDR ((DDR_CQI_ADDR) + (DDR_CQI_SIZE)) 
#endif 

#ifndef DDR_ZSP_UP_SIZE
#define DDR_ZSP_UP_SIZE 0x00008000 
#endif 

#ifndef DDR_ZSP_UP_1_ADDR
#define DDR_ZSP_UP_1_ADDR ((DDR_ZSP_UP_ADDR) + (DDR_ZSP_UP_SIZE)) 
#endif 

#ifndef DDR_ZSP_UP_1_SIZE
#define DDR_ZSP_UP_1_SIZE 0x00008000 
#endif 

#ifndef SHM_SEC_SIZE          		
#define SHM_SEC_SIZE          		 (DDR_SEC_SHARED_SIZE) 
#endif 

#ifndef SHM_SIZE_PROTECT_BARRIER
#define SHM_SIZE_PROTECT_BARRIER (0x1000) 
#endif 

#ifndef SHM_SIZE_PARAM_CFG
#define SHM_SIZE_PARAM_CFG (0x4000) 
#endif 

#ifndef SHM_SIZE_SEC_ICC
#define SHM_SIZE_SEC_ICC (0x20000) 
#endif 

#ifndef SHM_SIZE_SEC_RESERVED
#define SHM_SIZE_SEC_RESERVED (0xb000) 
#endif 

#ifndef SHM_SIZE_SEC_MDMA9_PM_BOOT
#define SHM_SIZE_SEC_MDMA9_PM_BOOT (0x2000) 
#endif 

#ifndef SHM_SIZE_SEC_CERT			
#define SHM_SIZE_SEC_CERT			 (0x1000) 
#endif 

#ifndef SHM_SIZE_SEC_DUMP			
#define SHM_SIZE_SEC_DUMP			 (0x14800) 
#endif 

#ifndef MODEM_SHARED_DDR_BASE
#define MODEM_SHARED_DDR_BASE (0x10000000) 
#endif 

#ifndef DDR_SHA_NV_SIZE
#define DDR_SHA_NV_SIZE 0x980000 
#endif 

#ifndef DDR_SHA_MEM_SIZE
#define DDR_SHA_MEM_SIZE 0x180000 
#endif 

#ifndef DDR_SHARED_MEM_SIZE
#define DDR_SHARED_MEM_SIZE ((DDR_SHA_NV_SIZE)+(DDR_SHA_MEM_SIZE)) 
#endif 

#ifndef DDR_MNTN_SIZE
#define DDR_MNTN_SIZE 0x100000 
#endif 

#ifndef DDR_SHARED_MEM_ADDR
#define DDR_SHARED_MEM_ADDR ( (MODEM_SHARED_DDR_BASE                             ) ) 
#endif 

#ifndef DDR_MNTN_ADDR
#define DDR_MNTN_ADDR ( (DDR_SHARED_MEM_ADDR      ) + (DDR_SHARED_MEM_SIZE      ) ) 
#endif 

#ifndef MODEM_SOCP_DDR_BASE
#define MODEM_SOCP_DDR_BASE (0xA0000000) 
#endif 

#ifndef DDR_SOCP_SIZE
#define DDR_SOCP_SIZE 0x2000000 
#endif 

#ifndef DDR_HIFI_SIZE
#define DDR_HIFI_SIZE 0x0 
#endif 

#ifndef DDR_SOCP_ADDR
#define DDR_SOCP_ADDR ( MODEM_SOCP_DDR_BASE) 
#endif 

#ifndef DDR_HIFI_ADDR
#define DDR_HIFI_ADDR ( (DDR_SOCP_ADDR            ) + (DDR_SOCP_SIZE            ) ) 
#endif 

#ifndef DDR_HIFI_MBX_ADDR
#define DDR_HIFI_MBX_ADDR ((DDR_SHARED_MEM_ADDR) + (DDR_SHA_NV_SIZE)) 
#endif 

#ifndef DDR_HIFI_MBX_SIZE
#define DDR_HIFI_MBX_SIZE (0X9800) 
#endif 

#ifndef NV_MBN_MAX_SIZE
#define NV_MBN_MAX_SIZE 0x20000 
#endif 

#ifndef NV_DDR_SIZE
#define NV_DDR_SIZE (DDR_SHA_NV_SIZE) 
#endif 

#ifndef NV_COMM_BIN_FILE_MAX_SIZE
#define NV_COMM_BIN_FILE_MAX_SIZE 0x96FC00 
#endif 

#ifndef SHM_SIZE_HIFI_MBX
#define SHM_SIZE_HIFI_MBX (DDR_HIFI_MBX_SIZE) 
#endif 

#ifndef SHM_SIZE_HIFI
#define SHM_SIZE_HIFI (10*1024) 
#endif 

#ifndef SHM_SIZE_TLPHY
#define SHM_SIZE_TLPHY (0) 
#endif 

#ifndef SHM_SIZE_TEMPERATURE
#define SHM_SIZE_TEMPERATURE (3*1024) 
#endif 

#ifndef SHM_SIZE_DDM_LOAD
#define SHM_SIZE_DDM_LOAD (1*1024) 
#endif 

#ifndef SHM_SIZE_MEM_APPA9_PM_BOOT
#define SHM_SIZE_MEM_APPA9_PM_BOOT (0) 
#endif 

#ifndef SHM_SIZE_MEM_MDMA9_PM_BOOT
#define SHM_SIZE_MEM_MDMA9_PM_BOOT (0x2000) 
#endif 

#ifndef SHM_SIZE_TENCILICA_MULT_BAND
#define SHM_SIZE_TENCILICA_MULT_BAND (0) 
#endif 

#ifndef SHM_SIZE_ICC
#define SHM_SIZE_ICC (0x8B000) 
#endif 

#ifndef SHM_SIZE_IPF
#define SHM_SIZE_IPF (0x10000) 
#endif 

#ifndef SHM_SIZE_PSAM
#define SHM_SIZE_PSAM (0x1000) 
#endif 

#ifndef SHM_SIZE_WAN
#define SHM_SIZE_WAN (0) 
#endif 

#ifndef SHM_SIZE_M3_MNTN
#define SHM_SIZE_M3_MNTN (0) 
#endif 

#ifndef SHM_SIZE_TIMESTAMP
#define SHM_SIZE_TIMESTAMP (1*1024) 
#endif 

#ifndef SHM_SIZE_IOS
#define SHM_SIZE_IOS (6*1024) 
#endif 

#ifndef SHM_SIZE_RESTORE_AXI
#define SHM_SIZE_RESTORE_AXI (CCPU_LLRAM_BASE_SIZE) 
#endif 

#ifndef SHM_SIZE_PMU
#define SHM_SIZE_PMU (0) 
#endif 

#ifndef SHM_SIZE_PTABLE
#define SHM_SIZE_PTABLE (0) 
#endif 

#ifndef SHM_SIZE_CCORE_RESET
#define SHM_SIZE_CCORE_RESET (0x400) 
#endif 

#ifndef SHM_SIZE_PM_OM
#define SHM_SIZE_PM_OM (256*1024) 
#endif 

#ifndef SHM_SIZE_M3PM
#define SHM_SIZE_M3PM (0x1000) 
#endif 

#ifndef SHM_SIZE_SLICE_MEM
#define SHM_SIZE_SLICE_MEM (0x1000) 
#endif 

#ifndef SHM_SIZE_OSA_LOG
#define SHM_SIZE_OSA_LOG (0) 
#endif 

#ifndef SHM_SIZE_WAS_LOG
#define SHM_SIZE_WAS_LOG (0) 
#endif 

#ifndef SHM_SIZE_SRAM_BAK
#define SHM_SIZE_SRAM_BAK (0) 
#endif 

#ifndef SHM_SIZE_SRAM_TO_DDR
#define SHM_SIZE_SRAM_TO_DDR (0) 
#endif 

#ifndef SHM_SIZE_M3RSRACC_BD
#define SHM_SIZE_M3RSRACC_BD (0) 
#endif 

#ifndef SHM_SIZE_SIM_MEMORY
#define SHM_SIZE_SIM_MEMORY (256*1024) 
#endif 

#ifndef SHM_SIZE_NV
#define SHM_SIZE_NV (NV_DDR_SIZE) 
#endif 

#ifndef FEATURE_NV_PARTRION_MULTIPLEX
#define FEATURE_NV_PARTRION_MULTIPLEX FEATURE_OFF 
#endif 

#ifndef KERNEL_MODEM_INTERFACE_FILE
#define KERNEL_MODEM_INTERFACE_FILE extra_kernel_modem_interface.txt 
#endif 

#ifndef CONFIG_EARLY_LOG
#define CONFIG_EARLY_LOG 
#endif 

#endif /*__PRODUCT_CONFIG_H__*/ 
