# Changelog

All notable changes to the Linksys NAS200 Updated Firmware (Linux 6.12 LTS — Private LAN Edition) are documented in this file.

> [!WARNING]
> All `v2.x` releases are currently **Beta** firmware. Always back up drive data and keep a 3.3 V USB-TTL serial adapter handy before flashing physical hardware.

---

## [v2.4.0-linux6.12] (Beta) — 2026-12-24

### Added
- **Full Web UI Management Controls**:
  - **Shared Folders & Permissions** manager under **Storage & RAID** (create/update owner & chmod presets, view folder sizes, safely remove empty folders).
  - **RAID-1 Maintenance & Recovery** panel under **Storage & RAID** with live `mdadm --detail /dev/md0` output, replacement SATA drive rebuild trigger, and integrity scrub.
  - **Manual Drive Spin-Down** button (`hdparm -y`) under **Storage & RAID**.
  - **All-User SSH Passwords & Authorized Keys** management under **Users & SSH/SFTP** (add/delete per-user keys and change passwords for `root` or any SFTP/SSH user).
  - **Manual UTC Clock Set** with one-click **Use Browser UTC Time** helper for air-gapped LANs (**System & Hardware**).
  - **Send Test Email** button for LAN SMTP alert verification (**System & Hardware**).
  - **Rsyncd Allowed Subnets** (`hosts allow`) input field under **Rsync & Backup**.
  - **Logs & Active Clients** view (`syslog` / `logread`, `showmount -a`, active TCP connections, top processes) plus one-click **Download Diagnostic Bundle (.txt)** (sanitized — excludes passwords, `/etc/shadow`, `/etc/httpd.conf`, and SSH keys).
- **Network Throughput Benchmarking**: Added `iperf3 3.20` (`--without-openssl`, ~68 KiB compressed) for LAN bandwidth testing.
- **Automated Verification & CI**:
  - Added `scripts/qemu-selftest.py` and `make selftest` running an automated 80-check live QEMU (`-cpu 486 -m 32`) security and functional test suite.
  - Added `.github/workflows/ci.yml` for POSIX shell linting, Python syntax checks, `nas200-tools` `-Wall -Wextra -Werror` compilation, and tagged/manual full firmware builds + QEMU selftest.

### Security
- **Strict GUI Input Filtering & Output Escaping**:
  - Allowlisted query `tab` and `action` parameters; bounded `Content-Length` (`1..65536` bytes); stripped NUL and control characters during URL decoding.
  - Added strict server-side validators for RFC 1123 hostnames, POSIX timezones, NTP/SMTP hosts (blocking leading `-` option injection into `ntpd`/`sendmail`), IPv4 addresses, contiguous subnet masks, IPv4/CIDR subnets, ports (`1..65535`), hardware/swap/NFS numeric bounds, whole-disk vs partition devices, filesystems, and 5-field cron schedules.
  - Hardened password validation (`4..128` printable ASCII, blocking `chpasswd` multi-line injection and leading `-` on `httpd -m`), username rules, and SSH public key validation (blocking OpenSSH `command=` option injection).
  - Hardened NFSv3 export management (disallowing `*` wildcards and replacing regex deduplication with fixed-prefix matching).
  - Hardened `rsyncd.conf` edits (8 KiB cap; rejecting `exec` hooks, `&include`/`&merge`, `secrets file`, `use chroot = no`, module `path` outside `/mnt/nas`, and `pid`/`log`/`lock file` outside `/var/run` or `/var/log`).
  - Added constant-time CSRF token validation, `POST`-only checks, `Content-Security-Policy` headers, and HTML-escaped streaming output to `upgrade.cgi` and `restore.cgi`.
  - Hardened `nas200-config import` with a strict NAS200 config path allowlist and rejection of symlinks, hardlinks, FIFOs, and device nodes.
  - HTML-escaped all rendered configuration, system, drive, and user outputs (`&`, `<`, `>`, `"`, `'`).

### Changed
- **Modernized Web UI CSS (`style.css`)**:
  - Rebuilt stylesheet with CSS cascade layers (`@layer`), unified dark design tokens, `color-scheme: dark`, logical properties, `tabular-nums`, sticky sidebar/topbar, consistent card/grid/table/button spacing, custom-chevron `<select>` and styled `<input type="file">`, accessible `:focus-visible` and `:user-invalid` states, themed dark scrollbars, and responsive touch/forced-colors/reduced-motion support.
  - Replaced inline `style="..."` layout hacks in `nas200.cgi` with semantic utility/component classes.

---

## [v2.3.0-linux6.12] (Beta) — 2026-12-23

### Added
- Initial **Linux 6.12 LTS** + **Buildroot 2026.02.3** (musl / GCC 14.3) firmware for the Linksys NAS200 (RDC R3210-G i486SX, 32 MiB RAM, 8 MiB NOR flash) producing exact 8 MiB Sercomm `.bin` upgrade images (`mkimage-nas200.py`).
- Platform board patch (`0001-x86-rdc321x-linksys-nas200-platform.patch`) enabling i486SX `MATH_EMULATION`, RedBoot legacy boot-protocol `0x0201` compatibility, 4-partition CFI NOR flash (`mtd3` RO), PCI IRQ routing, GPIO LEDs/fan/buzzer/buttons, power-off, and Seiko S-35390A I²C RTC.
- Modern LAN file sharing: **NFSv3** (`nfs-utils 2.8.6`, 32 KiB RPC cap, `sync`/`async`), **Dropbear SSH / SCP / SFTP** (`gesftpserver`, `curve25519` + `chacha20-poly1305`), and **rsync 3.4.3 / `rsyncd`**.
- **>2 TB Storage & RAID**: 4K-aligned GPT (`sgdisk`), 64-bit `ext4`/`ext3` (`noatime,nodiratime,commit=60`), `mdadm 4.3` RAID 0/1, USB 2.0 hot-plug (`mdev -d`, FAT32/exFAT), 16 MiB ZRAM + 256 MiB disk swapfile.
- Boot-order NTP step-sync (`S42ntp`, DHCP option 42, RTC writeback, cron watchdog), zero-dependency C mDNS (`nas200-mdnsd`), periodic RAID/SMART/temp health monitor, hardware watchdog, and CLI monitoring tools (`htop`, `iftop`, `ncdu`).
- Private-LAN-only security defaults (RFC1918 HTTP IP ACL, hashed `/etc/httpd.conf`, CSRF protection, hardened `nas200-sftp-shell`, kernel `sysctl` hardening; legacy FTP, Samba, Telnet, UPnP, DDNS, and XFS removed).
