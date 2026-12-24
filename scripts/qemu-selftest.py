#!/usr/bin/env python3
"""
Automated live QEMU (i486, 32 MiB RAM) security & functional regression suite
for Linksys NAS200 Updated Firmware.

Usage:
  make selftest
  (or inside nas200-builder container: python3 /work/scripts/qemu-selftest.py)
"""
import base64
import io
import os
import re
import subprocess
import sys
import tarfile
import time
import urllib.parse
import urllib.request

WORKDIR = os.environ.get("NAS200_WORKDIR", "/work")
KERNEL = os.path.join(WORKDIR, "output/images/bzImage")
ROOTFS = os.path.join(WORKDIR, "output/images/rootfs.squashfs")
PORT = int(os.environ.get("NAS200_TEST_PORT", "18080"))
BASE = f"http://127.0.0.1:{PORT}"
AUTH = "Basic " + base64.b64encode(b"admin:admin").decode()


def http_req(path, data=None, headers=None):
    hdrs = {"Authorization": AUTH}
    if headers:
        hdrs.update(headers)
    req = urllib.request.Request(BASE + path, data=data, headers=hdrs)
    with urllib.request.urlopen(req, timeout=20) as r:
        return r.status, dict(r.headers), r.read()


def http_text(path, data=None, headers=None):
    st, hdrs, raw = http_req(path, data=data, headers=headers)
    return st, hdrs, raw.decode("utf-8", "replace")


def post_form(tab, fields):
    body = urllib.parse.urlencode(fields).encode()
    return http_text(
        f"/cgi-bin/nas200.cgi?tab={tab}",
        data=body,
        headers={
            "Content-Type": "application/x-www-form-urlencoded",
            "Origin": BASE,
        },
    )


def upload_multipart(path, fieldname, filename, content_bytes):
    bnd = "----NAS200TestBoundary1234"
    body = (
        f"--{bnd}\r\n"
        f'Content-Disposition: form-data; name="{fieldname}"; filename="{filename}"\r\n'
        f"Content-Type: application/octet-stream\r\n\r\n"
    ).encode() + content_bytes + f"\r\n--{bnd}--\r\n".encode()
    return http_text(
        path,
        data=body,
        headers={
            "Content-Type": f"multipart/form-data; boundary={bnd}",
            "Origin": BASE,
        },
    )


def extract_msg(html):
    m = re.search(r'<div class="msg">(.*?)</div>', html, re.S)
    return m.group(1) if m else ""


def main():
    if not (os.path.isfile(KERNEL) and os.path.isfile(ROOTFS)):
        print(f"ERROR: Missing built images ({KERNEL} / {ROOTFS}). Run 'make image' first.")
        sys.exit(1)

    qemu = subprocess.Popen(
        [
            "qemu-system-i386",
            "-cpu", "486",
            "-m", "32",
            "-nographic",
            "-kernel", KERNEL,
            "-drive", f"file={ROOTFS},format=raw,if=ide,snapshot=on",
            "-append", "console=ttyS0,38400 root=/dev/sda rootfstype=squashfs ro",
            "-netdev", f"user,id=net0,hostfwd=tcp:127.0.0.1:{PORT}-:80",
            "-device", "e1000,netdev=net0",
        ],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )

    fails = []
    passed = 0

    def check(name, cond, detail=""):
        nonlocal passed
        if cond:
            passed += 1
            print(f"[PASS] {name}")
        else:
            print(f"[FAIL] {name} :: {detail}")
            fails.append((name, detail))

    try:
        ready = False
        for _ in range(100):
            try:
                st, _, body = http_text("/cgi-bin/nas200.cgi?tab=status")
                if st == 200 and "Linksys NAS200" in body:
                    ready = True
                    break
            except Exception:
                time.sleep(0.5)
        if not ready:
            print("ERROR: QEMU httpd did not become ready in time.")
            sys.exit(1)

        # 1. Security headers & CSRF extraction
        st, hdrs, body = http_text("/cgi-bin/nas200.cgi?tab=system")
        hdrs_lc = {k.lower(): v for k, v in hdrs.items()}
        check("CSP header present", "default-src 'self'" in hdrs_lc.get("content-security-policy", ""), hdrs_lc)
        check("X-Frame-Options DENY", hdrs_lc.get("x-frame-options") == "DENY", hdrs_lc)
        m = re.search(r'name="csrf" value="([a-f0-9]{32})"', body)
        check("CSRF token extracted (32 hex)", bool(m))
        csrf = m.group(1)
        check("restore.cgi form carries CSRF query param", f"/cgi-bin/restore.cgi?csrf={csrf}" in body)

        st, _, up_body = http_text("/cgi-bin/nas200.cgi?tab=upgrade")
        check("upgrade.cgi form carries CSRF query param", f"/cgi-bin/upgrade.cgi?csrf={csrf}" in up_body)

        st, chdrs, css_body = http_text("/style.css")
        check("Stylesheet /style.css serves modern layered CSS", st == 200 and "@layer reset" in css_body and "color-scheme: dark" in css_body)

        # 2. All tabs render cleanly (including Logs diagnostic link & Storage RAID panel)
        for t in ("status", "storage", "nfs", "backup", "users", "network", "system", "logs", "upgrade"):
            st, _, tb = http_text(f"/cgi-bin/nas200.cgi?tab={t}")
            check(f"Tab '{t}' renders HTTP 200", st == 200 and "Linksys NAS200" in tb)
            if t == "logs":
                check("Logs tab has Diagnostic Bundle link", "tab=diag_bundle" in tb)
            if t == "storage":
                check("Storage tab has RAID-1 Maintenance card", "RAID-1 Maintenance" in tb)

        # 3. Diagnostic bundle download + sanitization + iperf3 check
        st, dhdrs, dbody = http_text("/cgi-bin/nas200.cgi?tab=diag_bundle")
        dhdrs_lc = {k.lower(): v for k, v in dhdrs.items()}
        check("Diagnostic bundle HTTP 200 text/plain", st == 200 and "text/plain" in dhdrs_lc.get("content-type", ""))
        check("Diagnostic bundle attachment header", "nas200-diagnostics.txt" in dhdrs_lc.get("content-disposition", ""))
        check("Diagnostic bundle reports v2.4.0-linux6.12", "2.4.0-linux6.12" in dbody, dbody[:300])
        check("Diagnostic bundle contains iperf3 version", "iperf 3." in dbody, dbody[:400])
        check("Diagnostic bundle contains kernel & memory sections", "--- MEMORY & SWAP ---" in dbody and "--- DMESG" in dbody)
        check("Diagnostic bundle excludes password hashes & private keys",
              "$1$" not in dbody and "$5$" not in dbody and "PRIVATE KEY" not in dbody)

        # 4. Invalid tab / reflected XSS attempt
        _, _, xbody = http_text("/cgi-bin/nas200.cgi?tab=../../etc/passwd%3Cscript%3Ealert(1)%3C/script%3E")
        check("Invalid tab falls back to Dashboard without XSS", "<script>alert(1)" not in xbody and "Dashboard" in xbody)

        # 5. Missing / wrong CSRF rejected
        _, _, b = post_form("system", {"csrf": "deadbeef", "action": "hw_test", "hw_cmd": "beep"})
        check("Bad CSRF rejected", "Security check failed" in extract_msg(b), extract_msg(b))

        # 6. save_system rejections & valid submission
        for label, fields, expect in [
            ("Hostname leading '-'", {"hostname": "-evil", "tz": "UTC0", "ntp_enable": "1", "ntp_server": "pool.ntp.org", "web_port": "80"}, "Invalid hostname"),
            ("Hostname with dot", {"hostname": "bad.host", "tz": "UTC0", "ntp_enable": "1", "ntp_server": "pool.ntp.org", "web_port": "80"}, "Invalid hostname"),
            ("TZ leading '-'", {"hostname": "nas200", "tz": "-UTC0", "ntp_enable": "1", "ntp_server": "pool.ntp.org", "web_port": "80"}, "Invalid POSIX timezone"),
            ("NTP option injection '-p'", {"hostname": "nas200", "tz": "UTC0", "ntp_enable": "1", "ntp_server": "-p evil.com", "web_port": "80"}, "Invalid NTP"),
            ("Web port 99999", {"hostname": "nas200", "tz": "UTC0", "ntp_enable": "1", "ntp_server": "pool.ntp.org", "web_port": "99999"}, "Invalid Web UI port"),
            ("Web port 0", {"hostname": "nas200", "tz": "UTC0", "ntp_enable": "1", "ntp_server": "pool.ntp.org", "web_port": "0"}, "Invalid Web UI port"),
            ("Valid system settings (EST5EDT)", {"hostname": "nas200-sec", "tz": "EST5EDT,M3.2.0/2,M11.1.0/2", "ntp_enable": "1", "ntp_server": "pool.ntp.org 192.168.1.1", "web_port": "80"}, "saved to flash"),
        ]:
            _, _, b = post_form("system", {"csrf": csrf, "action": "save_system", **fields})
            msg = extract_msg(b)
            check(f"save_system: {label}", expect in msg, msg)

        # 7. save_network rejections
        for label, fields, expect in [
            ("Bad IPv4 999.1.2.3", {"net_mode": "static", "net_ip": "999.1.2.3", "net_mask": "255.255.255.0", "net_gw": "", "net_dns": "1.1.1.1", "mdns_enable": "1"}, "Invalid static IPv4"),
            ("Leading-zero IPv4", {"net_mode": "static", "net_ip": "192.168.01.5", "net_mask": "255.255.255.0", "net_gw": "", "net_dns": "1.1.1.1", "mdns_enable": "1"}, "Invalid static IPv4"),
            ("Non-contiguous netmask", {"net_mode": "static", "net_ip": "192.168.1.77", "net_mask": "255.0.255.0", "net_gw": "", "net_dns": "1.1.1.1", "mdns_enable": "1"}, "Invalid subnet mask"),
            ("Bad DNS IP", {"net_mode": "dhcp", "net_ip": "192.168.1.77", "net_mask": "255.255.255.0", "net_gw": "", "net_dns": "1.1.1.999", "mdns_enable": "1"}, "Invalid DNS"),
        ]:
            _, _, b = post_form("network", {"csrf": csrf, "action": "save_network", **fields})
            msg = extract_msg(b)
            check(f"save_network: {label}", expect in msg, msg)

        # 8. save_health option injection rejections
        for label, fields, expect in [
            ("SMTP leading '-'", {"health_enable": "1", "alert_smtp": "-evil:25", "alert_from": "nas200@local", "alert_email": "a@b.lan"}, "Invalid LAN SMTP"),
            ("Email leading '-'", {"health_enable": "1", "alert_smtp": "192.168.1.2:25", "alert_from": "nas200@local", "alert_email": "-x@b.lan"}, "Invalid Alert Recipient"),
            ("Bad SMTP port 70000", {"health_enable": "1", "alert_smtp": "192.168.1.2:70000", "alert_from": "nas200@local", "alert_email": "a@b.lan"}, "Invalid LAN SMTP"),
            ("Valid health settings", {"health_enable": "1", "alert_smtp": "192.168.1.2:25", "alert_from": "nas200@local", "alert_email": "admin@lan.home"}, "settings saved"),
        ]:
            _, _, b = post_form("system", {"csrf": csrf, "action": "save_health", **fields})
            msg = extract_msg(b)
            check(f"save_health: {label}", expect in msg, msg)

        # 9. Passwords, users & SSH key validation
        for label, tab, action, fields, expect in [
            ("Short admin pass", "system", "save_admin_pass", {"admin_pass": "abc"}, "Invalid admin password"),
            ("Leading '-' admin pass", "system", "save_admin_pass", {"admin_pass": "-badpass"}, "cannot start with"),
            ("Short user pass", "users", "save_user_pass", {"pw_user": "root", "root_pass": "123"}, "Invalid password"),
            ("Uppercase username rejected", "users", "add_user", {"username": "BadUser", "password": "goodpass\nroot:hacked", "mode": "sftp", "homedir": "/mnt/nas"}, "Invalid username"),
            ("Reserved user admin", "users", "add_user", {"username": "admin", "password": "goodpass1", "mode": "sftp", "homedir": "/mnt/nas"}, "Reserved system username"),
            ("Valid user alice", "users", "add_user", {"username": "alice", "password": "SafePass123", "mode": "sftp", "homedir": "/mnt/nas"}, "User alice added"),
            ("SSH key command= option injection", "users", "add_ssh_key", {"key_user": "alice", "pubkey": 'command="/bin/sh" ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAIMockKeyData123456789012345678901234'}, "Invalid SSH public key"),
            ("Valid SSH key", "users", "add_ssh_key", {"key_user": "alice", "pubkey": "ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAIMockKeyData123456789012345678901234 alice@lan"}, "SSH key added"),
            ("Delete SSH key line 0", "users", "del_ssh_key", {"key_user": "alice", "key_line": "0"}, "Invalid SSH key line"),
            ("Delete SSH key line 1", "users", "del_ssh_key", {"key_user": "alice", "key_line": "1"}, "removed"),
            ("Delete user alice", "users", "del_user", {"username": "alice"}, "removed"),
        ]:
            _, _, b = post_form(tab, {"csrf": csrf, "action": action, **fields})
            msg = extract_msg(b)
            check(f"auth/users: {label}", expect in msg, msg)

        # 10. NFS export validation
        for label, action, fields, expect in [
            ("Wildcard subnet '*'", "add_nfs_export", {"exp_path": "/mnt/nas/volume1", "exp_subnet": "*", "exp_rw": "rw", "exp_squash": "root_squash", "exp_sync": "sync"}, "Invalid allowed subnet"),
            ("Path traversal /etc", "add_nfs_export", {"exp_path": "/etc", "exp_subnet": "192.168.1.0/24", "exp_rw": "rw", "exp_squash": "root_squash", "exp_sync": "sync"}, "must be under /mnt/nas"),
            ("Valid export", "add_nfs_export", {"exp_path": "/mnt/nas/volume1", "exp_subnet": "192.168.1.0/24", "exp_rw": "rw", "exp_squash": "root_squash", "exp_sync": "sync"}, "Added NFSv3 export"),
            ("Delete line 0", "del_nfs_export", {"line_no": "0"}, "Invalid export line"),
        ]:
            _, _, b = post_form("nfs", {"csrf": csrf, "action": action, **fields})
            msg = extract_msg(b)
            check(f"nfs: {label}", expect in msg, msg)

        # 11. Rsyncd config & allowlist validation
        for label, rallow, rconf, expect in [
            ("Bad allow CIDR", "999.0.0.0/24", "[v]\npath = /mnt/nas/volume1\n", "Invalid allowed subnet"),
            ("pre-xfer exec rejected", "192.168.0.0/16", "pre-xfer exec = /bin/sh\n", "Rejected rsyncd.conf"),
            ("&include rejected", "192.168.0.0/16", "&include /etc/shadow\n", "Rejected rsyncd.conf"),
            ("use chroot = no rejected", "192.168.0.0/16", "use chroot = no\n", "Rejected rsyncd.conf"),
            ("secrets file rejected", "192.168.0.0/16", "secrets file = /etc/shadow\n", "Rejected rsyncd.conf"),
            ("path = /etc rejected", "192.168.0.0/16", "[evil]\npath = /etc\n", "must stay under /mnt/nas"),
            ("log file = /etc/passwd rejected", "192.168.0.0/16", "log file = /etc/passwd\n", "under /var/run or /var/log"),
            ("Valid rsyncd.conf", "192.168.1.0/24 10.0.0.0/8", "use chroot = yes\npid file = /var/run/rsyncd.pid\n[v1]\npath = /mnt/nas/volume1\n", "configuration saved"),
        ]:
            _, _, b = post_form(
                "backup",
                {"csrf": csrf, "action": "save_rsyncd", "rsyncd_enable": "0", "rsyncd_port": "873", "rsyncd_allow": rallow, "rsyncd_conf": rconf},
            )
            msg = extract_msg(b)
            check(f"rsyncd: {label}", expect in msg, msg)

        # 12. Hardware, storage & backup bounds
        for label, tab, action, fields, expect in [
            ("hw_test disallowed cmd", "system", "hw_test", {"hw_cmd": "upgrading"}, "Invalid hardware test"),
            ("hw_test allowed beep", "system", "hw_test", {"hw_cmd": "beep"}, "Executed hardware command: beep"),
            ("swap_on 99999 rejected", "storage", "swap_on", {"swap_mb": "99999"}, "Invalid swapfile size"),
            ("hardware disk_full_pct 10 rejected", "system", "save_hardware", {"smart_fan": "1", "fan_off_min": "20", "hdd_spindown": "30", "disk_full_pct": "10", "zram_enable": "1", "watchdog_enable": "1"}, "Invalid disk full"),
            ("format_single partition rejected", "storage", "format_single", {"dev": "/dev/sda1", "fstype": "ext4"}, "Invalid target disk"),
            ("format_single xfs rejected", "storage", "format_single", {"dev": "/dev/sda", "fstype": "xfs"}, "Invalid filesystem type"),
            ("smart_test md0 rejected", "storage", "smart_test", {"dev": "/dev/md0", "mode": "short"}, "Invalid block device"),
            ("backup src=/etc rejected", "backup", "save_backup", {"backup_src": "/etc", "backup_dst": "/mnt/nas/volume2", "backup_delete": "0", "backup_cron": ""}, "valid path under /mnt/nas"),
            ("backup src==dst rejected", "backup", "save_backup", {"backup_src": "/mnt/nas/volume1", "backup_dst": "/mnt/nas/volume1", "backup_delete": "0", "backup_cron": ""}, "cannot be identical"),
            ("create_folder XSS name rejected", "storage", "create_folder", {"folder_base": "/mnt/nas/volume1", "folder_name": "<script>x</script>", "folder_owner": "root", "folder_mode": "0775"}, "Invalid folder name"),
        ]:
            _, _, b = post_form(tab, {"csrf": csrf, "action": action, **fields})
            msg = extract_msg(b)
            check(f"misc: {label}", expect in msg, msg)

        # 13. restore.cgi & upgrade.cgi CSRF + malicious tar rejection + valid restore
        st, hdrs, rbody = upload_multipart("/cgi-bin/restore.cgi", "config", "x.tgz", b"dummy")
        check("restore.cgi rejects missing CSRF", "invalid CSRF token" in rbody, rbody)
        check("restore.cgi sets CSP header", "default-src 'self'" in {k.lower(): v for k, v in hdrs.items()}.get("content-security-policy", ""))

        st, hdrs, ubody = upload_multipart("/cgi-bin/upgrade.cgi", "firmware", "x.bin", b"dummy")
        check("upgrade.cgi rejects missing CSRF", "invalid CSRF token" in ubody, ubody)
        check("upgrade.cgi sets CSP header", "default-src 'self'" in {k.lower(): v for k, v in hdrs.items()}.get("content-security-policy", ""))

        buf = io.BytesIO()
        with tarfile.open(fileobj=buf, mode="w:gz") as tf:
            ti = tarfile.TarInfo("etc/init.d/<evil>")
            data = b"#!/bin/sh\n"
            ti.size = len(data)
            tf.addfile(ti, io.BytesIO(data))
        _, _, rbody = upload_multipart(f"/cgi-bin/restore.cgi?csrf={csrf}", "config", "evil.tgz", buf.getvalue())
        check(
            "restore.cgi rejects non-allowlisted tar path & escapes HTML",
            "Disallowed file path" in rbody and "&lt;evil&gt;" in rbody and "<evil>" not in rbody,
            rbody,
        )

        buf2 = io.BytesIO()
        with tarfile.open(fileobj=buf2, mode="w:gz") as tf:
            ti = tarfile.TarInfo("etc/nas200/evil_link")
            ti.type = tarfile.SYMTYPE
            ti.linkname = "/etc/init.d/rcS"
            tf.addfile(ti)
        _, _, rbody = upload_multipart(f"/cgi-bin/restore.cgi?csrf={csrf}", "config", "sym.tgz", buf2.getvalue())
        check("restore.cgi rejects symlink in config tar", "Unsafe non-regular file entry" in rbody, rbody)

        _, _, real_cfg = http_req("/cgi-bin/nas200.cgi?tab=export_cfg")
        _, _, rbody = upload_multipart(f"/cgi-bin/restore.cgi?csrf={csrf}", "config", "nas200-config.tar.gz", real_cfg)
        check("restore.cgi accepts genuine exported config with CSRF", "Configuration restored and saved to flash" in rbody, rbody)

    finally:
        qemu.terminate()
        try:
            qemu.wait(timeout=5)
        except Exception:
            qemu.kill()

    print(f"\nSUMMARY: {passed} passed, {len(fails)} failures")
    if fails:
        for n, d in fails:
            print("  FAIL:", n, "->", d)
        sys.exit(1)


if __name__ == "__main__":
    main()
