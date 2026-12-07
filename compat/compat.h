/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Camada de compatibilidade do amvdec-wrapper: incluida a forca nos .c da
 * Amlogic (vendor/, intocado) para compilar num kernel atual (6.18 meson64).
 */
#ifndef AMLW_COMPAT_H
#define AMLW_COMPAT_H

#include <linux/version.h>
#include <linux/kconfig.h>
#include <linux/types.h>
#include <linux/timer.h>

/* 6.15: del_timer* virou timer_delete*. */
#define del_timer_sync(t) timer_delete_sync(t)
#define del_timer(t) timer_delete(t)

/*
 * O codec_mm_common.h (e outros) usam MESON_CPU_MAJOR_ID_* sem incluir o
 * header; no kernel da Amlogic ele ja vinha de outro include. Aqui vem antes.
 */
#include <linux/amlogic/media/registers/cpu_version.h>

/*
 * __module_param: macro do kernel da Amlogic (fora do common_drivers) para
 * parametros so de debug. Na configuracao de producao nao expande para nada:
 * o tsync_pcr.c do fabricante a usa com variaveis que nem existem.
 */
#include <linux/moduleparam.h>
#define __module_param(name, type, perm)

/* 6.13: MODULE_IMPORT_NS recebe string. */
#define MINIDUMP "MINIDUMP"
#define DMA_BUF "DMA_BUF"

/*
 * Heaps de dma-buf "por nome" (dma_heap_find/get_dev/put) sao do kernel
 * Android (GKI), nao do mainline. So o rastreador de buffers do codec_mm
 * (codec_mm_track.c, estatistica de debug) usa: "heap nao encontrado", que o
 * proprio codigo ja trata.
 */
struct dma_heap;
static inline struct dma_heap *dma_heap_find(const char *name) { return NULL; }
static inline struct device *dma_heap_get_dev(struct dma_heap *h) { return NULL; }
static inline void dma_heap_put(struct dma_heap *h) { }

/*
 * 6.13: task_lookup_next_fdget_rcu saiu (o substituto, fget_task_next, pega
 * referencia, e o codigo antigo nao solta). So o rastreador de buffers usa:
 * "nenhum arquivo", sem vazar referencia.
 */
struct task_struct;
struct file;
static inline struct file *task_lookup_next_fdget_rcu(struct task_struct *t, unsigned int *fd)
{
	return NULL;
}

/* 6.13: namespace do VFS tambem virou string. */
#define VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver \
	"VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver"

/* 6.13: ida_simple_* sairam; equivalentes atuais. */
#include <linux/idr.h>
#define ida_simple_get(ida, start, end, gfp) \
	ida_alloc_range(ida, start, (end) ? (end) - 1 : INT_MAX, gfp)
#define ida_simple_remove(ida, id) ida_free(ida, id)

/*
 * 6.18: v4l2_fh_add/del recebem o struct file. As chamadas do amvdec_ports
 * estao no open/release, com "file" no escopo.
 */
#include <media/v4l2-fh.h>
#define v4l2_fh_add(fh) v4l2_fh_add(fh, file)
#define v4l2_fh_del(fh) v4l2_fh_del(fh, file)

/*
 * dma_heap_buffer_alloc (Android/GKI): so no caminho de buffers UVM da
 * Amlogic, que comeca com dma_heap_find (acima, "nao encontrado").
 */
#include <linux/err.h>
#include <uapi/linux/dma-heap.h>
struct dma_buf;
static inline struct dma_buf *dma_heap_buffer_alloc(struct dma_heap *heap, size_t len,
						    u32 fd_flags, u64 heap_flags)
{
	return ERR_PTR(-ENODEV);
}

/*
 * sched_setscheduler* nao sao exportados (5.9+). O media_modules so os usa
 * para por threads em SCHED_FIFO, que e o que sched_set_fifo faz.
 */
#include <linux/sched.h>
#define sched_setscheduler(p, pol, prm) ({ sched_set_fifo(p); 0; })
#define sched_setscheduler_nocheck(p, pol, prm) ({ sched_set_fifo(p); 0; })

/* memblock_end_of_DRAM nao e exportado; a RAM da GXL comeca em 0 (debug). */
#include <linux/mm.h>
#include <linux/memblock.h>
#define memblock_end_of_DRAM() ((phys_addr_t)totalram_pages() << PAGE_SHIFT)


/*
 * 7.3: strncpy() saiu do kernel. O codigo da Amlogic ainda usa; aqui vai uma
 * copia com a semantica de sempre (copia ate n, completa com zeros).
 */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(7, 3, 0)
static inline char *amlw_strncpy(char *dst, const char *src, __kernel_size_t n)
{
	char *d = dst;

	while (n && *src) {
		*d++ = *src++;
		n--;
	}
	while (n--)
		*d++ = '\0';
	return dst;
}
#define strncpy(d, s, n) amlw_strncpy(d, s, n)
#endif


/*
 * 7.3: struct dma_fence trocou 'lock' por uma union extern_lock/inline_lock;
 * o ponteiro certo vem de dma_fence_spinlock(). Usado pelo patch media-0007.
 */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(7, 3, 0)
#define AMLW_FENCE_LOCK(f) dma_fence_spinlock(f)
#else
#define AMLW_FENCE_LOCK(f) ((f)->lock)
#endif

#endif /* AMLW_COMPAT_H */
