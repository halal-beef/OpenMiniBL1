#include <stdint.h>
#include <stdbool.h>

#include <bootrom_funcs.h>
#include <pwm_timer.h>

#include <epbl_checks.h>
#include <epbl_info.h>
#include <epbl_loader.h>

#include <exynos9830.h>

#include <pmu.h>
#include <mini_gpio.h>

#include <memory.h>

int main(void)
{
	bool ret = false;

	setup_keys();

	writel(readl(0x02020070) & ~(1 << 2), 0x02020070);

	if(!are_both_vol_held() && (readl(EXYNOS9830_POWER_BASE + 0x0990) == 1))
		jump_to_epbl();

	usb_send("OpenMiniBL1 - Started");

	set_ps_hold();
	set_epbl_load_address();

	delay(MODE_MS, 100);
	if(are_both_vol_held())
	{
		writel(0xCB000412, IRAM_BOOT_DEVICE);
		usb_context_init();
		usb_reinit(USB_STRUCT_ADDR, USB_DELAY, USB_SPEED_HIGHSPEED);
		usb_send("OpenMiniBL1 - Both volume buttons held, forcing USB boot");
	}

	if (get_boot_device() == 1)
		ret = load_epbl_ufs(0);
	else if (get_boot_device() == 4)
		ret = load_epbl_usb();
	else
		usb_send("OpenMiniBL1 - Unknown boot device, aborting");

	ret = verify_epbl_signature_and_rp_cnt(is_secure_boot());
	if(!ret)
		while(1);

	detect_and_patch_decrypted_epbl();

	set_status_bit(0, BL1_END);
	jump_to_epbl();

	return -1;
}
