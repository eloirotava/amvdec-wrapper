// SPDX-License-Identifier: GPL-2.0
/*
 * set_vsync_pts_inc_mode (amvideo, exibicao da Amlogic): o media_modules e
 * compilado com CONFIG_AMLOGIC_MEDIA_VIDEO e chama a funcao; na infra, sem
 * essa opcao, o amstream.h traz uma versao static inline. Por isso fica num
 * arquivo sem headers da Amlogic.
 */
#include <linux/module.h>

void set_vsync_pts_inc_mode(int inc);
void set_vsync_pts_inc_mode(int inc) { }
EXPORT_SYMBOL(set_vsync_pts_inc_mode);
