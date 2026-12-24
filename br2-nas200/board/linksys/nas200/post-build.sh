#!/bin/sh
set -e

TARGET_DIR="$1"

# Ensure all NAS200 scripts, DHCP hooks, and CGIs are executable
chmod 0755 \
	"${TARGET_DIR}/etc/init.d/rcS" \
	"${TARGET_DIR}/etc/init.d/rcK" \
	"${TARGET_DIR}/etc/init.d/S"* \
	"${TARGET_DIR}/usr/sbin/nas200-"* \
	"${TARGET_DIR}/usr/share/udhcpc/default.script.d/"* \
	"${TARGET_DIR}/www/cgi-bin/"* 2>/dev/null || true

# Record firmware build UTC epoch as a clock sanity floor if RTC battery is dead & offline
date -u +%s > "${TARGET_DIR}/etc/nas200/build-epoch"

# Replace default plaintext Web UI admin password in /etc/httpd.conf with MD5 crypt hash
if [ -x "${HOST_DIR}/bin/mkpasswd" ] && [ -f "${TARGET_DIR}/etc/httpd.conf" ]; then
	ADMIN_HASH="$("${HOST_DIR}/bin/mkpasswd" -m md5 "admin")"
	sed -i "s|^/:admin:admin$|/:admin:${ADMIN_HASH}|" "${TARGET_DIR}/etc/httpd.conf"
fi
chmod 0600 "${TARGET_DIR}/etc/httpd.conf" 2>/dev/null || true

# Remove Buildroot's default init scripts that duplicate or conflict with NAS200 init scripts
rm -f \
	"${TARGET_DIR}/etc/init.d/S01syslogd" \
	"${TARGET_DIR}/etc/init.d/S02klogd" \
	"${TARGET_DIR}/etc/init.d/S10mdev" \
	"${TARGET_DIR}/etc/init.d/S20urandom" \
	"${TARGET_DIR}/etc/init.d/S30rpcbind" \
	"${TARGET_DIR}/etc/init.d/S49ntp" \
	"${TARGET_DIR}/etc/init.d/S50crond" \
	"${TARGET_DIR}/etc/init.d/S50dropbear.orig" \
	"${TARGET_DIR}/etc/init.d/S50rsyncd" \
	"${TARGET_DIR}/etc/init.d/S60nfs" \
	2>/dev/null || true

# Ensure /etc/dropbear is a real directory
rm -rf "${TARGET_DIR}/etc/dropbear"
mkdir -p "${TARGET_DIR}/etc/dropbear"

# Strip unnecessary docs/manpages/locale bloat and unused client/secondary tools to maximize mtd1 headroom
rm -rf \
	"${TARGET_DIR}/usr/share/man" \
	"${TARGET_DIR}/usr/share/doc" \
	"${TARGET_DIR}/usr/share/info" \
	"${TARGET_DIR}/usr/share/locale" \
	"${TARGET_DIR}/usr/share/smartmontools/drivedb.h" \
	"${TARGET_DIR}/usr/lib/pkgconfig" \
	"${TARGET_DIR}/usr/bin/sqlite3" \
	"${TARGET_DIR}/usr/lib/libsqlite3.so"* \
	"${TARGET_DIR}/usr/lib/libevent"*.so* \
	"${TARGET_DIR}/lib/libmount.so"* \
	"${TARGET_DIR}/sbin/mount.nfs"* \
	"${TARGET_DIR}/usr/libexec/nfsrahead" \
	"${TARGET_DIR}/usr/sbin/fsidd" \
	"${TARGET_DIR}/usr/sbin/mountstats" \
	"${TARGET_DIR}/usr/sbin/nfsconf" \
	"${TARGET_DIR}/usr/sbin/nfsdclnts" \
	"${TARGET_DIR}/usr/sbin/nfsstat" \
	"${TARGET_DIR}/usr/sbin/sm-notify" \
	"${TARGET_DIR}/sbin/mdmon" \
	"${TARGET_DIR}/usr/sbin/smartd" \
	"${TARGET_DIR}/usr/sbin/update-smart-drivedb" \
	2>/dev/null || true

# Snapshot clean /etc into /etc.default for tmpfs overlay at boot on read-only SquashFS
rm -rf "${TARGET_DIR}/etc.default"
cp -a "${TARGET_DIR}/etc" "${TARGET_DIR}/etc.default"
