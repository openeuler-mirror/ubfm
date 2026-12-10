// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2026 Huawei Technologies Co., Ltd. All Rights Reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; version 2.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <linux/types.h>
#include <linux/errno.h>

#include "uop_log.h"
#include "fpga_adapter_kern.h"

static int read_back_val_by_api(u32 devid, u32 *val)
{
	u32 socket_id = uop_fpga_get_socket_id(devid);
	union fpga_back_reg back_val = {0};
	rx_proc proc = {0};
	u32 ret = 0;

	ret = starry_drv_fpga_ucmi_get_rx_proc(DRV_INST_ID_SELF, socket_id, &proc);
	if (ret != 0) {
		uop_err("Get rx_proc failed. (devid=%u, socket_id=%u)\n", devid, socket_id);
		return -EIO;
	}

	back_val.ovfl_flag = proc.ind_fifo_ovwl_flag;
	back_val.fifo_cnt = proc.ind_fifo_debug_cnt;
	*val = back_val.val;
	return 0;
}

static int cfg_win_4m_by_api(u32 devid, u32 win_4m_id, u32 value)
{
	u32 socket_id = uop_fpga_get_socket_id(devid);
	u32 ret = 0;

	ret = starry_drv_ucmi_4m_win_config(DRV_INST_ID_SELF, socket_id, win_4m_id, value);
	if (ret != 0) {
		uop_err("Cfg win 4m failed. (devid=%u, socket_id=%u, win_4m_id=%u)\n", devid, socket_id, win_4m_id);
		return -EIO;
	}
	return 0;
}

static void fpga_int_reg_to_msi_int_reg(msi_int_reg *msi_reg, const fpga_int_reg *fpga_reg)
{
	msi_reg->msgq_int = fpga_reg->int_unions.int_bit.msgq_int;
	msi_reg->abnormal_int = fpga_reg->int_unions.int_bit.abnormal_int;
	msi_reg->ras_int = fpga_reg->int_unions.int_bit.ras_int;
	msi_reg->ctrlq_int = (((u64)fpga_reg->ctrlq_int_high32 & FPGA_CTRLQ_INT_HIGH_MASK) << FPGA_CTRLQ_INT_SHIFT) | fpga_reg->ctrlq_int_low32;
}

static void msi_int_reg_to_fpga_int_reg(msi_int_reg msi_reg, fpga_int_reg *fpga_reg)
{
	fpga_reg->ctrlq_int_low32 = (unsigned int)(msi_reg.ctrlq_int & FPGA_CTRLQ_INT_LOW_MASK);
	fpga_reg->ctrlq_int_high32 = (unsigned int)((msi_reg.ctrlq_int >> FPGA_CTRLQ_INT_SHIFT) & FPGA_CTRLQ_INT_HIGH_MASK);
	fpga_reg->int_unions.int_bit.msgq_int = msi_reg.msgq_int;
	fpga_reg->int_unions.int_bit.abnormal_int = msi_reg.abnormal_int;
	fpga_reg->int_unions.int_bit.ras_int = msi_reg.ras_int;
}

static int read_irq_status_by_api(u32 devid, u32 die_id, msi_int_reg *status)
{
	u32 socket_id = uop_fpga_get_socket_id(devid);
	fpga_int_reg reg = {0};
	u32 ret = 0;

	ret = starry_drv_fpga_ucmi_int_status_read(DRV_INST_ID_SELF, socket_id, die_id, &reg);
	if (ret != 0) {
		uop_err("Read int status failed. (devid=%u, die_id=%u)\n", devid, die_id);
		return -EIO;
	}

	fpga_int_reg_to_msi_int_reg(status, &reg);
	return 0;
}

static int write_irq_status_by_api(u32 devid, u32 die_id, msi_int_reg status)
{
	u32 socket_id = uop_fpga_get_socket_id(devid);
	fpga_int_reg reg = {0};
	u32 ret = 0;

	msi_int_reg_to_fpga_int_reg(status, &reg);
	ret = starry_drv_fpga_ucmi_int_status_write(DRV_INST_ID_SELF, socket_id, die_id, reg);
	if (ret != 0) {
		uop_err("Write int status failed. (devid=%u, die_id=%u)\n", devid, die_id);
		return -EIO;
	}
	return 0;
}

static int read_irq_mask_by_api(u32 devid, u32 die_id, msi_int_reg *mask)
{
	u32 socket_id = uop_fpga_get_socket_id(devid);
	fpga_int_reg reg = {0};
	u32 ret = 0;

	ret = starry_drv_fpga_ucmi_int_mask_read(DRV_INST_ID_SELF, socket_id, die_id, &reg);
	if (ret != 0) {
		uop_err("Read int mask failed. (devid=%u, die_id=%u)\n", devid, die_id);
		return -EIO;
	}

	fpga_int_reg_to_msi_int_reg(mask, &reg);
	return 0;
}

static int write_irq_mask_by_api(u32 devid, u32 die_id, msi_int_reg mask)
{
	u32 socket_id = uop_fpga_get_socket_id(devid);
	fpga_int_reg reg = {0};
	u32 ret = 0;

	msi_int_reg_to_fpga_int_reg(mask, &reg);
	ret = starry_drv_fpga_ucmi_int_mask_write(DRV_INST_ID_SELF, socket_id, die_id, reg);
	if (ret != 0) {
		uop_err("Write int mask failed. (devid=%u, die_id=%u)\n", devid, die_id);
		return -EIO;
	}
	return 0;
}

const struct fpga_ops g_api_ops = {
	.read_back_val = read_back_val_by_api,
	.cfg_win_4m = cfg_win_4m_by_api,
	.read_irq_status = read_irq_status_by_api,
	.write_irq_status = write_irq_status_by_api,
	.read_irq_mask = read_irq_mask_by_api,
	.write_irq_mask = write_irq_mask_by_api,
};

const struct fpga_ops *fpga_ops_get_g_api_ops(void)
{
	return &g_api_ops;
}
