// SPDX-License-Identifier: GPL-2.0
/*
 * Allwinner T536 SoC pinctrl driver.
 *
 * Copyright (C) 2026 qianfan Zhao <qianfanguijin@163.com>
 * Based on the A523 pinctrl driver:
 *     Copyright (C) 2023 Arm Ltd.
 */

#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/pinctrl/pinctrl.h>

#include "pinctrl-sunxi.h"

static const u8 t536_nr_bank_pins[SUNXI_PINCTRL_MAX_BANKS] =
/*	  PA  PB  PC  PD  PE  PF  PG  PH  PI  PJ  PK */
	{ 10, 15, 17, 24, 18,  7, 15, 16, 17, 32, 24 };

static const unsigned int t536_irq_bank_map[] = {
	   0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10
};

static const u8 t536_irq_bank_muxes[SUNXI_PINCTRL_MAX_BANKS] =
/*	  PA  PB  PC  PD  PE  PF  PG  PH  PI  PJ  PK */
	{ 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14};

static struct sunxi_pinctrl_desc t536_pinctrl_data = {
	.irq_banks = ARRAY_SIZE(t536_irq_bank_map),
	.irq_bank_map = t536_irq_bank_map,
	/* when reading a gpio which configurated as irq, we don't need
	 * switch mux to INPUT mode first.
	 */
	.irq_read_needs_mux = false,
	.io_bias_cfg_variant = BIAS_VOLTAGE_NONE,
};

/* The gpio registers are not started at zero, a bunch of misc
 * registers located at the beginning:
 *
 * MISC:    0x000
 * PA_CFG0: 0x080
 * PB_CFG0: 0x100
 * PC_CFG0: 0x180
 */
#define T536_PA_REG_START		0x80
#define T536_GPIO_BANK_SIZE		0x80
#define T536_PA_REG_OFFSET(offset)	((offset) - T536_PA_REG_START)

static inline u32 t536_bank_reg_base(u32 hw_bank)
{
	return T536_PA_REG_START + hw_bank * T536_GPIO_BANK_SIZE;
}

static u32 t536_get_bank_base_reg(const struct sunxi_pinctrl_ops *ops, u32 pin)
{
	return t536_bank_reg_base(pin / PINS_PER_BANK);
}

static u32 t536_get_irq_cfg0(const struct sunxi_pinctrl_ops *ops, u8 hw_bank)
{
	return t536_bank_reg_base(hw_bank) + T536_PA_REG_OFFSET(0xC0);
}

static u32 t536_get_irq_ctrl(const struct sunxi_pinctrl_ops *ops, u8 hw_bank)
{
	return t536_bank_reg_base(hw_bank) + T536_PA_REG_OFFSET(0xD0);
}

static u32 t536_get_irq_deb(const struct sunxi_pinctrl_ops *ops, u8 hw_bank)
{
	return t536_bank_reg_base(hw_bank) + T536_PA_REG_OFFSET(0xD8);
}

static u32 t536_get_irq_status(const struct sunxi_pinctrl_ops *ops, u8 hw_bank)
{
	return t536_bank_reg_base(hw_bank) + T536_PA_REG_OFFSET(0xD4);
}

static const struct sunxi_pinctrl_ops t536_pinctrl_ops = {
	.io_disable_mux		= 7,

	.bank_mem_size		= T536_GPIO_BANK_SIZE,
	.pull_regs_offset	= T536_PA_REG_OFFSET(0xB0),
	.data_regs_offset	= T536_PA_REG_OFFSET(0x90),
	.dlevel_regs_offset	= T536_PA_REG_OFFSET(0xA0),
	.dlevel_field_width	= 2, /* 2bits, total 4 levels */

	.get_bank_base		= t536_get_bank_base_reg,

	.get_irq_cfg0		= t536_get_irq_cfg0,
	.get_irq_ctrl		= t536_get_irq_ctrl,
	.get_irq_debounce	= t536_get_irq_deb,
	.get_irq_status		= t536_get_irq_status,
};

static int t536_pinctrl_probe(struct platform_device *pdev)
{
	return sunxi_pinctrl_dt_table_init_ops(pdev, t536_nr_bank_pins,
					       t536_irq_bank_muxes,
					       &t536_pinctrl_data,
					       &t536_pinctrl_ops);
}

static const struct of_device_id t536_pinctrl_match[] = {
	{ .compatible = "allwinner,sun55i-t536-pinctrl", },
	{}
};

static struct platform_driver t536_pinctrl_driver = {
	.probe	= t536_pinctrl_probe,
	.driver	= {
		.name		= "sun55i-t536-pinctrl",
		.of_match_table	= t536_pinctrl_match,
	},
};
builtin_platform_driver(t536_pinctrl_driver);
