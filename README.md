# Linksys NAS200 Updated Firmware (Linux 6.12 LTS — Private LAN Edition)

> [!WARNING]
> **BETA SOFTWARE — USE WITH CAUTION & AT YOUR OWN RISK**
>
> This firmware is an independent, community-built **beta** replacement for the 2006 Linksys NAS200 firmware. While it has been thoroughly verified against the exact 8 MiB Sercomm flash image format and tested extensively under QEMU (`i486`, 32 MiB RAM), flashing embedded NOR flash hardware carries inherent risk of data loss or bricking if power is lost or hardware revisions differ.
>
> - **Back up all data on your hard drives** before flashing or formatting.
> - **Keep a serial TTL adapter (3.3 V, 38400 8N1) handy** for RedBoot recovery if anything goes wrong on real hardware (see [`docs/INSTALL.md`](docs/INSTALL.md)).
> - **Private LAN only**: Never expose this device directly to the public internet or forward ports to it.
> - **Change the default passwords immediately** after first boot (Web UI `admin` and SSH `root`).

---

Modern, open-source Buildroot firmware (**v2.3.0-linux6.12**) for the **Linksys NAS200** (RDC R3210-G i486SX SoC, 32 MiB RAM, 8 MiB NOR flash), replacing the 2006 Linux 2.6.19 stack with a hardened, performance-tuned **Linux 6.12 LTS** system while preserving stock 8 MiB Sercomm Web UI upgrade compatibility and NAS200 hardware support.

The original official Linksys GPL/NASi200 firmware tree is preserved untouched in [`nasi200-164/`](nasi200-164/).

---

## Documentation

- **[Installation, Flashing & RedBoot Recovery](docs/INSTALL.md)** — Building, verifying, flashing via stock or updated Web UI, CLI flashing, and serial RedBoot recovery.
- **[User & Operations Guide](docs/USAGE.md)** — >2 TB GPT drives, RAID 0/1, ZRAM & swapfile, NFSv3 mounts, SSH/SFTP, rsync/rsyncd, mDNS, NTP, USB hot-plug, health alerts, and `htop`/`iftop`/`ncdu`.
- **[Security Model & Hardware Architecture](docs/SECURITY_AND_ARCHITECTURE.md)** — Security hardening details, flash map, GPIO/LED/fan/RTC/button pinout, and Linux 6.12 i486SX kernel patches.

---

## Feature Matrix

| Component | Original Firmware (V3.4R62, 2006) | Updated Firmware (v2.3.0-linux6.12 Beta) |
|---|---|---|
| **Linux Kernel** | 2.6.19 (EOL) | **Linux 6.12 LTS** (`i486SX` + `MATH_EMULATION` + `X86_RDC321X`, pure `PREEMPT_NONE`/`TINY_RCU`, `NO_HZ_IDLE`, no Spectre mitigations, XZ `bzImage` + **ZSTD SquashFS**) |
| **Toolchain / Libc** | GCC 3.3.4 / glibc 2.3.2 | **GCC 14.3 / musl libc** (i486, size-optimized + 32 MiB RAM/TCP `sysctl` tuning) |
| **File Sharing** | `bftpd` (cleartext FTP) + Samba 3.0.22 (SMBv1) | **NFSv3** (`nfs-utils 2.8.6` + `rpcbind 1.2.8` + kernel `nfsd`, 32 KiB RPC cap, `sync`/`async` toggle), **Dropbear SSH / SCP / SFTP (`gesftpserver`)** tuned for `curve25519` + `chacha20-poly1305`, **rsync 3.4.3 / `rsyncd`**; legacy FTP & Samba removed |
| **Storage & >2 TB** | MBR `sfdisk` (≤2 TB), XFS 2.8, `mdadm 2.4` | **4K-aligned GPT (`sgdisk`) for 3 TB–16 TB+ HDDs**, **ext4 64-bit (`metadata_csum`, `-m 1 -i 65536`, `noatime,nodiratime,commit=60`) / ext3 (`e2fsprogs 1.47.3`)**, **FAT32 / exFAT** (USB), **`mdadm 4.3`** (RAID 0/1 metadata 1.2), **16 MiB ZRAM + 256 MiB disk swapfile**, **USB hot-plug (`mdev -d`)**, `mq-deadline` SATA tuning, `hdparm`, `smartctl` |
| **Time & Discovery** | Basic manual clock | **Boot-order NTP step-sync (`S42ntp`)** with multi-server fallback, **DHCP option 42**, dead-RTC build-epoch floor, Seiko S-35390A RTC writeback, 15-min cron watchdog, and zero-dependency **mDNS (`nas200.local`)** |
| **Monitoring & CLI** | Minimal BusyBox | **Periodic RAID/SMART/temp health monitor** + optional LAN SMTP alerts, **RDC321x hardware watchdog**, **`htop 3.4.1`**, **`iftop 1.0pre4`**, **`ncdu 1.22`** |
| **Web Management UI** | Closed-source 2006 CGIs + `thttpd` | **Modern sidebar BusyBox `httpd` UI**: Dashboard (health banner, RAM/Swap/Storage bars, live drive temps, NTP badge), Storage/RAID/Swapfile/SMART self-tests, NFSv3 Shares, Rsyncd & Scheduled Backups, Users/`root` Password/SSH Keys, Network/NIC Link/mDNS, System/Watchdog/Config Backup & Restore, Logs & SMART, Firmware Upgrade |
| **Security Hardening** | Plaintext FTP/HTTP, UPnP/DDNS hooks | **Private LAN only** (RFC1918 HTTP IP ACL, no UPnP/DDNS, Dropbear TCP forwarding disabled `-j -k` + 30-min idle timeout), **CSRF protection** on all POST forms + same-origin upload checks, HTTP security headers, hardened SFTP-only shell, MD5-hashed `/etc/httpd.conf` (`0600`), `umask 077` config archives, hardened kernel `sysctl` |
| **Upgrade Format** | 8 MiB Sercomm `.bin` (`images/bind`) | **Exact 8 MiB Sercomm `.bin`** (`mkimage-nas200.py`) — preserves `mtd2` (Config) and `mtd3` (RedBoot + factory MAC) |

---

## Flash Budget & Measured Footprint (v2.3.0-linux6.12)

| Partition | Flash Range | Capacity | Current Used | Free Space |
|---|---|---|---|---|
| `mtd0` (`Kernel`) | `0x000000–0x1c0000` | `1,835,008 B` (1.75 MiB) | `1,663,488 B` (90.7%) | `171,520 B` (167 KiB) |
| `mtd1` (`RootFS`) | `0x1c0000–0x7c0000` | `6,291,386 B` (6.00 MiB - 70B PID) | `4,931,584 B` (78.4%) | `1,359,802 B` (1.30 MiB) |
| `mtd2` (`Config`) | `0x7c0000–0x7e0000` | `131,072 B` (128 KiB) | Persistent `nas200-config` + MD5 | — |
| `mtd3` (`RedBoot`) | `0x7e0000–0x800000` | `131,072 B` (128 KiB) | Stock RedBoot (read-only) + factory MAC | — |

- **Measured RAM usage in QEMU (`-cpu 486 -m 32`)**: ~9–11 MiB used / 11–15 MiB available + **16 MiB ZRAM swap** active (with Dropbear, BusyBox `httpd`, NFSv3, `nas200-mdnsd`, `mdev -d`, `ntpd`, `crond`, `nas200-buttond`, and `nas200-fand` all running).

---

## Quick Start (Build & Test)

Requires **Podman** (or Docker via `make CONTAINER_RUNTIME=docker`) and ~4 GB free disk space.

```bash
# 1. Build the reproducible Debian Bookworm Buildroot container image
make builder

# 2. Download Buildroot 2026.02.3 & Linux 6.12 LTS, cross-compile, and pack 8 MiB .bin
make image

# 3. Verify exact 8 MiB size, bzImage HdrS, SquashFS hsqs, Sercomm PID trailers, and MD5
make verify

# 4. Boot and test interactively in QEMU (-cpu 486 -m 32)
#    Web UI -> http://127.0.0.1:8080   SSH -> ssh -p 2222 root@127.0.0.1
make qemu-test
```

The built firmware image is written to `output/images/nas200-updated.bin`.

---

## First-Boot Defaults & Checklist

- **Web UI**: `http://nas200.local/` (or `http://<dhcp-ip>/`, fallback static `192.168.1.77`)
  - Default login: `admin` / `admin`
- **SSH / SCP / SFTP**: `ssh root@nas200.local`
  - Default login: `root` / `admin`
- **Immediate post-boot actions**:
  1. Change the **Web UI `admin` password** under **System & Hardware**.
  2. Change the **SSH `root` password** (and add your SSH public key) under **Users & SSH/SFTP**.
  3. Confirm **NTP Status** shows `SYNCED` on the Dashboard (or set a local LAN NTP server under **System & Hardware**).
  4. Format drives under **Storage & RAID** (GPT + ext4) and enable the **256 MiB Disk Swapfile** if using >2 TB drives.

---

## Tailscale Hardware Note

Official **Tailscale (`tailscaled`)** cannot run directly on the Linksys NAS200 due to three physical hardware limits:
1. **CPU ISA**: Go's 32-bit x86 runtime requires Pentium+ (`CMPXCHG8B`), which the RDC R3210 (`i486SX`) lacks.
2. **Flash Size**: A compiled `tailscale` binary (~7–10 MiB compressed) exceeds the entire 6.00 MiB `mtd1` RootFS partition.
3. **RAM**: `tailscaled` (~35–60 MiB RSS) exceeds the NAS200's 32 MiB total RAM.

**Recommended workaround**: Run a **Tailscale Subnet Router** on any other LAN machine (Raspberry Pi, router, or always-on computer) with `tailscale up --advertise-routes=<your-lan-subnet>` to access the NAS200 over Tailscale with zero overhead on the NAS200.

---

## License

- Build scripts, patches, and `nas200-tools` in `br2-nas200/` are released under **GPL-2.0-only** to remain compatible with the Linux kernel and original Linksys/Sercomm GPL release.
- Original upstream GPL release in `nasi200-164/` retains its original copyrights and licenses.
