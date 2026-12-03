# amvdec-wrapper

The **Amlogic video decoder drivers** (`media_modules` + the media parts of
`common_drivers`, as maintained by CoreELEC for kernel 6.12), **unmodified**,
running on a current mainline kernel (Armbian `6.18` `arm64`) on Meson GXL
(S905W / S905X), exposed as a standard stateful V4L2 M2M decoder
(`/dev/videoN`, `aml-vcodec-dec`) usable from GStreamer (`v4l2h264dec`,
`v4l2h265dec`, `v4l2vp9dec`).

`vendor/` is the Amlogic source exactly as published (see `vendor/ORIGEM.txt`
for repositories, branches and commits). Everything that depends on the new
kernel lives in `compat/`, in small build-time `patches/`, and in a Device
Tree overlay (`dts/`). The Amlogic firmware (`video_ucode.bin`) is **not**
included.

## Results (S905W, Armbian 6.18.38, same pipeline for both drivers)

Frames actually delivered (counted by `fpsdisplaysink`), 1080p test clips,
zero-copy sink (`fakevideosink`, DMA-BUF), no dropped frames:

| codec | this wrapper | mainline `meson_vdec` |
|---|---|---|
| H.264 1080p | 117.7 fps | 127.6 fps |
| HEVC 1080p | **194.8 fps** | 154.4 fps |
| VP9 1080p | decodes, colours correct (clip too short for a stable fps figure) | decodes |

- On the same box the mainline HEVC path (Armbian out-of-tree patches) failed
  on a 720p clip and hung the SoC once on 1080p; this wrapper did not.
- With a CPU copy sink (`fakesink`) both drivers are limited by the CPU at
  ~32–36 fps; compare zero-copy figures only.
- Output checked against a software decode of the same clips (frame 100).

## Layout

| path | content |
|---|---|
| `vendor/` | Amlogic sources, untouched (firmware blobs removed, see below) |
| `compat/` | kernel API shims, stubs for subsystems not used by the V4L2 path, module glue |
| `infra/`, `media/` | Kbuild for the two modules |
| `patches/` | build-time patches (applied to a copy in `build/`) |
| `dts/gxl-amvdec.dts` | DT overlay: disables mainline `vdec`, adds the vendor nodes and a 192 MB CMA pool for `codec_mm` |

Two module sets are built: `amlmediaw` (infrastructure: `codec_mm`, canvas,
`vfm`, `frame_sync`, register access, CPU id) and the `media_modules`
chain (`media_clock`, `firmware`, `pts_server`, `decoder_common`,
`stream_input`, `amvdec_mh264_v4l`, `amvdec_h265_v4l`, `amvdec_vp9_v4l`,
`amvdec_ports`).

## What had to change

| patch | what | why |
|---|---|---|
| `infra-0001-tasklist-rcu` | `tasklist_lock` → RCU in `codec_mm_track.c` | `tasklist_lock` is no longer exported |
| `infra-0002-canvas-nome` | rename the vendor canvas driver | name clash with the mainline `amlogic-canvas` |
| `infra-0003-codec-mm-dma-flush` | skip zero-size `codec_mm_memset`/flush; honour `offset_in_page`; `DMA_TO_DEVICE` after CPU writes | on 6.18 a zero-size `dma_map_single` hits `BUG_ON(!nslots)` in swiotlb |
| `media-0001-cacheinfo` | rename a private `struct cacheinfo` | clashes with `<linux/cacheinfo.h>` |
| `media-0002-fence-e-tee` | `dma_fence` and TEE API updates | API drift |
| `media-0003-ioctl-ctx-do-file` | take the context from `file_to_v4l2_fh(file)` | since 6.18 the V4L2 core passes `NULL` as the ioctl `priv`/`fh` argument; the vendor dereferenced it (oops + stuck mutex) |
| `media-0004-gxl-hevc-mmu-swap` | on ≤ GXM use MMU + `hevc_mmu_swap` firmware from init | the GXL HEVC IMEM is 16 KB; the non-MMU `gxl_hevc` ucode is ~17 KB, gets truncated and the AMRISC hangs the whole SoC at `amhevc_start` |
| `media-0005-padroes-v4l2-linux` | defaults `multiplanar=1`, `ge2d_copy=0`, `vp9_need_prefix=1`, `force_max_level_idc_52=1` | GStreamer needs MPLANE; GE2D is stubbed (copying through it dropped H.264 to 9 fps); GXL H.264 level table is 0 |
| `media-0006-gxl-hevc-uv` | invert bit 8 of `HEVC_SAO_CTRL1` on ≤ GXM | on GXL the chroma byte-swap bit has the opposite meaning; NV21 came out as NV12 (U/V swapped) |

Other traps handled in `compat/`:

- `codec_mm` ignores the default CMA pool on purpose; it needs its own
  `memory-region` (the overlay adds `linux,codec_mm_cma`, 192 MB, reusable).
- `key_value_param_ops` (the vendor's `name=value` module parameters) is
  implemented, so `/sys/module/*/parameters/params` works for tuning/debug.
- DI, UVM, amvideo, resource manager, TEE, FBC and GE2D are stubbed: the
  V4L2 decode path does not need them and the vendor code handles their
  absence.

## Firmware

Copy the Amlogic `video_ucode.bin` for your SoC (from a CoreELEC/Android
image of the box or the `media_modules` firmware tree) to
`/lib/firmware/video/video_ucode.bin`. It is proprietary and not
redistributed here.

## Build and install

```sh
make KDIR=/path/to/kernel/build ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
# modules -> /lib/modules/$(uname -r)/extra/amvdec/ ; depmod
dtc -@ -I dts -O dtb -o gxl-amvdec.dtbo dts/gxl-amvdec.dts
fdtoverlay -i meson-gxl-s905x-p212.dtb -o meson-gxl-s905x-p212-amvdec.dtb gxl-amvdec.dtbo
```

Point the bootloader at the merged DTB and add
`/etc/modprobe.d/amvdec-vendor.conf`:

```
blacklist meson_vdec
softdep amvdec_ports pre: amvdec_mh264_v4l amvdec_h265_v4l amvdec_vp9_v4l
```

## Known limitations

- Tested only on one S905W box with Armbian 6.18.38 (`meson64`).
- `rmmod amlmediaw` leaves the `codec_mm` class registered; reboot to reload.
- H.264 is slightly slower than mainline `meson_vdec` (see table).
- Only one decoder driver at a time (blacklist `meson_vdec`).

## License

GPL-2.0, as the Amlogic sources. The firmware is not covered and not included.
