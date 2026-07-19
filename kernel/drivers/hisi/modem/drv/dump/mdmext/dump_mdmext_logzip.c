#include <product_config.h>
#include <osl_types.h>
#include <osl_list.h>
#include <osl_sem.h>
#include <osl_thread.h>
#include <osl_malloc.h>
#include <osl_irq.h>
#include <securec.h>
#include <linux/kthread.h>
#include <linux/gpio.h>
#include <linux/gpio-fan.h>
#include <linux/of_gpio.h>
#include <linux/atomic.h>
#include <linux/miscdevice.h>
#include <linux/suspend.h>
#include <linux/uaccess.h>
#include <linux/poll.h>
#include <linux/err.h>
#include <linux/syscalls.h>

#include "../../adrv/adrv.h"
#include <bsp_pcie.h>
#include <bsp_slice.h>
#include <bsp_pmu.h>
#include <bsp_pmu_gpio.h>
#include <bsp_reset.h>
#include "dump_mdmext_area.h"
#include "dump_mdmext_kernel_agent.h"
#include "dump_mdmext_fastboot_agent.h"
#include "dump_mdmext_pcie_comm.h"
#include "dump_mdmext_comm.h"
#include "dump_mdmext_core.h"
#include "dump_mdmext_debug.h"
#include "dump_mdmext_logzip.h"

#undef THIS_MODU
#define THIS_MODU mod_dump

struct zipintf_info_s g_zipintf_info;

struct comp_log_s *g_comp_log_ctrl = NULL;

extern struct dump_mdmext_kernel_agent_ctrl_info_s g_dump_mdmext_kernel_agent_ctrl;

static unsigned int compdev_poll(struct file *file, poll_table *wait)
{
    unsigned int ret = 0;
    dump_error("poll waiting.\n");
    poll_wait(file, &g_comp_log_ctrl->wq, wait);
    ret = g_comp_log_ctrl->trigger_flag ? POLLIN : 0;

    dump_error("poll done once.\n");

    return ret;
}

static ssize_t compdev_read(struct file *file, char __user *buf, size_t count, loff_t *pos)
{                    /*lint --e{715} suppress pos not referenced*/
    ssize_t ret = 1; /*lint !e446 (Warning -- side effect in initializer)*/
    dump_error("read zipdev.\n");

    mutex_lock(&g_comp_log_ctrl->mutex);
    ret = copy_to_user(buf, (void *)&g_zipintf_info, sizeof(g_zipintf_info));
    if (ret) {
        dump_error("copy to user failed.\n");
    }
    g_comp_log_ctrl->trigger_flag = 0;

    mutex_unlock(&g_comp_log_ctrl->mutex);

    dump_error("read zipdev done.\n");
    return ret;
}

static int compdev_open(struct inode *inode, struct file *file)
{
    dump_error("open zipdev.\n");
    mutex_lock(&g_comp_log_ctrl->mutex);
    g_comp_log_ctrl->fopen_cnt++;
    mutex_unlock(&g_comp_log_ctrl->mutex);
    dump_error("open zipdev.\n");
    return 0;
}

static int compdev_release(struct inode *inode, struct file *file)
{ /*lint --e{715} suppress inode not referenced*/

    dump_error("%s entry\n", __func__);
    return 0;
}

static const struct file_operations g_comp_dev_fops = {
    .read = compdev_read,
    .poll = compdev_poll,
    .open = compdev_open,
    .release = compdev_release,
};

s32 dump_comp_dev_register(struct zipintf_info_s *zip_info)
{
    s32 ret = 0;

    g_comp_log_ctrl = kzalloc(sizeof(*g_comp_log_ctrl), GFP_KERNEL);
    if (g_comp_log_ctrl == NULL) {
        ret = EINVAL;
        goto out;
    }

    g_comp_log_ctrl->zip_info = zip_info;

    g_comp_log_ctrl->misc.minor = MISC_DYNAMIC_MINOR;
    g_comp_log_ctrl->misc.name = kstrdup("zipdev", GFP_KERNEL);
    if (unlikely(g_comp_log_ctrl->misc.name == NULL)) /*lint !e730: (Info -- Boolean argument to function)*/
    {
        ret = EINVAL;
        goto out_free_log;
    }

    g_comp_log_ctrl->misc.fops = &g_comp_dev_fops;
    g_comp_log_ctrl->misc.parent = NULL;

    init_waitqueue_head(&g_comp_log_ctrl->wq);
    mutex_init(&g_comp_log_ctrl->mutex);

    /* finally, initialize the misc device for this log */
    ret = misc_register(&g_comp_log_ctrl->misc);
    if (unlikely(ret)) /*lint !e730: (Info -- Boolean argument to function)*/
    {
        dump_error("failed to register misc device for log '%s'!\n", g_comp_log_ctrl->misc.name); /*lint !e429*/
        goto out_rm_node;
    }

    dump_error("created zip dev '%s'\n", g_comp_log_ctrl->misc.name);
    return 0; /*lint !e429*/
out_rm_node:

out_free_log:
    kfree(g_comp_log_ctrl);
    g_comp_log_ctrl = NULL;
out:
    return ret;
}

int dump_get_compress_list(void)
{
    struct device_node *dev = NULL;
    u32 listsize = 0;
    u32 index = 0;
    char *temp = NULL;

    dev = of_find_compatible_node(NULL, NULL, "hisilicon,mdmext_dump_compress");
    if (NULL == dev) {
        dump_error("dump compress dts node no find!\n");
        return -1;
    }

    if (of_property_read_u32(dev, "listsize", &listsize)) {
        listsize = 0;
        dump_error("fail to get listsize!\n");
        return 0;
    }
    g_zipintf_info.mfilenum = listsize;

    for (index = 0; index < listsize; index++) {
        if (of_property_read_string_index(dev, "dump_compress_name", index, (const char **)&temp)) {
            dump_error("fail to read dump_compress_name\n");
        } else {
            if (0 > snprintf_s(g_zipintf_info.pfile_list[index], MAX_COMPRESS_FILE_NAME, MAX_COMPRESS_FILE_NAME - 1,
                               "%s", (char *)temp)) {
                dump_error("snprintf err\n");
            }
        }
    }

    return 0;
}

void dump_trigger_compress(char *logpath, int pathlen, struct dump_mdmext_file_save_info_s *datainfo)
{
    if (pathlen >= COMPRESS_FILE_PATH_LEN) {
        dump_error("pathlen %d too big.\n", pathlen);
        return;
    }
    dump_error("dump_trigger_compress here for path %s.\n", logpath);

    if (NULL == g_comp_log_ctrl || NULL == logpath || NULL == datainfo) {
        dump_error("param is NULL.\n");
        return;
    }

    if ((&g_comp_log_ctrl->wq) != NULL) {
        if (0 > snprintf_s(g_zipintf_info.mfilepath, COMPRESS_FILE_PATH_LEN, COMPRESS_FILE_PATH_LEN - 1, "%s",
                           (char *)logpath)) {
            dump_error("snprintf err\n");
        }
        if (memcpy_s(&g_zipintf_info.saveinfo, sizeof(struct dump_mdmext_file_save_info_s), datainfo,
                     sizeof(struct dump_mdmext_file_save_info_s))) {
            dump_error("memcpy err\n");
        }
        dump_error("dump_trigger_compress wakeup for path %s, file %s.\n", g_zipintf_info.mfilepath,
                   g_zipintf_info.pfile_list[0]);
        mutex_lock(&g_comp_log_ctrl->mutex);
        g_comp_log_ctrl->trigger_flag = 1;
        mutex_unlock(&g_comp_log_ctrl->mutex);
        wake_up_interruptible(&g_comp_log_ctrl->wq);
        dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_TRIGER_PRESS, bsp_get_slice_value());

        osl_sem_up(&g_comp_log_ctrl->comp_sem);
    }
}

s32 dump_mdmext_comp_task(void *arg)
{
    char compfilename[256] = {0};
    int count = 0;
    dump_mdmext_core_ctrl_info_s *rdr_info = NULL;

    while (!kthread_should_stop()) {
        osl_sem_down(&g_comp_log_ctrl->comp_sem);
        rdr_info = dump_get_rdr_info();

        // wait compress done
        dump_error("[0x%x] wait compress done\n", bsp_get_slice_value());

        dump_mdmext_debug_record(DUMP_MDMEXT_DEBUG_START_PRESS, bsp_get_slice_value());
        if (g_zipintf_info.mfilenum > 0) {
            count = 0;
            if (0 > snprintf_s(compfilename, COMPRESS_FILE_PATH_LEN, COMPRESS_FILE_PATH_LEN - 1, "%sCOMPDONE",
                               rdr_info->log_path)) {
                dump_error("snprintf err.\n");
            }
            while (sys_access(compfilename, 0)) {
                if (count++ < 1000)
                    msleep(20);
                else
                    break;
            }
        }
        dump_error("[0x%x] compress done with count %d.\n", bsp_get_slice_value(), count);
        /* ֪ͨrdr callback done */
        dump_mdmext_save_finished();
    }
    return -1;
}

void dump_mdmext_logzip_init(void)
{
    if (dump_get_compress_list()) {
        dump_error("get compress list failed !\n");
        return;
    }

    dump_comp_dev_register(&g_zipintf_info);

    /* create compress task */
    osl_sem_init(0, &g_comp_log_ctrl->comp_sem);
    if (osl_task_init("mdmext_comp_task", 97, 0x2000, (OSL_TASK_FUNC)dump_mdmext_comp_task, NULL,
                      &g_comp_log_ctrl->task_id)) {
        dump_error("creat mdmext_comp_task error!\n");
        return;
    }
}
