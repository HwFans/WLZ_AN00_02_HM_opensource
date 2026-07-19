#ifndef _B5000_STRATEGY_ACORE_H
#define _B5000_STRATEGY_ACORE_H

#include "dsp_om.h"

#define OM_CHUNK_NUM (5)
#define OM_CHUNK_SIZE (64 * 1024)

enum work_id_proxy {
	HIFI_OM_WORK_PROXY = 0,
	HIFI_PCIE_REOPEN,
	HIFI_PCIE_CLOSE
};

void proxy_rev_data_handle(enum socdsp_om_work_id work_id, const unsigned char *addr, unsigned int len);
void b5000_om_acore_init(void);
void b5000_om_acore_deinit(void);
#endif