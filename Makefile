# amvdec-wrapper: VPU (decodificador) da Amlogic GXL/S905W com os drivers do
# fabricante (CoreELEC 6.12, intocados em vendor/) num kernel atual.
#
#   make KDIR=/arvore/do/kernel ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
#
# Dois modulos: amlmediaw (infraestrutura: codec_mm, canvas, vfm, frame_sync,
# registradores) e o media_modules (V4L2 + decodificadores H.264/HEVC/VP9).
KDIR ?= /lib/modules/$(shell uname -r)/build
ARCH ?= arm64
CROSS_COMPILE ?= aarch64-linux-gnu-
BUILD := $(CURDIR)/build
# UCODE=/caminho/video_ucode.bin embute o microcodigo (zstd) no firmware.ko,
# como o firmware do Wi-Fi no ssvwrap; sem UCODE, so /lib/firmware.
UCODE ?=
# Opcoes do kernel real que a arvore local nao tem e que mudam a struct
# module (Armbian meson64 tem BTF de modulos).
KBTF := -DCONFIG_DEBUG_INFO_BTF=1 -DCONFIG_DEBUG_INFO_BTF_MODULES=1
MK := $(MAKE) -C $(KDIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) \
	KCFLAGS="$(KBTF)" KBUILD_MODPOST_WARN=1

all: infra media

# media_modules: opcoes como o Makefile raiz do fabricante passa (CONFIGS),
# e as mesmas como -D, porque o codigo testa CONFIG_* que no kernel da
# Amlogic vem do autoconf.
MEDIA_CONFIGS := CONFIG_AMLOGIC_MEDIA_V4L_DEC=y \
	CONFIG_AMLOGIC_MEDIA_VDEC_H264_MULTI=m \
	CONFIG_AMLOGIC_MEDIA_VDEC_H265=m \
	CONFIG_AMLOGIC_MEDIA_VDEC_VP9=m
MEDIA_DEFS := -DCONFIG_AMLOGIC_MEDIA_V4L_DEC=1 \
	-DCONFIG_AMLOGIC_MEDIA_VDEC_H264_MULTI=1 \
	-DCONFIG_AMLOGIC_MEDIA_VDEC_H265=1 -DCONFIG_AMLOGIC_MEDIA_VDEC_VP9=1 \
	-DCONFIG_AMLOGIC_MEDIA_MULTI_DEC=1 -DCONFIG_AMLOGIC_MEDIA_CODEC_MM=1 \
	-DCONFIG_AMLOGIC_MEDIA_CANVAS=1 -DCONFIG_AMLOGIC_MEDIA_VFM=1 \
	-DCONFIG_AMLOGIC_MEDIA_FRAME_SYNC=1 -DCONFIG_AMLOGIC_MEDIA_COMMON=1 \
	-DCONFIG_AMLOGIC_CPU_INFO=1 -DCONFIG_AMLOGIC_KERNEL_VERSION=16612 \
	-DCONFIG_AMLOGIC_MEDIA_VIDEO=1
MEDIA_INC := -I$(BUILD)/media/include -I$(BUILD)/media/common/media_utils \
	-I$(CURDIR)/vendor/common_drivers/include -I$(CURDIR)/compat/include \
	-include $(CURDIR)/compat/compat.h
MEDIA_FLAGS := -Wno-error -Wno-unused-const-variable -Wno-frame-larger-than \
	-Wno-missing-prototypes -Wno-missing-declarations -Wno-incompatible-pointer-types

$(BUILD)/media/.stamp: $(shell find vendor/media_modules/drivers compat media patches -type f 2>/dev/null) $(UCODE)
	rm -rf $(BUILD)/media
	mkdir -p $(BUILD)/media
	cp -a vendor/media_modules/drivers/. $(BUILD)/media/
	cp media/Kbuild $(BUILD)/media/Kbuild
	rm -f $(BUILD)/media/Makefile
	set -e; for p in $$(ls patches/media-*.patch 2>/dev/null | sort); do \
		echo "patch $$p"; patch -s -p1 -d $(BUILD)/media < $$p; done
ifneq ($(UCODE),)
	mkdir -p $(BUILD)/media/common/firmware/ucode
	zstd -19 -q -f $(UCODE) -o $(BUILD)/media/common/firmware/ucode/video_ucode.bin.zst
	echo "#define AMLW_UCODE_TAM $$(stat -c %s $(UCODE))U" > $(BUILD)/media/common/firmware/ucode/tamanho.h
	cp compat/ucode_embed.c compat/ucode_blob.S $(BUILD)/media/common/firmware/
	printf '%s\n' '$$(MODULE_NAME)-y += ucode_embed.o ucode_blob.o' \
		'CFLAGS_firmware_drv.o += -Drequest_firmware=amlw_request_firmware -Drelease_firmware=amlw_release_firmware' \
		'CFLAGS_ucode_embed.o += -I$$(src)' 'AFLAGS_ucode_blob.o += -Wa,-I$$(src)' \
		>> $(BUILD)/media/common/firmware/Makefile
endif
	touch $@

media: $(BUILD)/media/.stamp infra
	$(MAKE) -C $(KDIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) \
		KCFLAGS="$(KBTF) $(MEDIA_DEFS) $(MEDIA_INC) $(MEDIA_FLAGS)" \
		KBUILD_MODPOST_WARN=1 KBUILD_EXTRA_SYMBOLS=$(BUILD)/infra/Module.symvers \
		M=$(BUILD)/media $(MEDIA_CONFIGS) modules

$(BUILD)/infra/.stamp: $(shell find vendor/common_drivers compat infra patches -type f 2>/dev/null)
	rm -rf $(BUILD)/infra
	mkdir -p $(BUILD)/infra
	cp -a vendor/common_drivers/drivers/media/. $(BUILD)/infra/
	cp -a vendor/common_drivers/include $(BUILD)/infra/include
	cp -a compat $(BUILD)/infra/compat
	cp infra/Kbuild $(BUILD)/infra/Kbuild
	find $(BUILD)/infra -name Makefile -delete
	set -e; for p in $$(ls patches/infra-*.patch 2>/dev/null | sort); do \
		echo "patch $$p"; patch -s -p1 -d $(BUILD)/infra < $$p; done
	touch $@

infra: $(BUILD)/infra/.stamp
	$(MK) M=$(BUILD)/infra modules

clean:
	rm -rf $(BUILD)

.PHONY: all infra media clean
