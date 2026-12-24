# User & Operations Guide

## 1. Accessing the NAS200

- **Web Management UI**: `http://nas200.local/` (mDNS zero-conf) or `http://<lan-ip>/`
  - Default credentials: `admin` / `admin` (change under **System & Hardware**)
- **SSH / SCP / SFTP**: `ssh root@nas200.local`
  - Default credentials: `root` / `admin` (change under **Users & SSH/SFTP**)
- **mDNS Discovery**: `nas200-mdnsd` automatically advertises `<hostname>.local` plus `_http._tcp`, `_ssh._tcp`, `_sftp-ssh._tcp`, and `_nfs._tcp` on your LAN (can be toggled under **Network**).

---

## 2. Storage, >2 TB GPT Drives, RAID & Swapfile

### Formatting Drives (>2 TB Ready)
- Open **Storage & RAID**.
- All single-drive and RAID formats write a **4K-aligned GPT partition table** (`sgdisk`, 2048-sector alignment), supporting **3 TB, 4 TB, 8 TB, 12 TB, and 16 TB+** drives.
- New `ext4` volumes are formatted with `-O 64bit,metadata_csum -m 1 -i 65536 -E lazy_itable_init=1,lazy_journal_init=1` and mounted with `noatime,nodiratime,commit=60` for maximum throughput and minimal disk thrashing on i486SX.
- Two SATA bays can be combined into **RAID 1 (mirroring)** or **RAID 0 (striping)** using `mdadm` v1.2 metadata.
- **Shared Folders & Permissions**: Create/manage folders under `/mnt/nas/volume1`, `/mnt/nas/volume2`, or `/mnt/nas/raid` with owner and permission presets (`0775`, `0755`, `0770`, `0700`, `0777`) and live folder sizes directly from **Storage & RAID**.
- **RAID-1 Maintenance & Drive Spin-Down**: View live `/proc/mdstat` and `mdadm --detail /dev/md0` array status/rebuild progress, add a replacement SATA drive to a degraded `/dev/md0` mirror, trigger a RAID-1 integrity scrub, or spin down idle drives immediately from **Storage & RAID**.

### ZRAM & 256 MiB Disk Swapfile (Important for >2 TB `e2fsck`)
- **ZRAM**: A **16 MiB LZO-RLE ZRAM** compressed swap device (priority `100`) is automatically active at boot, keeping day-to-day operations fast without spinning up the HDD.
- **Disk Swapfile**: Running `e2fsck` on a multi-TB drive can exceed 32 MiB RAM. Click **Enable 256 MiB Swapfile** under **Storage & RAID** (priority `10`, stored as `.nas200.swap` on your mounted NAS volume and auto-enabled on boot).

### USB 2.0 Hot-Plug & One-Touch Backup
- Plugging in a FAT32, exFAT, ext4, or ext3 USB drive automatically mounts it at `/mnt/nas/usb1` or `/mnt/nas/usb2` via `mdev -d` and lights the front USB LED.
- Always click **Eject USB 1 / 2** (or run `nas200-storage eject-usb 1`) before unplugging.
- Press the front **Backup** button (or configure a cron schedule under **Rsync & Backup**) to trigger `/usr/sbin/nas200-backup run`.

---

## 3. NFSv3 File Shares

Configure exports under **NFSv3 Shares** (restricted to paths under `/mnt/nas/`).

- **Client mount (Linux / macOS)**:
  ```bash
  sudo mount -t nfs -o vers=3 nas200.local:/mnt/nas/volume1 /mnt/nas200
  ```
- **Persistent `/etc/fstab` entry**:
  ```text
  nas200.local:/mnt/nas/volume1  /mnt/nas200  nfs  vers=3,_netdev  0  0
  ```
- **`sync` vs `async` write mode**:
  - `sync` (default): Safest against sudden power loss.
  - `async`: Typically **3–5× faster NFSv3 writes** on the slow i486SX CPU; recommended only when the NAS200 is on a UPS.

---

## 4. SSH, SFTP, SCP & Rsync

- **SFTP / SCP**: Connect with any SFTP client (FileZilla, WinSCP, `sftp`, `scp`, Finder/Nautilus `sftp://`).
- **Restricted SFTP-only users**: Create non-root users under **Users & SSH/SFTP** with mode **SFTP / SCP Only** — they are confined to `/usr/sbin/nas200-sftp-shell` with no interactive shell access.
- **SSH Passwords & Public Keys**: Update passwords and add/delete individual authorized SSH keys for `root` **and** any non-root SFTP/SSH user directly from **Users & SSH/SFTP**.
- **Fastest LAN Rsync (bypasses SSH crypto & delta CPU overhead)**:
  1. Enable **Rsync Daemon** and configure **Allowed LAN Subnets** (`hosts allow`) under **Rsync & Backup**.
  2. From a LAN client:
     ```bash
     rsync -aW --inplace /path/to/source/ rsync://nas200.local:873/volume1/
     ```
  3. Or over SSH (uses fast `curve25519` + `chacha20-poly1305`):
     ```bash
     rsync -aW -e ssh /path/to/source/ root@nas200.local:/mnt/nas/volume1/
     ```

---

## 5. Time Sync (NTP & Hardware RTC)

- `S42ntp` runs right after `S40network` and **before** NFSv3, `rsyncd`, and `crond`, stepping the clock accurately from up to 5 fallback peers (plus any DHCP option 42 LAN NTP server) and immediately updating the Seiko S-35390A hardware RTC (`/dev/rtc0`).
- If the NAS boots while your router/WAN is offline, a build-time sanity floor avoids 1970 timestamps and a 15-minute cron watchdog (`nas200-ntp ensure`) automatically syncs once connectivity returns.
- Force an immediate sync anytime via **System & Hardware → Sync Time Now** (or `nas200-ntp sync`), or set UTC time + RTC manually using **Use Browser UTC Time** on air-gapped LANs without NTP.

---

## 6. Monitoring, Health Alerts & CLI Tools

- **Background Health Monitor (`nas200-health`)**: Runs every 15 minutes via `crond` (without waking spun-down drives) to check RAID array state, SMART overall health, drive temperatures (warn ≥ 55 °C, critical ≥ 65 °C), and volume fullness. Alerts appear on the Dashboard, trigger the buzzer on critical faults, and can email via a LAN SMTP relay (**System & Hardware**, with a one-click **Send Test Email** button).
- **System Logs, Active Clients & Diagnostic Bundle**: View the in-memory `syslog` (`logread`), active NFSv3 mounts (`showmount -a`), active SSH/HTTP/Rsync/NFS TCP connections, and running processes under **Logs & SMART**, or click **Download Diagnostic Bundle (.txt)** for a one-click sanitized troubleshooting report (passwords, `/etc/shadow`, `/etc/httpd.conf`, and SSH keys are excluded).
- **SMART Self-Tests**: Trigger short or long SMART self-tests per drive under **Storage & RAID** and view results under **Logs & SMART**.
- **Hardware Watchdog**: Enabled by default (`rdc321x_wdt` + BusyBox `watchdog`); automatically reboots the NAS200 if the kernel ever hangs.
- **Config Backup & Restore**: Download `.tar.gz` config archives or upload one to restore under **System & Hardware** (or `nas200-config export` / `import` via SSH).
- **Interactive CLI & Benchmark Tools** (over SSH):
  - `htop` — interactive CPU, RAM/ZRAM, and process monitor
  - `iftop -i eth0` — live LAN bandwidth monitor by host/port
  - `ncdu /mnt/nas/volume1` — fast interactive disk usage analyzer
  - `iperf3 -s` — lightweight TCP/UDP network throughput server (run `iperf3 -c nas200.local` from a LAN client)
