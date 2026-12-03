// SPDX-License-Identifier: GPL-2.0
/*
 * Funcoes de outros subsistemas do kernel da Amlogic que o media_modules
 * chama e que nao existem aqui. Nenhum deles e necessario para decodificar
 * pela interface V4L2: cada stub responde "nao disponivel" do jeito que o
 * proprio codigo do fabricante ja trata.
 *   - DI (desentrelacador): sem DI, o amvdec_ports nao faz pos-processamento.
 *   - UVM (memoria de video da tela da Amlogic): nenhum dma-buf e UVM.
 *   - amvideo (exibicao) e video_keeper: nada exibido por eles.
 *   - resource manager, TEE, energia via firmware (chips novos), FBC.
 *   - GKI: gancho de module_init e parametros "chave=valor" de debug.
 * Prototipos exatos dos headers do fabricante (vendor/common_drivers/include).
 */
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/dma-buf.h>
#include <linux/amlogic/media/vfm/vframe.h>
#include <linux/amlogic/media/di/di_interface.h>
#include <linux/amlogic/media/di/di.h>
#include <linux/amlogic/meson_uvm_core.h>
#include <linux/amlogic/media/frame_sync/tsync.h>
#include <linux/amlogic/media/video_sink/video_keeper.h>
#include <linux/amlogic/media/resource_mgr/resourcemanage.h>
#include <linux/amlogic/tee.h>
#include <linux/amlogic/power_domain.h>
#include <linux/amlogic/media/vfm/amlogic_fbc_hook_v1.h>

#define EXP(s) EXPORT_SYMBOL(s)

/* DI */
int di_create_instance(struct di_init_parm parm) { return -ENODEV; } EXP(di_create_instance);
int di_destroy_instance(int index) { return 0; } EXP(di_destroy_instance);
enum DI_ERRORTYPE di_empty_input_buffer(int index, struct di_buffer *buffer) { return DI_ERR_UNSUPPORT; } EXP(di_empty_input_buffer);
enum DI_ERRORTYPE di_fill_output_buffer(int index, struct di_buffer *buffer) { return DI_ERR_UNSUPPORT; } EXP(di_fill_output_buffer);
int di_get_input_buffer_num(int index) { return 0; } EXP(di_get_input_buffer_num);
int di_get_output_buffer_num(int index) { return 0; } EXP(di_get_output_buffer_num);
int di_release_keep_buf(struct di_buffer *buffer) { return 0; } EXP(di_release_keep_buf);
int di_s_bypass_ch(int index, bool on) { return 0; } EXP(di_s_bypass_ch);
bool dim_get_post_link(void) { return false; } EXP(dim_get_post_link);

/* UVM */
bool dmabuf_is_uvm(struct dma_buf *dmabuf) { return false; } EXP(dmabuf_is_uvm);
struct uvm_buf_obj *dmabuf_get_uvm_buf_obj(struct dma_buf *dmabuf) { return NULL; } EXP(dmabuf_get_uvm_buf_obj);
int dmabuf_set_vframe(struct dma_buf *dmabuf, struct vframe_s *vf, enum uvm_hook_mod_type type) { return -ENODEV; } EXP(dmabuf_set_vframe);
int uvm_attach_hook_mod(struct dma_buf *dmabuf, struct uvm_hook_mod_info *info) { return -ENODEV; } EXP(uvm_attach_hook_mod);
int uvm_detach_hook_mod(struct dma_buf *dmabuf, int type) { return -ENODEV; } EXP(uvm_detach_hook_mod);
struct uvm_hook_mod *uvm_get_hook_mod(struct dma_buf *dmabuf, int type) { return NULL; } EXP(uvm_get_hook_mod);
int uvm_put_hook_mod(struct dma_buf *dmabuf, int type) { return 0; } EXP(uvm_put_hook_mod);

/* amvideo / video_keeper / vframe */
u32 get_toggle_frame_count(void) { return 0; } EXP(get_toggle_frame_count);
void try_free_keep_video(int flags) { } EXP(try_free_keep_video);
s32 update_vframe_src_fmt(struct vframe_s *vf, void *sei, u32 size, bool dual_layer,
			  char *prov_name, char *recv_name) { return 0; } EXP(update_vframe_src_fmt);
u32 trickmode_i; EXP(trickmode_i);

/* resource manager */
int pipe_kpi_debug; EXP(pipe_kpi_debug);
int resman_register_debug_callback(const char *module, debug_callback callback) { return 0; } EXP(resman_register_debug_callback);
int resman_register_query_ops_by_name(const char *device_name,
				      int (*fn)(struct resman_cb_param_any_t q)) { return 0; } EXP(resman_register_query_ops_by_name);

/* TEE e energia por firmware (so chips novos; GXL liga o VPU por registrador) */
int tee_config_device_state_lock(int dev_id, int secure) { return 0; } EXP(tee_config_device_state_lock);
unsigned long pwr_ctrl_psci_smc(int power_domain, bool power_control) { return 0; } EXP(pwr_ctrl_psci_smc);
unsigned long pwr_ctrl_status_psci_smc(int power_domain) { return 0; } EXP(pwr_ctrl_status_psci_smc);

/* FBC (descompressao de quadros comprimidos; so em checagem de debug) */
int AMLOGIC_FBC_vframe_decoder_v1(void *dstyuv[4], struct fbc_decoder_param *param,
				  int out_format, int flags) { return -ENODEV; } EXP(AMLOGIC_FBC_vframe_decoder_v1);

/* GKI da Amlogic: gancho chamado antes de cada module_init (aplica __setup). */
void __module_init_hook(struct module *m) { } EXP(__module_init_hook);

/*
 * Parametros "chave=valor" dos decodificadores (gki_module.h da Amlogic):
 * kp->arg aponta para uma tabela struct param_entry terminada por name NULL;
 * name ja inclui o '='. Escrita: "nome=valor" (varios separados por espaco;
 * em arrays so o [0]). Leitura: uma linha "nome=valor" por entrada.
 */
#include <linux/amlogic/gki_module.h>

static int kv_um(const struct param_entry *e, const char *v)
{
	switch (e->type) {
	case TYPE_BOOL:   return kstrtobool(v, (bool *)e->value);
	case TYPE_INT:    return kstrtoint(v, 0, (int *)e->value);
	case TYPE_UINT:   return kstrtouint(v, 0, (unsigned int *)e->value);
	case TYPE_LONG:   return kstrtol(v, 0, (long *)e->value);
	case TYPE_ULONG:  return kstrtoul(v, 0, (unsigned long *)e->value);
	case TYPE_LLONG:  return kstrtoll(v, 0, (long long *)e->value);
	case TYPE_ULLONG: return kstrtoull(v, 0, (unsigned long long *)e->value);
	}
	return -EINVAL;
}

static int kv_set(const char *val, const struct kernel_param *kp)
{
	const struct param_entry *tab = kp->arg, *e;
	char *copia, *p, *tok;
	int ret = 0;

	copia = kstrdup(val, GFP_KERNEL);
	if (!copia)
		return -ENOMEM;
	p = strim(copia);
	while ((tok = strsep(&p, " \t\n")) != NULL) {
		if (!*tok)
			continue;
		for (e = tab; e->name; e++)
			if (!strncmp(tok, e->name, strlen(e->name)))
				break;
		ret = e->name ? kv_um(e, tok + strlen(e->name)) : -EINVAL;
		if (ret)
			break;
	}
	kfree(copia);
	return ret;
}

static int kv_get(char *buf, const struct kernel_param *kp)
{
	const struct param_entry *e;
	int n = 0;

	for (e = kp->arg; e->name && n < PAGE_SIZE - 64; e++) {
		n += scnprintf(buf + n, PAGE_SIZE - n, "%s", e->name);
		switch (e->type) {
		case TYPE_BOOL:   n += scnprintf(buf + n, PAGE_SIZE - n, "%d\n", *(bool *)e->value); break;
		case TYPE_INT:    n += scnprintf(buf + n, PAGE_SIZE - n, "%d\n", *(int *)e->value); break;
		case TYPE_UINT:   n += scnprintf(buf + n, PAGE_SIZE - n, "%u\n", *(unsigned int *)e->value); break;
		case TYPE_LONG:   n += scnprintf(buf + n, PAGE_SIZE - n, "%ld\n", *(long *)e->value); break;
		case TYPE_ULONG:  n += scnprintf(buf + n, PAGE_SIZE - n, "%lu\n", *(unsigned long *)e->value); break;
		case TYPE_LLONG:  n += scnprintf(buf + n, PAGE_SIZE - n, "%lld\n", *(long long *)e->value); break;
		case TYPE_ULLONG: n += scnprintf(buf + n, PAGE_SIZE - n, "%llu\n", *(unsigned long long *)e->value); break;
		}
	}
	return n;
}
struct kernel_param_ops key_value_param_ops = { .set = kv_set, .get = kv_get };
EXP(key_value_param_ops);

/* GE2D (acelerador 2D da Amlogic): o decoder_common so o usa para copiar
 * quadros em alguns formatos de saida; sem ele a configuracao falha e o
 * proprio codigo deixa de usar essa copia. */
#include <linux/amlogic/media/ge2d/ge2d.h>
#include <linux/amlogic/media/ge2d/ge2d_func.h>
int ge2d_context_config_ex(struct ge2d_context_s *context,
			   struct config_para_ex_s *ge2d_config) { return -ENODEV; }
EXP(ge2d_context_config_ex);
void stretchblt_noalpha(struct ge2d_context_s *wq,
			int src_x, int src_y, int src_w, int src_h,
			int dst_x, int dst_y, int dst_w, int dst_h) { }
EXP(stretchblt_noalpha);
