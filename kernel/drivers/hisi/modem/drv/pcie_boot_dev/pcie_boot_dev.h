#ifndef __PCIE_BOOT_DEV_H__
#define __PCIE_BOOT_DEV_H__

#include <linux/types.h>
#include <linux/pci.h>
#include <linux/printk.h>
#include <linux/platform_device.h>
#include <linux/spinlock.h>

struct pcie_irq_info {
    irq_handler_t handler;
    const char *name;
    void *irq_data;
    u32 reserved;
};

struct pcie_rc_dev_info {
    struct pci_dev *rc_dev;
    struct pcie_irq_info irq_chn[PCIE_MSI_ID_NUM];
    spinlock_t spinlock; /* for controller */
    void *pcie_msi_msg_virt_addr;
    u32 vendor_id;
    u32 device_id;
    u32 pcie_port_id;
    u32 reserved;
};

#endif
