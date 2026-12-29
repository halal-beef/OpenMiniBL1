#include <stdint.h>

#include <math.h>

#include <bootrom_funcs.h>

#include <bl1_info.h>

#include <epbl_info.h>
#include <epbl_checks.h>

#include <ufs.h>

#include <exynos9830.h>

#include <memory.h>

void detect_and_patch_decrypted_epbl(void)
{
	if(readl(get_epbl_load_address() + 0x002C) == 0xD503201F)
	{
		uint32_t ebre_marker_loc = 0;

		usb_send("OpenMiniBL1 - Decrypted EPBL detected, patching decryption status flags");
		usb_send("OpenMiniBL1 - Searching for EBRE marker...");

		ebre_marker_loc = SEARCH_PATTERN_ARM(get_epbl_load_address(),
											 get_epbl_load_address() + get_epbl_size(),
											 0x45524245, 0);

		if(ebre_marker_loc)
		{
			usb_send("OpenMiniBL1 - Found EBRE marker, setting decryption flags");
			writel(0x53554343, ebre_marker_loc - 0x0008);
			writel(readl(ebre_marker_loc + 0x0008) & 0xFFFF0000, ebre_marker_loc + 0x0008);
			usb_send("OpenMiniBL1 - Decryption flags set.");
		}
		else
		{
			usb_send("OpenMiniBL1 - Failed to find EBRE marker, continuing boot, if flags aren't set already, expect failed boot.");
		}
	}
}

bool load_epbl_usb(void)
{
	bool ret;

	store_rtc_time_difference(TIME_EPBL_LOAD_START);
	set_status_bit(1, EPBL_USB_LOAD_START);
	usb_send("Ready to rx EPBL");

	ret = (bool)usb_receive(get_epbl_load_address(), 0x02071000 - get_epbl_load_address());
	if(ret)
	{
		usb_send("EPBL rx done");
		ret = epbl_head_check();
		if(!ret)
			usb_send("EPBL Header fail");
		else
			usb_send("EPBL Header pass");
	}
	else
	{
		usb_send("EPBL rx fail");
		ret = 0;
	}
	
	store_rtc_time_difference(TIME_EPBL_LOAD_END);

	if(ret)
		set_status_bit(0, BL1_LOAD_EPBL_SUCCESS);

	return ret;
}

bool load_epbl_ufs(uint32_t host)
{
    uint8_t *destination = (uint8_t *)(uintptr_t)get_epbl_load_address();

    uint32_t first_lba = CEIL_DIV(get_bl1_size(), UFS_BLOCK_SIZE);
    bool header_valid = false;

    if (!prepare_ufs(host))
        return false;

	store_rtc_time_difference(TIME_EPBL_LOAD_START);
	set_status_bit(1, EPBL_UFS_LOAD_START);

    for (int attempt = 0; attempt < 3; attempt++) {
        if (ufs_read(0, 0, UFS_BOOT_LUN, destination, first_lba, 1, UFS_BLOCK_SIZE)) {
            if (epbl_head_check()) {
                header_valid = true;
                break;
            }
        } else if (attempt != 2) {
            cancel_transfer_slot(host, 0);
        }
    }

    if (!header_valid)
        return false;

    uint32_t body_blocks = CEIL_DIV(get_epbl_size(), UFS_BLOCK_SIZE) - 1;
    uint32_t tag = 1;
    bool success = false;

    for (int attempt = 0; attempt < 3; attempt++) {
        uint32_t done = 0;
        success = true;

        do {
            uint32_t count = MIN(5, body_blocks - done);

            if (!ufs_read(0, tag, UFS_BOOT_LUN, destination + (1 + done) * UFS_BLOCK_SIZE, first_lba + 1 + done, count, UFS_BLOCK_SIZE)) {
                success = false;

                if (attempt != 2)
                    cancel_transfer_slot(host, 0);

                break;
            }

            tag++;
            done += count;
        } while (done < body_blocks);

        if (success)
            break;
    }

	store_rtc_time_difference(TIME_EPBL_LOAD_END);

	if(success)
		set_status_bit(0, BL1_LOAD_EPBL_SUCCESS);

    return success;
}

void jump_to_epbl(void)
{
	((void(*)(void))(uintptr_t)(get_epbl_load_address() + 0x0010))();
}
