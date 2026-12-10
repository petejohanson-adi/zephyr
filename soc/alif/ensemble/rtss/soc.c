/*
 * Copyright (c) 2025 Alif Semiconductor
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/cache.h>
#include <zephyr/devicetree.h>

#define ITGU_BASE		(0xE001E500UL)
#define DTGU_BASE		(0xE001E600UL)

#define TGU_CTRL_OFFSET		(0x0)
#define TGU_CFG_OFFSET		(0x4)
#define TGU_LUT_OFFSET(n)	(0x10 + 4 * n)

#define TGU_CFG_BLKSZ_MASK	GENMASK(3, 0)

/* Security Attribution Unit */
#define SAU_BASE		(SCS_BASE +  0x0DD0UL)

/* SAU Control Register Definitions */
#define SAU_CTRL_OFFSET		(0x00)
#define SAU_CTRL_ENABLE		BIT(0)

/* SAU Region Number Register Definitions */
#define SAU_RNR_OFFSET		(0x08)

/* SAU Region Base Address Register Definitions */
#define SAU_RBAR_OFFSET		(0x0C)
#define SAU_RBAR_BADDR_MASK	GENMASK(31, 5)

/* SAU Region Limit Address Register Definitions */
#define SAU_RLAR_OFFSET		(0x10)
#define SAU_RLAR_ENABLE		BIT(0)

#define SAU_RLAR_LADDR_MASK	GENMASK(31, 5)

enum tcm_type {
	TCM_UNKNOWN,
	ITCM,
	DTCM,
};

struct tgu_region {
	uint32_t start;
	uint32_t end;
	enum tcm_type type;
};

#define TGU_REGION_TYPE(n) \
	COND_CODE_1(DT_NODE_HAS_COMPAT(n, arm_itcm), (ITCM), ( \
		COND_CODE_1(DT_NODE_HAS_COMPAT(n, arm_dtcm), (DTCM), (TCM_UNKNOWN)\
				)))

#define TGU_REGION_DETAILS(n) \
	IF_ENABLED(UTIL_BOOL(DT_PROP(n, zephyr_memory_attrs) & DT_MEM_DMA), \
		({ .start = DT_REG_ADDR(n), .end = DT_REG_ADDR(n) + DT_REG_SIZE(n) , .type = TGU_REGION_TYPE(n)},))

static const struct tgu_region tgu_regions[] = {
	DT_FOREACH_STATUS_OKAY(zephyr_memory_region, TGU_REGION_DETAILS)
};

void soc_reset_hook(void)
{
	sys_cache_instr_enable();
	sys_cache_data_enable();
}

static void sau_setup(void)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(tgu_regions); i++) {
		const struct tgu_region *reg = &tgu_regions[i];

		sys_write32(i, SAU_BASE + SAU_RNR_OFFSET);
		sys_write32(reg->start & SAU_RBAR_BADDR_MASK,
			    SAU_BASE + SAU_RBAR_OFFSET);
		sys_write32(((reg->end - 1) & SAU_RLAR_LADDR_MASK) | SAU_RLAR_ENABLE,
			    SAU_BASE + SAU_RLAR_OFFSET);

	}
	sys_set_bits(SAU_BASE + SAU_CTRL_OFFSET, SAU_CTRL_ENABLE);
}


/* DTCM_BASE and ITCM_BASE defines denote memory regions that might be
 * offset in the actual TCM - we need to refer to the actual physical base.
 */
#define ITCM_PHYSICAL_BASE 0x00000000
#define DTCM_PHYSICAL_BASE 0x20000000

static void tgu_setup(void)
{
	uint32_t start_block, end_block, start_lut, end_lut;
	uint32_t start_offset, end_offset, lut_val_l, lut_val_h;
	uint32_t tgu_base, hw_base, itcm_blksize, dtcm_blksize, blksize;
	uint32_t i;

	/* Find out the TGU block size for ITCM */
	blksize = sys_read32(ITGU_BASE + TGU_CFG_OFFSET) & TGU_CFG_BLKSZ_MASK;
	/* ITCM blksize is 2^(blksize + 5)*/
	itcm_blksize = 1 << (blksize + 5);

	/* Find out the TGU block size for DTCM */
	blksize = sys_read32(DTGU_BASE + TGU_CFG_OFFSET) & TGU_CFG_BLKSZ_MASK;
	/* DTCM block size is 2^(blksize + 5) */
	dtcm_blksize = 1 << (blksize + 5);

	for (i = 0; i < ARRAY_SIZE(tgu_regions); i++) {
		const struct tgu_region *reg = &tgu_regions[i];

		switch(reg->type) {
			case DTCM:
				hw_base = DTCM_PHYSICAL_BASE;
				blksize = dtcm_blksize;
				tgu_base = DTGU_BASE;
				break;
			case ITCM:
				hw_base = ITCM_PHYSICAL_BASE;
				blksize = itcm_blksize;
				tgu_base = ITGU_BASE;
				break;
			default:
				continue;
		};

		start_block =  (reg->start - hw_base) / blksize;
		end_block = (reg->end - hw_base) / blksize;

		start_lut = start_block / 32;
		end_lut = end_block / 32;

		start_offset = start_block % 32;
		end_offset = end_block % 32;

		if (start_lut == end_lut) {
			/* same LUT register */
			lut_val_l = GENMASK(end_offset, start_offset);
			sys_set_bits(tgu_base + TGU_LUT_OFFSET(start_lut), lut_val_l);
		} else {
			/* the range spans multiple LUT registers */
			lut_val_l = GENMASK(31, start_offset);
			lut_val_h = GENMASK(end_offset, 0);

			/* Write into the first LUT register */
			sys_set_bits(tgu_base + TGU_LUT_OFFSET(start_lut), lut_val_l);

			/* Now write to all the intermediate LUT registers */
			while (start_lut != (end_lut - 1)) {
				start_lut++;
				sys_set_bits(tgu_base + TGU_LUT_OFFSET(start_lut), 0xFFFFFFFFU);
			}

			/* Write into the last LUT register*/
			sys_set_bits(tgu_base + TGU_LUT_OFFSET(end_lut), lut_val_h);
		}
	}
}

void soc_early_init_hook(void)
{
	sau_setup();
	tgu_setup();
}
