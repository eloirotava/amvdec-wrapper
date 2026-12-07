/* video_ucode.bin comprimido com zstd no build, a partir de $(UCODE) (fora do repo). */
	.section .rodata.amlw_ucode, "a"
	.balign 8
	.global amlw_ucode_ini, amlw_ucode_fim
amlw_ucode_ini:	.incbin "ucode/video_ucode.bin.zst"
amlw_ucode_fim:
