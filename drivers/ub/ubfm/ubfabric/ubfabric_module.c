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
#include <linux/init.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/mm.h>

#include "feature_loader.h"
#include "ulog.h"

#define MAMI_PROC_TOP_NAME	"mami"

static struct proc_dir_entry *mami_top_entry;

/*
 * Guard against a module built for a different kernel page size (e.g. 64K-page
 * build loaded on a 4K-page kernel). Such a mismatch makes kmalloc_trace() use
 * the build-time KMALLOC_* constants to index kmalloc_caches[][], running off
 * the end of the array and dereferencing garbage as a kmem_cache pointer (e.g.
 * the "DQUOT" string seen in field reports). The kernel's vermagic page-size
 * tag should reject the load earlier, but if that check is bypassed (forced
 * load or a mis-built package) we refuse to init here instead of crashing
 * inside slab.
 *
 * si_meminfo() is an out-of-line EXPORT_SYMBOL compiled in the kernel image,
 * so si.mem_unit carries the running kernel's PAGE_SIZE. The module's PAGE_SIZE
 * macro is frozen at build time. Comparing the two detects a cross-page-size
 * load without touching slab.
 */
static int __init ubfabric_check_page_size(void)
{
	struct sysinfo si;

	si_meminfo(&si);
	if (si.mem_unit != PAGE_SIZE) {
		mami_err("ubfabric", "page size mismatch, refusing to load. "
			"(built=%lu;runtime=%u) Install the package matching the kernel page size.\n",
			(unsigned long)PAGE_SIZE, si.mem_unit);
		return -EINVAL;
	}
	return 0;
}

static void mami_proc_fs_init(void)
{
	mami_top_entry = proc_mkdir(MAMI_PROC_TOP_NAME, NULL);
}

static void mami_proc_fs_uninit(void)
{
	if (mami_top_entry != NULL) {
		remove_proc_subtree(MAMI_PROC_TOP_NAME, NULL);
		mami_top_entry = NULL;
	}
}

int __init ubfabric_init_module(void)
{
	int ret;

	ret = ubfabric_check_page_size();
	if (ret != 0) {
		return ret;
	}

	mami_proc_fs_init();

	/*  0: ucd
	 *	1: ures
	 *	2: udm
	 *	3: ued
	 *	3: uop
	 */
	ret = module_feature_auto_init();
	if (ret != 0) {
		mami_proc_fs_uninit();
		return ret;
	}

	return 0;
}

void __exit ubfabric_exit_module(void)
{
	module_feature_auto_uninit();
	mami_proc_fs_uninit();
}

module_init(ubfabric_init_module);
module_exit(ubfabric_exit_module);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Huawei Tech. Co., Ltd.");
MODULE_DESCRIPTION("UBFABRIC");

