// SPDX-License-Identifier: GPL-2.0
/*
 * Substitui o driver de "cpu info" do kernel da Amlogic (CONFIG_AMLOGIC_CPU_INFO),
 * que fornece get_meson_cpu_version() e guarda o tipo de CPU informado pelo
 * codec_io (set_cpu_type_from_media). Valores padrao do chip desta caixa, como
 * o meson-gx-socinfo do mainline reporta no boot:
 *   "Amlogic Meson GXL (S905W) Revision 21:d (a4:2)"
 *     major 0x21 (GXL), minor 0xd, pacote 0xa4, misc 0x2
 * O major vem do codec_io (compatible da DT); os outros, de parametros.
 */
#include <linux/module.h>
#include <linux/amlogic/media/registers/cpu_version.h>

static int cpu_type_media;
static int cpu_minor = 0xd;
static int cpu_pack = 0xa4;
static int cpu_misc = 0x2;
module_param(cpu_minor, int, 0444);
module_param(cpu_pack, int, 0444);
module_param(cpu_misc, int, 0444);

void set_cpu_type_from_media(int cpu_id)
{
	cpu_type_media = cpu_id;
}
EXPORT_SYMBOL(set_cpu_type_from_media);

int get_cpu_type_from_media(void)
{
	return cpu_type_media;
}
EXPORT_SYMBOL(get_cpu_type_from_media);

unsigned char get_meson_cpu_version(int level)
{
	switch (level) {
	case MESON_CPU_VERSION_LVL_MAJOR:
		return cpu_type_media ? cpu_type_media : MESON_CPU_MAJOR_ID_GXL;
	case MESON_CPU_VERSION_LVL_MINOR:
		return cpu_minor;
	case MESON_CPU_VERSION_LVL_PACK:
		return cpu_pack;
	case MESON_CPU_VERSION_LVL_MISC:
		return cpu_misc;
	}
	return 0;
}
EXPORT_SYMBOL(get_meson_cpu_version);
