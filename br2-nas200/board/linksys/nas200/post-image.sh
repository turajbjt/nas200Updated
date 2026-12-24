#!/bin/sh
set -e

IMAGES_DIR="$1"
BOARD_DIR="$(dirname "$0")"
REPO_ROOT="$(cd "${BOARD_DIR}/../../../.." && pwd)"
ORIG_IMAGES="${REPO_ROOT}/nasi200-164/nasi200/images"

python3 "${BOARD_DIR}/mkimage-nas200.py" build \
	--kernel  "${IMAGES_DIR}/bzImage" \
	--rootfs  "${IMAGES_DIR}/rootfs.squashfs" \
	--pid     "${ORIG_IMAGES}/nd51.pid" \
	--redboot "${ORIG_IMAGES}/redboot.bin" \
	--output  "${IMAGES_DIR}/nas200-updated.bin"
