// SPDX-License-Identifier: GPL-2.0
/*
 * Faz o papel do media_main.c do common_drivers so para a infraestrutura que
 * o VPU usa, chamando os _init originais na mesma ordem dele.
 */
#include <linux/module.h>
#include <linux/init.h>

int media_configs_system_init(void);
int dmabuf_manage_init(void);
int codec_mm_module_init(void);
int codec_io_init(void);
int vdec_reg_ops_init(void);
int amcanvas_init(void);
int vfm_class_init(void);
int tsync_module_init(void);

void dmabuf_manage_exit(void);
void codec_mm_module_exit(void);
void amcanvas_exit(void);
void vfm_class_exit(void);
void tsync_module_exit(void);

#define chama(f) do { int r = f(); if (r) pr_err("amlmediaw: " #f " = %d\n", r); } while (0)

static int __init amlmediaw_init(void)
{
	chama(media_configs_system_init);
	chama(dmabuf_manage_init);
	chama(codec_mm_module_init);
	chama(codec_io_init);
	chama(vdec_reg_ops_init);
	chama(amcanvas_init);
	chama(vfm_class_init);
	chama(tsync_module_init);
	return 0;
}

static void __exit amlmediaw_exit(void)
{
	tsync_module_exit();
	vfm_class_exit();
	amcanvas_exit();
	codec_mm_module_exit();
	dmabuf_manage_exit();
}

module_init(amlmediaw_init);
module_exit(amlmediaw_exit);
MODULE_LICENSE("GPL");
/* o codec_mm usa dma-buf (no kernel da Amlogic isso fica no media_main.c) */
MODULE_IMPORT_NS("DMA_BUF");
MODULE_DESCRIPTION("Infraestrutura de midia da Amlogic (codec_mm, canvas, vfm, frame_sync) encapsulada");
