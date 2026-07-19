#include <linux/proc_fs.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <product_config.h>
#include <osl_types.h>
#include <bsp_blk.h>
#include <bsp_nvim.h>
#include <nv_reset.h>
/*lint -save -e438 -e715*/

#define NV_SEC_VRL_SIZE 0x1000

#define nv_printf(fmt, ...) (printk(KERN_ERR "<%s> " fmt, __FUNCTION__, ##__VA_ARGS__))

static u32 g_nv_debug = 0;

u32 nv_show_data(u32 *data, u32 len)
{
    u32 i = 0;
    u32 cnt = len / sizeof(u32);

    if (g_nv_debug) {
        return NV_OK;
    }

    nv_printf("data:\n");
    for (i = 0; i < cnt; i++) {
        printk(KERN_ERR "0x%8x\n", *data);
        data++;
    }
    nv_printf("\ndata end\n");

    return NV_OK;
}
u32 nv_upgrade_set_partition_flag(const char *partition, bool flag)
{
    u32 ret = NV_ERROR;
    u32 flen;
    nv_dload_head phead;
    nv_dload_tail ptail;

    ret = bsp_blk_read(partition, (0 + NV_SEC_VRL_SIZE), &phead, (u32)sizeof(nv_dload_head));
    if (ret) {
        nv_printf("%s can't access, ret:0x%x\n", partition, ret);
        return ret;
    }

    if (phead.nv_bin.magic_num != NV_FILE_USING) {
        nv_printf("%s partition magic number:0x%x(!=0x%x) error\n", partition, phead.nv_bin.magic_num, NV_FILE_USING);
        nv_show_data((u32 *)&phead, sizeof(nv_dload_head));
        return BSP_ERR_NV_NO_FILE;
    }

    flen = sizeof(nv_dload_head);
    flen += ((phead.nv_bin.magic_num == NV_FILE_USING) ? phead.nv_bin.len : 0);
    flen += ((phead.xnv_map.magic_num == NV_FILE_USING) ? phead.xnv_map.len : 0);
    flen += ((phead.xnv.magic_num == NV_FILE_USING) ? phead.xnv.len : 0);
    flen += ((phead.cust_map.magic_num == NV_FILE_USING) ? phead.cust_map.len : 0);
    flen += ((phead.cust.magic_num == NV_FILE_USING) ? phead.cust_map.len : 0);

    ret = bsp_blk_read(partition, (flen + NV_SEC_VRL_SIZE), &ptail, (u32)sizeof(nv_dload_tail));
    if (ret) {
        nv_printf("read %s tail failed, ret:0x%x\n", partition, ret);
        return BSP_ERR_NV_READ_DATA_FAIL;
    }

    if (flag) {
        ptail.upgrade_flag = NV_FILE_UPDATA;
    } else {
        ptail.upgrade_flag = NV_FILE_USING;
    }

    ret = bsp_blk_write(partition, (flen + NV_SEC_VRL_SIZE), &ptail, (u32)sizeof(nv_dload_tail));
    if (ret) {
        nv_printf("write %s tail failed, ret:0x%x\n", partition, ret);
        return BSP_ERR_NV_WRITE_DATA_FAIL;
    }

    return NV_OK;
}

u32 nv_upgrade_set_flag(bool flag)
{
    u32 ret = 0;

    ret = nv_upgrade_set_partition_flag((s8 *)NV_DLOAD_SEC_NAME, flag);
    if (ret) {
        nv_printf("set %s upgrade flag failed\n", NV_DLOAD_SEC_NAME);
        return ret;
    }

    nv_printf("set %s upgrade flag success\n", NV_DLOAD_SEC_NAME);
    ret = nv_upgrade_set_partition_flag((s8 *)NV_DLOAD_CUST_SEC_NAME, flag);
    if ((BSP_ERR_NV_NO_FILE != ret) && (NV_OK != ret)) {
        nv_printf("set %s upgrade flag failed\n", NV_DLOAD_CUST_SEC_NAME);
        return ret;
    }

    nv_printf("nv upgrade flag set success\n");
    return NV_OK;
}

static ssize_t Modem_NvRead(struct file *file, char __user *buf, size_t len, loff_t *ppos)
{
    return (ssize_t)len;
}
static ssize_t Modem_NvWrite(struct file *file, const char __user *buf, size_t len, loff_t *ppos)
{
    u32 ret;

#ifdef FEATURE_NV_SEC_ON
    ret = nv_upgrade_set_flag((bool)true);
    if (ret)
        return -EIO;

    nv_printf("modify upgrade flag success !\n");
#else
    nv_printf("no need modify upgrade flag\n");
#endif
    /*lint -save -e713*/
    return len;
    /*lint -restore*/
}
static const struct file_operations g_ModemNv = {
    .owner = THIS_MODULE, /*lint !e64*/
    .read = Modem_NvRead,
    .write = Modem_NvWrite,
};
/*lint !e785*/

int modemNv_ProcInit(void)
{
    nv_printf("start create ModemNv node\n");

    if (NULL == proc_create("ModemNv", 0660, NULL, &g_ModemNv)) {
        return -1;
    }
    return 0;
}
/*lint -restore*/
#ifndef CONFIG_HISI_BALONG_MODEM_MODULE
/*lint -restore*/
module_init(modemNv_ProcInit);
#endif
/*lint -restore*/
