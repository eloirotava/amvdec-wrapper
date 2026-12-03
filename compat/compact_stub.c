// SPDX-License-Identifier: GPL-2.0
/*
 * Substitui o codec_mm_compact.c da Amlogic, que mexe por dentro da
 * struct cma de faixa unica (cma->bitmap/base_pfn); no 6.18 o CMA tem varias
 * faixas (cma->ranges[]). A compactacao e uma otimizacao: sem ela o codec_mm
 * aloca pelo cma_alloc normal. O lock continua sendo um mutex de verdade.
 */
#include <linux/mutex.h>
#include <linux/types.h>

static DEFINE_MUTEX(compact_lock);

void range_conflict_check_wait(void *handle, size_t page_count, unsigned int align) { }
void codec_mm_compaction_init(void *data) { }
void codec_mm_compaction_start(int rounds) { }
void codec_mm_compaction_stop(void) { }
void codec_mm_pagemap_done_signal(void) { }

int codec_mm_compact_trylock(void)
{
	return mutex_trylock(&compact_lock);
}

void codec_mm_compact_lock(void)
{
	mutex_lock(&compact_lock);
}

void codec_mm_compact_unlock(void)
{
	mutex_unlock(&compact_lock);
}
