#include <bsp_pcie.h>
#include <bsp_shared_ddr.h>
#include <bsp_slice.h>
#include <bsp_hardtimer.h>

#undef THIS_MODU
#define THIS_MODU mod_hardtimer

irqreturn_t slice_msi_int_isr(int irq, void *dev_info)
{
    int ret;
    struct slice_pcie_msg send_data = {0};
    struct slice_pcie_msg recv_data = {0};
    struct pcie_trans_msg_info send_msg = {0};
    struct pcie_trans_msg_info resp_msg = {
        .msi_id = 0,
        .cmd_len = 0,
        .cmd_data_addr = &recv_data,
    };

    send_msg.msi_id = PCIE_MSI_ID_SLICE;
    send_msg.cmd_len = sizeof(struct slice_pcie_msg);
    send_msg.cmd_data_addr = (void *)&send_data;
    ret = bsp_pcie_rc_read_msg(&resp_msg);
    (void)bsp_pcie_rc_read_clear();
    if (ret) {
        hardtimer_print_error("[AP_SLICE]read pcie msg error, check msg len and cmd data addr!\n");
        return IRQ_NONE;
    }
    (void)bsp_slice_getcurtime(&send_data.slice);
    send_data.msg_type = SLICE_MSG_UPDATE;

    ret = bsp_pcie_rc_send_msg(&send_msg);
    if (ret) {
        hardtimer_print_error("slice pcie send msg failed:0x%x\n", ret);
        return IRQ_NONE;
    }
    return IRQ_HANDLED;
}

int bsp_slice_sync_init(void)
{
    int ret;
    ret = bsp_pcie_receive_msi_request(PCIE_MSI_ID_SLICE, slice_msi_int_isr, "slice_msg_msi", NULL);
    if (ret) {
        hardtimer_print_error("[AP_SLICE]fail to init msi interrupt. \n");
        return BSP_ERROR;
    }
    hardtimer_print_error("ok.\n");
    return BSP_OK;
}

#ifndef CONFIG_HISI_BALONG_MODEM_MODULE
core_initcall(bsp_slice_sync_init);
#endif
