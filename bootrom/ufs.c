#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <bl1_info.h>

#include <exynos9830.h>

#include <pwm_timer.h>

#include <memory.h>

#define REG_INTERRUPT_STATUS            0x20
#define REG_UTP_TRANSFER_REQ_DOOR_BELL  0x58
#define REG_UTP_TRANSFER_REQ_LIST_CLEAR 0x5c
#define REG_UIC_COMMAND                 0x90
#define REG_UIC_COMMAND_ARG_1           0x94
#define REG_UIC_COMMAND_ARG_2           0x98
#define REG_UIC_COMMAND_ARG_3           0x9c

#define UIC_COMMAND_COMPL               (1 << 10)
#define UIC_CMD_DME_GET                 1

static const uintptr_t ufs_bases[] = {
    0x13100000, /* Internal UFS */
    0,          /* Would presumably be SAMSUNG UFS CARD if it existed */
};

uint32_t ufs_read(uint32_t slot, uint32_t tag, uint32_t lun, void *destination, uint32_t lba, uint32_t block_count, uint32_t block_size)
{
    return ((uint32_t(*)(uint32_t, uint32_t, uint32_t, void *, uint32_t, uint32_t, uint32_t))(uintptr_t)readl(PTR_UFS_READ))(slot, tag, lun, destination, lba, block_count, block_size);
}

uint32_t ufs_host_init(void)
{
    return ((uint32_t(*)(void))(uintptr_t)readl(PTR_UFS_HOST_INIT))();
}

uint32_t ufs_link_startup(void)
{
    return ((uint32_t(*)(void))(uintptr_t)readl(PTR_UFS_LINK_STARTUP))();
}

uint32_t ufs_probe_boot_lun(void)
{
    return ((uint32_t(*)(void))(uintptr_t)readl(PTR_UFS_PROBE_BOOT_LUN))();
}

uint32_t ufs_set_pmd(uint32_t tx_mode, uint32_t rx_mode, uint32_t tx_gear, uint32_t rx_gear, uint32_t hs_series)
{
    return ((uint32_t(*)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t))(uintptr_t)readl(PTR_UFS_SET_PMD))(tx_mode, rx_mode, tx_gear, rx_gear, hs_series);
}

void ufs_phy_init(uint32_t lane_count)
{
    ((void(*)(uint32_t))(uintptr_t)readl(PTR_UFS_PHY_INIT))(lane_count);
}

void configure_ufs_phy(uint32_t host)
{
    if (readl(IRAM_BASE + 0x0060) != 0) {
        ufs_phy_init(2);
        return;
    }

    const uintptr_t base = ufs_bases[host];
    uintptr_t pma_base = base + 0x4000;

    writel(0x10, pma_base + 0x10c);

    for (uint32_t lane = 0; lane < 2; lane++) {
        uintptr_t p = pma_base + lane * 0x800;

        writel(0x1b, p + 0x9a4);
        writel(0x20, p + 0xbc0);
        writel(0x40, p + 0xb84);
        writel(0x21, p + 0xbb4);

        writel(0x10, pma_base + 0x18);

        writel(0x04, p + 0xacc);
        writel(0x15, p + 0xadc);
        writel(0x09, p + 0xaec);
        writel(0x00, p + 0x8cc);
        writel(0x1b, p + 0x998);
        writel(0x32, p + 0x99c);
        writel(0x1b, p + 0x9a4);
        writel(0xa0, p + 0x9a8);
        writel(0x13, p + 0x8e0);
        writel(0x01, p + 0x8e8);
        writel(0x01, p + 0x8f4);
        writel(0x13, p + 0x8fc);
        writel(0x3f, p + 0x978);
        writel(0xff, p + 0x97c);
        writel(0x5e, p + 0x9b8);
        writel(0x70, p + 0x9bc);
        writel(0x4e, p + 0x990);
    }

    writel(0x18, pma_base + 0x10c);
    writel(0x00, pma_base + 0x10c);

    delay(MODE_US, 200);
}

uint32_t dme_get(uint32_t host, uint32_t attribute, uint32_t selector)
{
    uintptr_t base = ufs_bases[host];

    writel(UIC_COMMAND_COMPL, base + REG_INTERRUPT_STATUS);

    writel((attribute << 16) | selector, base + REG_UIC_COMMAND_ARG_1);
    writel(UIC_CMD_DME_GET, base + REG_UIC_COMMAND);

    while (!(readl(base + REG_INTERRUPT_STATUS) & UIC_COMMAND_COMPL))
        ;

    writel(UIC_COMMAND_COMPL, base + REG_INTERRUPT_STATUS);

    return readl(base + REG_UIC_COMMAND_ARG_3);
}

void cancel_transfer_slot(uint32_t host, uint32_t slot)
{
    uintptr_t base = ufs_bases[host];
    uint32_t mask = 1 << slot;

    if (readl(base + REG_UTP_TRANSFER_REQ_DOOR_BELL) & mask)
        writel(mask, base + REG_UTP_TRANSFER_REQ_LIST_CLEAR);

    while (readl(base + REG_UTP_TRANSFER_REQ_DOOR_BELL) & mask)
        ;
}

bool prepare_ufs(uint32_t host)
{
    uint32_t mode = dme_get(host, 0x1571, 0); /* PA_PWRMODE */

    if (mode == 0x11) /* FAST */
        return true;

    /* TX mode, RX mode, TX gear, RX gear, HS series */
    if (ufs_set_pmd(1, 1, 1, 1, 2))
        return true;

    /* Recovery */
    for (int attempt = 0; attempt < 3; attempt++) {
        delay(MODE_MS, 10);
        ufs_host_init();
        configure_ufs_phy(host);

        if (!ufs_link_startup())
            continue;

        if (!ufs_probe_boot_lun())
            continue;

        if (attempt == 2 || ufs_set_pmd(1, 1, 1, 1, 2))
            return true;
    }

    return false;
}