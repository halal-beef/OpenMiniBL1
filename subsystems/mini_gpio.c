/*
 * Copyright (c) 2024 Igor Belwon <igor.belwon@mentallysanemainliners.org>
 *
 * Use of this source code is governed by a MIT-style
 * license that can be found in the LICENSE file or at
 * https://opensource.org/licenses/MIT
 *
 */

// Really lazy impl, just works tho.
#include <stdint.h>
#include <stdbool.h>

#include <memory.h>
#include <exynos9830.h>

/* Key GPIOs */
#define GPIO_VOLUP 3
#define GPIO_VOLDOWN 4
#define GPIO_POWER 4

/* Pinctrl banks */
#define BANK_GPA0 0
#define BANK_GPA1 1
#define BANK_GPA2 2

#define DAT_MASK(x)	(0x1 << (x))

#define PULL_MASK(x)	(0xf << ((x) << 2))
#define PULL_MODE(x, v)	((v) << ((x) << 2))

#define CON_MASK(x)	(0xf << ((x) << 2))
#define CON_SFR(x, v)	((v) << ((x) << 2))

/* Pin configurations */
#define GPIO_INPUT	0x0

/* Pull mode */
#define GPIO_PULL_UP	0x3

struct exynos_gpio_bank {
	unsigned int con;
	unsigned int dat;
	unsigned int pull;
	unsigned int drv;
	unsigned int pdn_con;
	unsigned int pdn_pull;
	unsigned char res1[8];
};


void exynos_gpio_set_pull(struct exynos_gpio_bank *bank, int gpio, int mode)
{
	unsigned int value;

	value = readl(&bank->pull);
	value &= ~PULL_MASK(gpio);

	switch (mode) {
	case GPIO_PULL_UP:
		value |= PULL_MODE(gpio, mode);
		break;
	default:
		break;
	}

	writel(value, &bank->pull);
}

void exynos_gpio_cfg_pin(struct exynos_gpio_bank *bank, int gpio, int cfg)
{
	unsigned int value;

	value = readl(&bank->con);
	value &= ~CON_MASK(gpio);
	value |= CON_SFR(gpio, cfg);
	writel(value, &bank->con);
}

unsigned int exynos_gpio_get_value(struct exynos_gpio_bank *bank, int gpio)
{
	unsigned int value;

	value = readl(&bank->dat);
	return !!(value & DAT_MASK(gpio));
}

bool are_both_vol_held(void)
{
    struct exynos_gpio_bank *bank = (struct exynos_gpio_bank *)EXYNOS9830_GPA0CON;

    return (exynos_gpio_get_value(bank, GPIO_VOLUP) == 0 && exynos_gpio_get_value(bank, GPIO_VOLDOWN) == 0);
}

void setup_keys(void)
{
	struct exynos_gpio_bank *bank_volume = (struct exynos_gpio_bank *)EXYNOS9830_GPA0CON;
	struct exynos_gpio_bank *bank_power = (struct exynos_gpio_bank *)EXYNOS9830_GPA2CON;

	/* Setup pullups */
	exynos_gpio_set_pull(bank_volume, GPIO_VOLUP, GPIO_PULL_UP);
	exynos_gpio_set_pull(bank_volume, GPIO_VOLDOWN, GPIO_PULL_UP);
	exynos_gpio_set_pull(bank_power, GPIO_POWER, GPIO_PULL_UP);

	/* Pins are buttons, so input. */
	exynos_gpio_cfg_pin(bank_volume, GPIO_VOLUP, GPIO_INPUT);
	exynos_gpio_cfg_pin(bank_volume, GPIO_VOLDOWN, GPIO_INPUT);
	exynos_gpio_cfg_pin(bank_power, GPIO_POWER, GPIO_INPUT);
}