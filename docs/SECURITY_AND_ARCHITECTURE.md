# Security Model & Hardware Architecture

## 1. Security Defaults & Hardening

This firmware is explicitly designed for **trusted private local networks (RFC1918 LANs)** and removes legacy remote-access and cleartext file-sharing surfaces.

### Removed Legacy Attack Surface
- **No FTP** (`bftpd` / BusyBox `ftpd` removed)
- **No Samba / SMBv1** (removed)
- **No Telnet** (removed)
- **No UPnP, DDNS, or WAN remote-access hooks**

### Web Management UI Hardening (`httpd` + CGIs)
- **Private-LAN IP ACL**: BusyBox `httpd` (`CONFIG_FEATURE_HTTPD_ACL_IP=y`) enforces `/etc/httpd.conf` allow rules strictly for `127.0.0.1`, `10.0.0.0/8`, `172.16.0.0/12`, and `192.168.0.0/16`, with `D:*` denying all non-LAN clients.
- **Hashed Credentials**: Default `admin` password is stored as an MD5 crypt hash (`$1$...`) in `/etc/httpd.conf` (mode `0600`), never plaintext.
- **Default-Password Alert**: Dashboard displays a prominent warning banner until both the Web UI `admin` and SSH `root` passwords have been changed.
- **CSRF Protection**: `S60httpd` generates a fresh per-boot 128-bit random token (`/var/run/nas200-csrf.token`, mode `0600`). Every POST form in `nas200.cgi` as well as the streaming multipart upload CGIs (`upgrade.cgi`, `restore.cgi`) verify both the constant-time CSRF token and same-origin `Origin`/`Referer` headers, enforce `POST` method, and run under `umask(0077)`.
- **Security Headers & Output Escaping**: Every CGI (`nas200.cgi`, `upgrade.cgi`, `restore.cgi`) emits `Content-Security-Policy`, `X-Frame-Options: DENY`, `X-Content-Type-Options: nosniff`, `Referrer-Policy: no-referrer`, and `Cache-Control: no-store`. All dynamic values, form defaults, drive/user metadata, and streaming command output are HTML-escaped (`&`, `<`, `>`, `"`, `'`) to prevent reflected and stored XSS.
- **Strict Server-Side Input Filtering & Bounds Enforcement**:
  - Query tabs (`tab`) and action names are allowlisted; POST bodies enforce strict numeric `Content-Length` (`1..65536` bytes) and strip NUL/control characters during URL decoding.
  - Network and system fields enforce RFC 1123 hostnames (`1..63` chars), bounded POSIX timezones, validated IPv4 addresses, contiguous subnet masks, IPv4/CIDR subnets, NTP/SMTP hostnames (blocking leading `-` option injection into `ntpd`/`sendmail`), email format, and port ranges (`1..65535`).
  - Passwords enforce printable ASCII (`4..128` chars, no newlines/control characters, preventing `chpasswd` multi-line injection); usernames enforce `^[a-z][a-z0-9_-]{0,31}$` and block reserved system accounts; SSH public keys enforce strict single-line key-type + base64 validation (`<= 4096` chars) and reject OpenSSH option prefixes (such as `command=`).
  - NFSv3 exports must reside under `/mnt/nas` with no `..` traversal, allow only valid IPv4 or IPv4/CIDR subnets (no `*` wildcards), and deduplicate via fixed-prefix matching (no regex injection).
  - `rsyncd.conf` edits (`<= 8 KiB`) validate every `hosts allow` CIDR and reject `pre-xfer`/`post-xfer`/`early exec` hooks, `&include`/`&merge`, `secrets file`, `use chroot = no`, module `path` outside `/mnt/nas`, and `pid`/`log`/`lock file` outside `/var/run` or `/var/log`.
  - Hardware, storage, and backup handlers enforce numeric bounds (`fan_off_min`/`hdd_spindown` `0..1440`, `disk_full_pct` `50..99`, `swap_mb` `32..512`, `nfs_threads` `1..4`), allowlist hardware test commands (`beep|fan_on|fan_off`), allowlist filesystems (`ext4|ext3|vfat`) and whole-disk vs partition devices, validate 5-field cron schedules, and reject identical or non-`/mnt/nas` backup paths.
  - Config restore archives (`nas200-config import`) reject absolute paths, `..` traversal, non-allowlisted paths outside the NAS200 config set, and any symlinks/hardlinks/device nodes; `nas200-config` runs under `umask 077` so temporary archives containing `/etc/shadow` and SSH host keys are `0600`.

### SSH / SFTP & System Hardening
- **Dropbear SSH**: Compiled with `DROPBEAR_SVR_LOCALTCPFWD=0`, `DROPBEAR_SVR_REMOTETCPFWD=0`, `DROPBEAR_SVR_AGENTFWD=0`, `DROPBEAR_3DES=0`, `DROPBEAR_DSS=0`, `DROPBEAR_SHA1_HMAC=0`, and launched with `-j -k -I 1800` (runtime port-forwarding block + 30-min idle timeout). Host key directory `/etc/dropbear` is `0700`, key files `0600`, persisted across reboots in `mtd2`.
- **Hardened SFTP-Only Shell (`/usr/sbin/nas200-sftp-shell`)**: Never invokes `sh -c`; accepts only exact `sftp-server` invocations or validated `scp` transfer flags without shell metacharacters or `..` traversal.
- **SSH Public Keys (`nas200-users addkey`)**: Validates key prefixes (`ssh-ed25519`, `ssh-rsa`, `ecdsa-sha2-nistp*`, `sk-ssh-*`) and rejects multi-line injection.
- **Kernel `sysctl` Hardening (`/etc/sysctl.conf`)**: `rp_filter=1`, `accept_redirects=0`, `send_redirects=0`, `accept_source_route=0`, `icmp_echo_ignore_broadcasts=1`, `tcp_syncookies=1`, `kernel.dmesg_restrict=1`, `kernel.kptr_restrict=2`, `fs.protected_hardlinks=1`, `fs.protected_symlinks=1`.

> [!NOTE]
> **HTTP Transport Limitation**: The Web UI uses HTTP Basic Auth over plain HTTP to stay within the 8 MiB NOR flash and 32 MiB RAM / i486SX CPU limits. Always keep the NAS200 strictly on a trusted private LAN, or tunnel Web UI access over SSH from another host (`ssh` is not forwarded by Dropbear; manage via LAN or local terminal).

---

## 2. Hardware & Flash Architecture

- **SoC**: RDC R3210-G (i486SX-class 32-bit x86, no FPU, no TSC, no `CMPXCHG8B`, no speculative execution)
- **RAM**: 32 MiB SDRAM
- **Ethernet**: RDC R6040 10/100 Mbps MAC (`r6040.ko`), factory MAC read from `mtd3` offset `0x1f9f0` (`0x7ff9f0` in flash)
- **SATA**: Silicon Image SiL3512 dual-port PCI SATA-I controller (`sata_sil.ko`)
- **USB**: RDC PCI OHCI/EHCI USB 2.0 host controller (`ohci-pci.ko`, `ehci-pci.ko`, `usb-storage.ko`)
- **RTC**: Seiko S-35390A I²C real-time clock on GPIO 15/16 (`i2c-gpio.ko`, `rtc-s35390a.ko`)
- **Flash**: 8 MiB CFI 16-bit NOR flash at `0xff800000`

### Flash Partition Layout

| Partition | Offset | Size | Access | Contents |
|---|---|---|---|---|
| `mtd0` (`Kernel`) | `0x000000` | `0x1c0000` (1.75 MiB) | RW | XZ-compressed Linux 6.12 LTS `bzImage` |
| `mtd1` (`RootFS`) | `0x1c0000` | `0x600000` (6.00 MiB) | RW | ZSTD-compressed SquashFS + 70-byte Sercomm PID trailer (`0x7bffba`) |
| `mtd2` (`Config`) | `0x7c0000` | `0x020000` (128 KiB) | RW | `nas200-config` `tar.gz` archive (64-byte header + MD5) + image MD5 (`0x7dffe0`) |
| `mtd3` (`RedBoot`) | `0x7e0000` | `0x020000` (128 KiB) | **RO** | Stock RedBoot bootloader, PID (`0x7ff9a0`), factory MAC (`0x7ff9f0`) |

### Linux 6.12 Platform Patch (`br2-nas200/board/linksys/nas200/patches/linux/0001-x86-rdc321x-linksys-nas200-platform.patch`)

1. **i486SX FPU Emulation**: Fixes `X86_RDC321X` to `select M486SX` so `CONFIG_MATH_EMULATION=y` builds cleanly on Linux 6.12.
2. **Legacy RedBoot x86 Boot Protocol Fix (`head_32.S`)**: Stock NAS200 RedBoot passes x86 boot protocol `0x0201` (`< 0x020a`), leaving modern `boot_params` fields (`init_size`, `ext_ramdisk_image`, etc.) uninitialized. The early decompression stub zeroes `boot_params[0x230..0xfff]` and supplies compile-time `BP_init_size` when `hdr.version < 0x020a`.
3. **Board Driver (`arch/x86/platform/nas200/nas200.c`)**:
   - Gated on RDC R3210 PCI southbridge (`17f3:6030`) so the same kernel also boots cleanly in QEMU.
   - Programs PCI IRQ routing and edge triggers (IRQs 6, 7, 12).
   - Registers the 4-partition CFI NOR flash (`mtd3` RedBoot forced read-only).
   - Registers `pm_power_off` via GPIO 55 + GPIO 17.
   - Exposes all 9 front-panel LEDs, cooling fan (GPIO 57), and buzzer (GPIO 53) via `leds-gpio`.
   - Registers bit-banged I²C (GPIO 15/16) + `s35390a` RTC and evdev input buttons (Power, Reset, Backup, USB1/USB2 eject).

### Read-Only RootFS + Writable Overlay Design
- `/` is a read-only ZSTD SquashFS mounted from `mtd1` (cannot be corrupted by sudden power cuts).
- At boot (`rcS`), `/etc` (2 MiB) and `/root` (256 KiB) are mounted on `tmpfs` and seeded from `/etc.default`, then `/usr/sbin/nas200-config load` restores persistent settings from `mtd2`.
- All changes made via the Web UI or CLI tools (`nas200-config save`) are atomically written back to `mtd2` via `flashcp` with an MD5 integrity header.
