/*
 * SPDX-FileCopyrightText: Copyright Analog Devices, Inc
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_DRIVERS_USB_UDC_DWC3_ALIF_H
#define ZEPHYR_DRIVERS_USB_UDC_DWC3_ALIF_H

#include <zephyr/drivers/regulator.h>
#include <zephyr/kernel.h>

struct dwc3_alif_quirks_data {
	const struct device *regulator;
};

static int dwc3_alif_phy_init(const struct device *dev)
{
	const struct dwc3_alif_quirks_data *data = DEV_CFG(dev)->quirk_data;
	int ret;

	if (!device_is_ready(data->regulator)) {
		return -ENODEV;
	}

	ret = regulator_enable(data->regulator);

	return ret != 0 ? -EIO : 0;
}

static const struct dwc3_vendor_quirks dwc3_alif_quirks = {
	.phy_init = dwc3_alif_phy_init,
};

#define DWC3_ALIF_DWC3_DEFINE_NODE(n)                                           \
	BUILD_ASSERT(DT_NODE_HAS_COMPAT(DT_DRV_INST(n), alif_ensemble_dwc3),    \
		     "ALIF DWC3 needs a alif,ensemble_dwc3");                   \
	static const struct dwc3_alif_quirks_data dwc3_alif_quirks_data_##n = { \
		.regulator = DEVICE_DT_GET(DT_NODELABEL(usb_phy_reg)),          \
	};

#define DWC3_ALIF_DWC3_DEFINE(n)                                                \
	COND_CODE_1(DT_NODE_HAS_COMPAT(DT_DRV_INST(n), alif_ensemble_dwc3),     \
		    (DWC3_ALIF_DWC3_DEFINE_NODE(n)), ())

DT_INST_FOREACH_STATUS_OKAY(DWC3_ALIF_DWC3_DEFINE)

#endif /* ZEPHYR_DRIVERS_USB_UDC_DWC3_ALIF_H */
