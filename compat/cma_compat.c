// SPDX-License-Identifier: GPL-2.0
/*
 * CMA para o codec_mm sem a API interna que o kernel da Amlogic exporta e o
 * mainline nao (cma_get_base/size, dma_alloc/release_from_contiguous,
 * dma_contiguous_default_area). O proprio codec_mm.c traz versoes "para
 * modulo" dessas funcoes, mas com uma struct cma de faixa unica (layout
 * antigo) e sobre cma_alloc, que tambem nao e exportado no 6.18.
 *
 * - dma_contiguous_default_area: o dev_get_cma_area() do mainline e inline e
 *   le essa global; definida aqui, as referencias do modulo ligam nela. Vale
 *   um marcador de "CMA padrao do sistema".
 * - base/tamanho: do marcador, pelo no linux,cma da DT (of_reserved_mem_lookup);
 *   de um CMA proprio do dispositivo, pela struct cma real (mm/cma.h, 6.18).
 * - alocacao: dma_alloc_pages/dma_free_pages (exportadas), que para um
 *   dispositivo sem IOMMU (o decodificador da GXL) tiram paginas contiguas do
 *   CMA do dispositivo ou do padrao.
 */
#include <linux/module.h>
#include <linux/dma-mapping.h>
#include <linux/dma-map-ops.h>
#include <linux/dma-direct.h>
#include <linux/of.h>
#include <linux/of_reserved_mem.h>
#include <linux/cma.h>
#include "cma.h"	/* mm/cma.h da arvore do kernel (ccflags -I$(srctree)/mm) */

static char marcador_cma_padrao;
struct cma *dma_contiguous_default_area = (struct cma *)&marcador_cma_padrao;
/* exportado: o dev_get_cma_area() (inline) dos outros modulos tambem le */
EXPORT_SYMBOL(dma_contiguous_default_area);

static struct reserved_mem *cma_padrao_rmem(void)
{
	static struct reserved_mem *rmem;
	struct device_node *np;

	if (rmem)
		return rmem;
	for_each_compatible_node(np, NULL, "shared-dma-pool") {
		if (of_property_read_bool(np, "linux,cma-default")) {
			rmem = of_reserved_mem_lookup(np);
			of_node_put(np);
			break;
		}
	}
	return rmem;
}

phys_addr_t cma_get_base(const struct cma *cma)
{
	if (cma == (struct cma *)&marcador_cma_padrao) {
		struct reserved_mem *r = cma_padrao_rmem();

		return r ? r->base : 0;
	}
	return cma ? PFN_PHYS(cma->ranges[0].base_pfn) : 0;
}

unsigned long cma_get_size(const struct cma *cma)
{
	if (cma == (struct cma *)&marcador_cma_padrao) {
		struct reserved_mem *r = cma_padrao_rmem();

		return r ? r->size : 0;
	}
	return cma ? cma->count << PAGE_SHIFT : 0;
}

struct page *dma_alloc_from_contiguous(struct device *dev, size_t count,
				       unsigned int align, bool no_warn)
{
	dma_addr_t h;

	return dma_alloc_pages(dev, count << PAGE_SHIFT, &h, DMA_BIDIRECTIONAL,
			       GFP_KERNEL | (no_warn ? __GFP_NOWARN : 0));
}

bool dma_release_from_contiguous(struct device *dev, struct page *pages, int count)
{
	if (!pages)
		return false;
	dma_free_pages(dev, (size_t)count << PAGE_SHIFT, pages,
		       phys_to_dma(dev, page_to_phys(pages)), DMA_BIDIRECTIONAL);
	return true;
}

/* Remendo da Amlogic no CMA (prioridade de tarefas): sem efeito aqui. */
int set_cma_task_priority_level(int level)
{
	return 0;
}

/* Do driver de exibicao da Amlogic (amvideo), que nao existe aqui. */
u32 get_first_pic_coming(void) { return 0; }
EXPORT_SYMBOL(get_first_pic_coming);
u32 get_first_frame_toggled(void) { return 0; }
EXPORT_SYMBOL(get_first_frame_toggled);
void set_video_peek(void) { }
EXPORT_SYMBOL(set_video_peek);

/*
 * Canvas: o registrador DC_CAV_LUT_* (DMC+0x48) e o mesmo que o meson-canvas
 * do mainline ja reservou (a tela usa). O canvas.c da Amlogic e compilado
 * com devm_ioremap_resource -> esta funcao (Kbuild): mapeia sem reservar.
 */
#include <linux/io.h>
void __iomem *amlw_ioremap_sem_reserva(struct device *dev, const struct resource *res)
{
	void __iomem *p = devm_ioremap(dev, res->start, resource_size(res));

	return p ? p : IOMEM_ERR_PTR(-ENOMEM);
}
