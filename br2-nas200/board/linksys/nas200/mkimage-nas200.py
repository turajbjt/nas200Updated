#!/usr/bin/env python3
"""
mkimage-nas200.py: Native Python 3 firmware packer & verifier for Linksys NAS200.

Re-implements Linksys's legacy 32-bit `images/bind` binary with exact byte-for-byte
compatibility with the stock NAS200 Web UI (upgrade.cgi) and RedBoot bootloader.

Flash / Image Layout (exact 8 MiB = 0x800000 bytes):
  0x000000 .. 0x1bffff  (1,835,008 B = 1.75 MiB)  mtd0: Linux bzImage
  0x1c0000 .. 0x7bffb9  (6,291,386 B = ~6.00 MiB) mtd1: SquashFS RootFS
  0x7bffba .. 0x7bffff  (       70 B)             Sercomm PID trailer
  0x7c0000 .. 0x7dffdf  (  131,040 B)             mtd2: Config area (zeroed in .bin)
  0x7dffe0 .. 0x7dffff  (       32 B)             ASCII hex MD5 of 8 MiB image (with this field zeroed)
  0x7e0000 .. 0x7fffff  (  131,072 B = 128 KiB)   mtd3: redboot.bin (PID also stamped at 0x7ff9a0)
"""

import argparse
import hashlib
import os
import sys

IMAGE_SIZE      = 0x800000  # 8,388,608 bytes
KERNEL_OFFSET   = 0x000000
KERNEL_MAX_SIZE = 0x1c0000  # 1,835,008 bytes (1.75 MiB)
ROOTFS_OFFSET   = 0x1c0000
ROOTFS_MAX_SIZE = 0x5fffba  # 6,291,386 bytes (6.00 MiB - 70B PID)
PID_OFFSET_1    = 0x7bffba  # End of mtd1
PID_LENGTH      = 0x46      # 70 bytes: "sErCoMm" + 56B + "sErCoMm"
MD5_OFFSET      = 0x7dffe0  # IMAGE_SIZE - 0x20020
MD5_LENGTH      = 0x20      # 32 ASCII hex bytes
REDBOOT_OFFSET  = 0x7e0000
REDBOOT_MAX     = 0x020000  # 131,072 bytes (128 KiB)
PID_OFFSET_2    = 0x7ff9a0  # Inside RedBoot image
SERCOMM_MAGIC   = b"sErCoMm"


def build_pid_block(pid_path: str) -> bytes:
    with open(pid_path, "rb") as f:
        raw = f.read(0x70)
    if len(raw) != 0x70:
        raise ValueError(f"PID file {pid_path} must start with 112 (0x70) hex chars, got {len(raw)}")
    hex_str = raw.decode("ascii")
    payload = bytes.fromhex(hex_str)
    if len(payload) != 56:
        raise ValueError(f"Decoded PID payload must be 56 bytes, got {len(payload)}")
    block = SERCOMM_MAGIC + payload + SERCOMM_MAGIC
    assert len(block) == PID_LENGTH
    return block


def pack_image(kernel_path: str, rootfs_path: str, pid_path: str, redboot_path: str, output_path: str) -> None:
    with open(kernel_path, "rb") as f:
        kernel = f.read()
    with open(rootfs_path, "rb") as f:
        rootfs = f.read()
    with open(redboot_path, "rb") as f:
        redboot = f.read()
    pid_block = build_pid_block(pid_path)

    if len(kernel) > KERNEL_MAX_SIZE:
        raise ValueError(
            f"bzImage too large: {len(kernel):,} bytes > limit {KERNEL_MAX_SIZE:,} bytes "
            f"(+{len(kernel) - KERNEL_MAX_SIZE:,} bytes over 1.75 MiB)"
        )
    if len(rootfs) > ROOTFS_MAX_SIZE:
        raise ValueError(
            f"rootfs.squashfs too large: {len(rootfs):,} bytes > limit {ROOTFS_MAX_SIZE:,} bytes "
            f"(+{len(rootfs) - ROOTFS_MAX_SIZE:,} bytes over 6.00 MiB)"
        )
    if len(redboot) > REDBOOT_MAX:
        raise ValueError(f"redboot.bin too large: {len(redboot):,} bytes > {REDBOOT_MAX:,} bytes")

    if len(kernel) < 0x206 or kernel[0x1fe:0x200] != b"\x55\xaa" or kernel[0x202:0x206] != b"HdrS":
        raise ValueError(f"{kernel_path} does not appear to be a valid x86 bzImage (missing 0xAA55/HdrS)")
    if rootfs[:4] != b"hsqs":
        raise ValueError(f"{rootfs_path} does not appear to be a valid little-endian SquashFS (missing hsqs)")

    buf = bytearray(IMAGE_SIZE)
    buf[KERNEL_OFFSET : KERNEL_OFFSET + len(kernel)] = kernel
    buf[ROOTFS_OFFSET : ROOTFS_OFFSET + len(rootfs)] = rootfs
    buf[REDBOOT_OFFSET : REDBOOT_OFFSET + len(redboot)] = redboot

    # Stamp Sercomm PID at end of mtd1 and inside RedBoot
    buf[PID_OFFSET_1 : PID_OFFSET_1 + PID_LENGTH] = pid_block
    buf[PID_OFFSET_2 : PID_OFFSET_2 + PID_LENGTH] = pid_block

    # Compute MD5 with MD5 field zeroed, then write 32-byte ASCII lowercase hex
    buf[MD5_OFFSET : MD5_OFFSET + MD5_LENGTH] = b"\x00" * MD5_LENGTH
    md5_hex = hashlib.md5(buf).hexdigest().encode("ascii")
    buf[MD5_OFFSET : MD5_OFFSET + MD5_LENGTH] = md5_hex

    os.makedirs(os.path.dirname(os.path.abspath(output_path)), exist_ok=True)
    with open(output_path, "wb") as f:
        f.write(buf)

    print(f"Created Linksys NAS200 firmware image: {output_path}")
    print(f"  Total size : {len(buf):,} bytes (8.00 MiB)")
    print(f"  Kernel     : {len(kernel):,} / {KERNEL_MAX_SIZE:,} bytes ({100.0 * len(kernel) / KERNEL_MAX_SIZE:.1f}% of mtd0, {KERNEL_MAX_SIZE - len(kernel):,} B free)")
    print(f"  RootFS     : {len(rootfs):,} / {ROOTFS_MAX_SIZE:,} bytes ({100.0 * len(rootfs) / ROOTFS_MAX_SIZE:.1f}% of mtd1, {ROOTFS_MAX_SIZE - len(rootfs):,} B free)")
    print(f"  RedBoot    : {len(redboot):,} / {REDBOOT_MAX:,} bytes")
    print(f"  MD5        : {md5_hex.decode('ascii')}")


def verify_image(image_path: str, pid_path: str | None = None) -> None:
    with open(image_path, "rb") as f:
        buf = bytearray(f.read())

    errors = []
    if len(buf) != IMAGE_SIZE:
        errors.append(f"Size is {len(buf)} bytes, expected {IMAGE_SIZE} (8 MiB)")
    else:
        if buf[0x1fe:0x200] != b"\x55\xaa" or buf[0x202:0x206] != b"HdrS":
            errors.append("Missing x86 bzImage header magic (0xAA55 / HdrS) at offset 0x000000")
        if buf[ROOTFS_OFFSET : ROOTFS_OFFSET + 4] != b"hsqs":
            errors.append("Missing SquashFS magic (hsqs) at offset 0x1c0000")

        pid1 = bytes(buf[PID_OFFSET_1 : PID_OFFSET_1 + PID_LENGTH])
        pid2 = bytes(buf[PID_OFFSET_2 : PID_OFFSET_2 + PID_LENGTH])
        if pid1[:7] != SERCOMM_MAGIC or pid1[-7:] != SERCOMM_MAGIC:
            errors.append("Invalid Sercomm PID magic at 0x7bffba")
        if pid2[:7] != SERCOMM_MAGIC or pid2[-7:] != SERCOMM_MAGIC:
            errors.append("Invalid Sercomm PID magic at 0x7ff9a0")
        if pid1 != pid2:
            errors.append("Sercomm PID mismatch between 0x7bffba and 0x7ff9a0")
        if pid_path:
            expected_pid = build_pid_block(pid_path)
            if pid1 != expected_pid:
                errors.append(f"PID block does not match {pid_path}")

        embedded_md5 = bytes(buf[MD5_OFFSET : MD5_OFFSET + MD5_LENGTH])
        buf[MD5_OFFSET : MD5_OFFSET + MD5_LENGTH] = b"\x00" * MD5_LENGTH
        calc_md5 = hashlib.md5(buf).hexdigest().encode("ascii")
        if embedded_md5 != calc_md5:
            errors.append(f"MD5 mismatch: embedded={embedded_md5!r}, calculated={calc_md5!r}")

    if errors:
        print(f"VERIFICATION FAILED for {image_path}:", file=sys.stderr)
        for e in errors:
            print(f"  - {e}", file=sys.stderr)
        sys.exit(1)

    print(f"VERIFICATION PASSED: {image_path}")
    print(f"  Size   : {IMAGE_SIZE:,} bytes (exact 8 MiB)")
    print(f"  Kernel : x86 bzImage HdrS OK")
    print(f"  RootFS : SquashFS hsqs OK @ 0x1c0000")
    print(f"  PID    : Sercomm sErCoMm OK @ 0x7bffba & 0x7ff9a0")
    print(f"  MD5    : {calc_md5.decode('ascii')} OK @ 0x7dffe0")


def main() -> None:
    p = argparse.ArgumentParser(description="Linksys NAS200 8 MiB Sercomm firmware packer & verifier")
    sub = p.add_subparsers(dest="cmd", required=True)

    pb = sub.add_parser("build", help="Pack bzImage + rootfs.squashfs + nd51.pid + redboot.bin -> 8 MiB .bin")
    pb.add_argument("--kernel", required=True, help="Path to bzImage")
    pb.add_argument("--rootfs", required=True, help="Path to rootfs.squashfs")
    pb.add_argument("--pid", required=True, help="Path to nd51.pid")
    pb.add_argument("--redboot", required=True, help="Path to redboot.bin")
    pb.add_argument("--output", required=True, help="Output 8 MiB firmware .bin path")

    pv = sub.add_parser("verify", help="Verify an existing 8 MiB NAS200 firmware .bin")
    pv.add_argument("image", help="Path to .bin image")
    pv.add_argument("--pid", help="Optional path to nd51.pid for exact PID match")

    args = p.parse_args()
    if args.cmd == "build":
        pack_image(args.kernel, args.rootfs, args.pid, args.redboot, args.output)
        verify_image(args.output, args.pid)
    elif args.cmd == "verify":
        verify_image(args.image, args.pid)


if __name__ == "__main__":
    main()
