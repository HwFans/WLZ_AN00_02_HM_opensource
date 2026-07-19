
#ifndef __MDMEXT_LOGZIP_H__
#define __MDMEXT_LOGZIP_H__

#include <linux/miscdevice.h>
#include <linux/suspend.h>
#include <linux/device.h>
#include <linux/pm_wakeup.h>
#include <linux/uaccess.h>
#include <linux/poll.h>
#include <linux/err.h>
#include <linux/syscalls.h>

#define COMPRESS_FILE_PATH_LEN 256
#define MAX_COMPRESS_FILES 10
#define MAX_COMPRESS_FILE_NAME 32

struct zipintf_info_s {
    char mfilepath[COMPRESS_FILE_PATH_LEN];
    u32 mfilenum;
    char pfile_list[MAX_COMPRESS_FILES][MAX_COMPRESS_FILE_NAME];
    struct dump_mdmext_file_save_info_s saveinfo;
};

struct comp_log_s {
    struct zipintf_info_s *zip_info;
    wait_queue_head_t wq;   /* The wait queue for reader */
    struct miscdevice misc; /* The "misc" device representing the log */
    struct mutex mutex;     /* The mutex that protects the @buffer */
    osl_sem_id comp_sem;
    struct task_struct *task_id;
    struct list_head logs; /* The list of log channels */
    u32 fopen_cnt;
    u32 trigger_flag;
};

int dump_get_compress_list(void);
void dump_trigger_compress(char *logpath, int pathlen, struct dump_mdmext_file_save_info_s *datainfo);
s32 dump_mdmext_comp_task(void *arg);
s32 dump_comp_dev_register(struct zipintf_info_s *zip_info);
void dump_mdmext_logzip_init(void);
#endif
