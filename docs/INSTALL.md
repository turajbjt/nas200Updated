# Installation, Flashing & Recovery Guide (BETA)

> [!CAUTION]
> **BETA FIRMWARE — READ BEFORE FLASHING**
>
> - Flashing NOR flash overwrites `mtd0` (Kernel) and `mtd1` (RootFS). **Never interrupt power** during a flash operation.
> - **Back up all data** from your SATA drives before upgrading.
> - Keep a **3.3 V USB-to-TTL serial adapter** available before flashing real hardware for the first time so you can recover via RedBoot if needed.
> - **Never erase or overwrite `mtd3` (RedBoot)** — it holds both the bootloader and your unit's unique factory Ethernet MAC address (`0x7ff9f0`).

---

## 1. Building & Verifying the Firmware Image

From the repository root:

```bash
# Build container environment (Podman by default; Docker: CONTAINER_RUNTIME=docker)
make builder

# Compile toolchain, Linux 6.12 LTS kernel, packages, ZSTD SquashFS, and 8 MiB .bin
make image

# Verify image integrity (exact 8 MiB size, bzImage HdrS, SquashFS hsqs, Sercomm PID, MD5)
make verify
```

Expected output of `make verify`:

```text
VERIFICATION PASSED: .../output/images/nas200-updated.bin
  Size   : 8,388,608 bytes (exact 8 MiB)
  Kernel : x86 bzImage HdrS OK
  RootFS : SquashFS hsqs OK @ 0x1c0000
  PID    : Sercomm sErCoMm OK @ 0x7bffba & 0x7ff9a0
  MD5    : <32-char-md5> OK @ 0x7dffe0
```

Optionally run the automated 80-check live QEMU security/functional selftest or boot interactively in QEMU (`-cpu 486 -m 32`) before touching real hardware:

```bash
# Automated security & functional selftest in QEMU
make selftest

# Interactive QEMU session
make qemu-test
# Web UI: http://127.0.0.1:8080  (admin / admin)
# SSH:    ssh -p 2222 root@127.0.0.1  (password: admin)
```

---

## 2. Flashing from the Original Linksys NAS200 Firmware

Because `output/images/nas200-updated.bin` matches the original Sercomm `images/bind` layout byte-for-byte (exact `8,388,608` bytes, `nd51.pid` trailers at `0x7bffba` and `0x7ff9a0`, and full-image MD5 at `0x7dffe0`):

1. Connect the NAS200 to your private LAN and open the stock Linksys Web UI.
2. Navigate to **Administration → Firmware Upgrade**.
3. Select `output/images/nas200-updated.bin` and start the upgrade.
4. **Do NOT power off** while the upgrade LED blinks (~2–3 minutes). The NAS200 will reboot automatically.
5. After reboot (~20–30 seconds), open **`http://nas200.local/`** (or look up its DHCP IP in your router; static fallback is `192.168.1.77`).
6. Log in with `admin` / `admin` and immediately change both the **Web UI `admin` password** (**System & Hardware**) and the **SSH `root` password** (**Users & SSH/SFTP**).

> **Note on existing drives**: The updated firmware drops legacy XFS in favor of **ext4/ext3** for 32 MiB RAM stability on >2 TB drives. Copy any data off legacy XFS NAS200 drives *before* flashing, then reformat drives as GPT + ext4 under **Storage & RAID**.

---

## 3. Upgrading Later Versions (From Updated Firmware)

### Option A: Web UI Upgrade
1. Open **Firmware Upgrade** in the Web UI (`http://nas200.local/cgi-bin/nas200.cgi?tab=upgrade`).
2. Upload the new 8 MiB `.bin` image.
3. The streaming C CGI (`upgrade.cgi`) validates size, `HdrS`, `hsqs`, Sercomm PID, and MD5 before touching flash.
4. Only `mtd0` (Kernel) and `mtd1` (RootFS) are erased and written; `mtd2` (Config) and `mtd3` (RedBoot + MAC) are preserved.
5. The NAS200 beeps twice and reboots automatically (~60–90 seconds).

### Option B: CLI Upgrade over SSH / SCP
```bash
scp output/images/nas200-updated.bin root@nas200.local:/tmp/firmware.bin
ssh root@nas200.local "nas200-upgrade /tmp/firmware.bin verify && nas200-upgrade /tmp/firmware.bin flash"
```

---

## 4. Serial Console & RedBoot Recovery (Unbricking)

The NAS200 has an internal 4-pin **3.3 V UART header** on the mainboard (`38400 8N1`, no hardware flow control).

1. Connect a 3.3 V USB-TTL adapter (`GND`, `TX`, `RX` — **do not connect VCC**).
2. Open a terminal:
   ```bash
   picocom -b 38400 /dev/ttyUSB0
   ```
3. Power on the NAS200 and press **`Ctrl+C`** immediately when RedBoot displays its boot countdown to enter the `RedBoot>` prompt.
4. Host `nas200-updated.bin` (or an original stock firmware `.bin`) on a TFTP server on your LAN (e.g., `192.168.1.10`):
   ```text
   RedBoot> ip_address -l 192.168.1.77/24 -h 192.168.1.10
   RedBoot> load -r -b 0x00200000 -h 192.168.1.10 nas200-updated.bin
   ```
5. Flash **ONLY Kernel (`0x000000–0x1c0000`) and RootFS (`0x1c0000–0x7c0000`)** — leaving `mtd2` (`0x7c0000`) and `mtd3` RedBoot (`0x7e0000`) untouched:
   ```text
   RedBoot> fis write -f 0xff800000 -b 0x00200000 -l 0x007c0000
   RedBoot> reset
   ```
   *(Double-check the flash base address with `fis list` on your unit before running `fis write`; stock NAS200 NOR flash is mapped at `0xff800000`, total `0x00800000` bytes.)*

---

## 5. Factory Reset

- **Web UI**: **System & Hardware → Factory Reset**
- **Hardware Button**: Hold the rear **Reset** button for **≥ 5 seconds** until the buzzer beeps — erases `/dev/mtd2` config, restores clean defaults, and reboots.
- **CLI**: `nas200-config reset && reboot`
