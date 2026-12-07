// SPDX-License-Identifier: GPL-2.0
/*
 * video_ucode.bin embedded no firmware.ko (build com UCODE=/caminho), como o
 * firmware do Wi-Fi no ssvwrap. O firmware_drv.c do fabricante (intocado) e
 * compilado com request_firmware/release_firmware apontando para ca:
 *
 *  - o arquivo em /lib/firmware sempre tem prioridade;
 *  - se nao existe e o nome e video_ucode.bin, entra a copia embutida
 *    (zstd, descomprimida com o zstd do proprio kernel);
 *  - embedded=0 desliga a reserva.
 */
#include <linux/module.h>
#include <linux/firmware.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/string.h>
#include <linux/zstd.h>
#include "ucode/tamanho.h"	/* gerado pelo Makefile: AMLW_UCODE_TAM */

extern const u8 amlw_ucode_ini[], amlw_ucode_fim[];

static bool embedded = true;
module_param(embedded, bool, 0444);
MODULE_PARM_DESC(embedded, "Use the embedded video_ucode.bin when the file does not exist. Default: yes");

static bool nosso(const struct firmware *fw)
{
	return fw && !fw->priv && fw->data && is_vmalloc_addr(fw->data) &&
	       fw->size == AMLW_UCODE_TAM;
}

int amlw_request_firmware(const struct firmware **fw, const char *nome,
			  struct device *dev)
{
	const char *b = strrchr(nome, '/');
	struct firmware *f;
	size_t ws_tam, r;
	zstd_dctx *dctx;
	void *ws;
	u8 *out;
	int ret;

	ret = firmware_request_nowarn(fw, nome, dev);
	b = b ? b + 1 : nome;
	if (!ret || !embedded || strcmp(b, "video_ucode.bin"))
		return ret;

	f = kzalloc(sizeof(*f), GFP_KERNEL);
	out = vmalloc(AMLW_UCODE_TAM);
	ws_tam = zstd_dctx_workspace_bound();
	ws = vmalloc(ws_tam);
	dctx = ws ? zstd_init_dctx(ws, ws_tam) : NULL;
	if (!f || !out || !dctx)
		goto falha;
	r = zstd_decompress_dctx(dctx, out, AMLW_UCODE_TAM, amlw_ucode_ini,
				 amlw_ucode_fim - amlw_ucode_ini);
	if (zstd_is_error(r) || r != AMLW_UCODE_TAM) {
		pr_err("embedded video_ucode.bin: failed to decompress\n");
		goto falha;
	}
	vfree(ws);
	f->data = out;
	f->size = AMLW_UCODE_TAM;
	*fw = f;
	pr_info("video_ucode.bin: using the embedded copy (%u bytes)\n", AMLW_UCODE_TAM);
	return 0;
falha:
	vfree(ws);
	vfree(out);
	kfree(f);
	return ret;
}

void amlw_release_firmware(const struct firmware *fw)
{
	if (nosso(fw)) {
		vfree(fw->data);
		kfree(fw);
		return;
	}
	release_firmware(fw);
}
