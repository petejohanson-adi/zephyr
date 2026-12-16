/*
 * SPDX-FileCopyrightText: Copyright Analog Devices, Inc
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_DRIVERS_USB_UDC_DWC3_ALIF_H
#define ZEPHYR_DRIVERS_USB_UDC_DWC3_ALIF_H

#include <zephyr/drivers/clock_control.h>
#include <zephyr/drivers/regulator.h>
#include <zephyr/sys/barrier.h>

#define ALIF_USB_CTRL2_OFFSET		0xAC
#define ALIF_USB_CTRL2_POR_RESET_MASK	BIT(8)
#define ALIF_CLKCTL_PER_MST_ADDR DT_REG_ADDR_BY_NAME(DT_NODELABEL(clockctrl), clkctl_per_mst)

struct udc_dwc3_alif_data {
};

struct udc_dwc3_alif_clk {
	const struct device *dev;
	uint32_t id;
};

struct udc_dwc3_alif_config {
	uint32_t custom_content;
	const struct udc_dwc3_alif_clk *clocks;
	size_t clocks_len;
	const struct device *usb_phy_reg;
};

int udc_dwc3_alif_preinit(const struct device *const dev)
{
	const struct udc_dwc3_config *const config = dev->config;
	const struct udc_dwc3_alif_config *const quirk_config = config->quirk_config;
	int ret;

	for (size_t i = 0; i < quirk_config->clocks_len; i++) {
		if (!device_is_ready(quirk_config->clocks[i].dev)) {
			return -EINVAL;
		}
		ret = clock_control_on(quirk_config->clocks[i].dev, (clock_control_subsys_t)quirk_config->clocks[i].id);
		if (ret != 0 && ret != -EALREADY) {
			return ret;
		}
	}

	sys_clear_bits(ALIF_CLKCTL_PER_MST_ADDR + ALIF_USB_CTRL2_OFFSET, ALIF_USB_CTRL2_POR_RESET_MASK);

	regulator_enable(quirk_config->usb_phy_reg);

	return 0;
}


#define ALIF_CLOCK(n, prop, i) \
	{ \
		.dev = DEVICE_DT_GET(DT_CLOCKS_CTLR_BY_IDX(n, i)), \
		.id = DT_CLOCKS_CELL_BY_IDX(n, i, clkid), \
	}

#define UDC_DWC3_QUIRK_DEFINE(n)						\
	static const struct udc_dwc3_alif_clk udc_dwc3_quirk_clocks_##n[] = { \
		DT_INST_FOREACH_PROP_ELEM_SEP(n, clocks, ALIF_CLOCK, (,)) \
	}; \
	static const struct udc_dwc3_alif_config udc_dwc3_quirk_config_##n = {	\
		.clocks = udc_dwc3_quirk_clocks_##n, \
		.clocks_len = ARRAY_SIZE(udc_dwc3_quirk_clocks_##n), \
		.usb_phy_reg = DEVICE_DT_GET(DT_NODELABEL(usb_phy_reg)), \
	};									\
	static struct udc_dwc3_alif_data udc_dwc3_quirk_data_##n = {		\
	}; \
	const struct udc_dwc3_quirk_functions udc_dwc3_quirk_functions_##n = { \
		.preinit = udc_dwc3_alif_preinit, \
	};

#endif /* ZEPHYR_DRIVERS_USB_UDC_DWC3_ALIF_H */

