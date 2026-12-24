#!/bin/sh
# Linksys NAS200 Updated Firmware - Private LAN Web Management UI (BusyBox httpd CGI)

export PATH=/bin:/sbin:/usr/bin:/usr/sbin

load_confs() {
	. /etc/nas200/defaults.conf
	[ -f /etc/nas200/system.conf ] && . /etc/nas200/system.conf
	[ -f /etc/nas200/network.conf ] && . /etc/nas200/network.conf
	[ -f /etc/nas200/ssh.conf ] && . /etc/nas200/ssh.conf
	[ -f /etc/nas200/nfs.conf ] && . /etc/nas200/nfs.conf
	[ -f /etc/nas200/rsyncd.conf ] && . /etc/nas200/rsyncd.conf
	[ -f /etc/nas200/hardware.conf ] && . /etc/nas200/hardware.conf
	[ -f /etc/nas200/health.conf ] && . /etc/nas200/health.conf
	[ -f /etc/nas200/backup.conf ] && . /etc/nas200/backup.conf
}

load_confs

urldecode() {
	(httpd -d "$1" 2>/dev/null || printf '%s' "$1") | tr -d '\000-\010\013-\037\177'
}

urldecode_line() {
	(httpd -d "$1" 2>/dev/null || printf '%s' "$1") | tr -d '\000-\037\177'
}

html_escape() {
	sed -e 's/&/\&amp;/g' -e 's/</\&lt;/g' -e 's/>/\&gt;/g' -e 's/"/\&quot;/g' -e "s/'/\&#39;/g"
}

esc() {
	printf '%s' "$1" | html_escape
}

get_param() {
	KEY="$1"
	SRC="$2"
	printf '%s' "$SRC" | tr '&' '\n' | awk -F= -v k="$KEY" '$1==k {sub(/^[^=]*=/,""); print; exit}'
}

CSRF_FILE="/var/run/nas200-csrf.token"
if [ ! -s "$CSRF_FILE" ]; then
	umask 077
	dd if=/dev/urandom bs=16 count=1 2>/dev/null | hexdump -v -e '16/1 "%02x"' > "$CSRF_FILE"
	chmod 600 "$CSRF_FILE" 2>/dev/null || true
fi
CSRF_TOKEN="$(cat "$CSRF_FILE" 2>/dev/null)"

check_same_origin() {
	SRC="${HTTP_ORIGIN:-$HTTP_REFERER}"
	[ -z "$SRC" ] || [ -z "$HTTP_HOST" ] && return 0
	HOST_PART="$(printf '%s' "$SRC" | sed -n 's|^https\?://\([^/]*\).*|\1|p')"
	[ "$HOST_PART" = "$HTTP_HOST" ]
}

valid_uint() {
	V="$1" LO="$2" HI="$3" awk 'BEGIN {
		v = ENVIRON["V"]; lo = ENVIRON["LO"] + 0; hi = ENVIRON["HI"] + 0
		if (v !~ /^[0-9]+$/ || length(v) > 10) exit 1
		n = v + 0
		exit !(n >= lo && n <= hi)
	}'
}

valid_ipv4() {
	V="$1" awk 'BEGIN {
		ip = ENVIRON["V"]
		if (ip !~ /^[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+$/) exit 1
		if (split(ip, o, ".") != 4) exit 1
		for (i = 1; i <= 4; i++) {
			if (length(o[i]) > 3 || (length(o[i]) > 1 && substr(o[i], 1, 1) == "0")) exit 1
			v = o[i] + 0
			if (v < 0 || v > 255) exit 1
		}
		exit 0
	}'
}

valid_netmask() {
	V="$1" awk 'BEGIN {
		ip = ENVIRON["V"]
		if (ip !~ /^[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+$/) exit 1
		if (split(ip, o, ".") != 4) exit 1
		seen_partial = 0
		for (i = 1; i <= 4; i++) {
			if (length(o[i]) > 3 || (length(o[i]) > 1 && substr(o[i], 1, 1) == "0")) exit 1
			v = o[i] + 0
			if (!(v==0 || v==128 || v==192 || v==224 || v==240 || v==248 || v==252 || v==254 || v==255)) exit 1
			if (seen_partial && v != 0) exit 1
			if (v < 255) seen_partial = 1
		}
		if ((o[1] + 0) < 128 || (o[4] + 0) == 255) exit 1
		exit 0
	}'
}

valid_cidr_or_ip() {
	case "$1" in
		*/*)
			_ip="${1%/*}"
			_pfx="${1#*/}"
			[ "$_ip/$_pfx" = "$1" ] || return 1
			valid_ipv4 "$_ip" && valid_uint "$_pfx" 1 32
			;;
		*)
			valid_ipv4 "$1"
			;;
	esac
}

valid_hostname() {
	V="$1" awk 'BEGIN {
		h = ENVIRON["V"]
		exit !(length(h) >= 1 && length(h) <= 63 && h ~ /^[a-zA-Z0-9]([a-zA-Z0-9-]*[a-zA-Z0-9])?$/)
	}'
}

valid_tz() {
	V="$1" awk 'BEGIN {
		t = ENVIRON["V"]
		exit !(length(t) >= 1 && length(t) <= 64 && t ~ /^[a-zA-Z0-9:+\/_.,-]+$/ && substr(t, 1, 1) != "-")
	}'
}

valid_ntp_servers() {
	V="$1" awk 'BEGIN {
		s = ENVIRON["V"]
		if (length(s) < 1 || length(s) > 256) exit 1
		n = split(s, a, /[[:space:]]+/)
		if (n < 1 || n > 6) exit 1
		for (i = 1; i <= n; i++) {
			if (a[i] == "") continue
			if (length(a[i]) > 128) exit 1
			if (a[i] !~ /^[a-zA-Z0-9]([a-zA-Z0-9.-]*[a-zA-Z0-9])?$/ || index(a[i], "..") > 0) exit 1
		}
		exit 0
	}'
}

valid_email() {
	V="$1" awk 'BEGIN {
		e = ENVIRON["V"]
		if (length(e) < 3 || length(e) > 254) exit 1
		if (substr(e, 1, 1) == "-" || index(e, "..") > 0) exit 1
		exit !(e ~ /^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9]([a-zA-Z0-9.-]*[a-zA-Z0-9])?$/)
	}'
}

valid_hostport() {
	V="$1" awk 'BEGIN {
		hp = ENVIRON["V"]
		if (length(hp) < 1 || length(hp) > 134 || index(hp, "..") > 0) exit 1
		n = split(hp, a, ":")
		if (n < 1 || n > 2) exit 1
		if (a[1] !~ /^[a-zA-Z0-9]([a-zA-Z0-9.-]*[a-zA-Z0-9])?$/) exit 1
		if (n == 2) {
			if (a[2] !~ /^[0-9]+$/ || length(a[2]) > 5) exit 1
			p = a[2] + 0
			if (p < 1 || p > 65535) exit 1
		}
		exit 0
	}'
}

valid_nas_path() {
	V="$1" awk 'BEGIN {
		p = ENVIRON["V"]
		if (length(p) < 8 || length(p) > 256) exit 1
		if (p !~ /^\/mnt\/nas(\/[a-zA-Z0-9._-]+)*$/) exit 1
		if (index(p, "..") > 0) exit 1
		exit 0
	}'
}

valid_username() {
	V="$1" awk 'BEGIN { exit !(ENVIRON["V"] ~ /^[a-z][a-z0-9_-]{0,31}$/) }'
}

valid_password() {
	V="$1" awk 'BEGIN {
		p = ENVIRON["V"]
		l = length(p)
		exit !(l >= 4 && l <= 128 && p ~ /^[ -~]+$/)
	}'
}

user_exists_allowed() {
	awk -F: -v u="$1" '$1==u && ($1=="root" || ($3 >= 1000 && $3 < 65000)) {found=1} END {exit !found}' /etc/passwd
}

valid_block_dev() {
	V="$1" awk 'BEGIN { exit !(ENVIRON["V"] ~ /^\/dev\/(sd[a-z]([1-9][0-9]?)?|md[0-9])$/) }'
}

valid_whole_disk() {
	V="$1" awk 'BEGIN { exit !(ENVIRON["V"] ~ /^\/dev\/sd[a-z]$/) }'
}

TAB="$(get_param tab "$QUERY_STRING" | tr -cd 'a-z_')"
case "$TAB" in
	status|storage|nfs|backup|users|network|system|logs|upgrade|export_cfg|diag_bundle) ;;
	*) TAB="status" ;;
esac

MSG=""
if [ "$REQUEST_METHOD" = "POST" ]; then
	if ! valid_uint "$CONTENT_LENGTH" 1 65536; then
		MSG="Invalid or oversized request body (max 64 KiB)."
		ACTION=""
	else
		POST_DATA="$(dd bs=1 count="$CONTENT_LENGTH" 2>/dev/null)"
		POST_CSRF="$(urldecode_line "$(get_param csrf "$POST_DATA")" | tr -cd 'a-f0-9')"
		ACTION="$(urldecode_line "$(get_param action "$POST_DATA")" | tr -cd 'a-z0-9_')"

		if ! check_same_origin || [ "${#CSRF_TOKEN}" -ne 32 ] || [ "$POST_CSRF" != "$CSRF_TOKEN" ]; then
			MSG="Security check failed (invalid CSRF token or cross-origin request). Reload the page and try again."
			ACTION=""
		fi
	fi

	case "$ACTION" in
	save_system)
		NEW_HOST="$(urldecode_line "$(get_param hostname "$POST_DATA")")"
		NEW_TZ="$(urldecode_line "$(get_param tz "$POST_DATA")")"
		NEW_NTP_EN="$(urldecode_line "$(get_param ntp_enable "$POST_DATA")" | tr -cd '01')"
		NEW_NTP_SRV="$(urldecode_line "$(get_param ntp_server "$POST_DATA")" | awk '{$1=$1; print}')"
		NEW_WEB_PORT="$(urldecode_line "$(get_param web_port "$POST_DATA")")"
		[ -z "$NEW_NTP_EN" ] && NEW_NTP_EN="0"
		if ! valid_hostname "$NEW_HOST"; then
			MSG="Invalid hostname (use 1-63 letters, digits, or hyphens; cannot start/end with '-')."
		elif ! valid_tz "$NEW_TZ"; then
			MSG="Invalid POSIX timezone string (max 64 chars, e.g. UTC0, EST5EDT)."
		elif ! valid_ntp_servers "$NEW_NTP_SRV"; then
			MSG="Invalid NTP server list (up to 6 valid hostnames or IPv4 addresses, space-separated)."
		elif ! valid_uint "$NEW_WEB_PORT" 1 65535; then
			MSG="Invalid Web UI port (must be between 1 and 65535)."
		else
			cat > /etc/nas200/system.conf <<EOF
HOSTNAME="${NEW_HOST}"
TZ="${NEW_TZ}"
NTP_ENABLE=${NEW_NTP_EN}
NTP_SERVER="${NEW_NTP_SRV}"
WEB_PORT=${NEW_WEB_PORT}
EOF
			hostname "$NEW_HOST"
			printf '%s\n' "$NEW_HOST" > /etc/hostname
			printf '%s\n' "$NEW_TZ" > /etc/TZ
			/etc/init.d/S42ntp restart >/dev/null 2>&1 || true
			/etc/init.d/S55nas200-daemons restart >/dev/null 2>&1 || true
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			MSG="System & NTP settings saved to flash."
		fi
		;;

	sync_ntp)
		MSG="$(/usr/sbin/nas200-ntp sync 2>&1)"
		;;

	set_time)
		NEW_DT="$(urldecode_line "$(get_param manual_time "$POST_DATA")")"
		if V="$NEW_DT" awk 'BEGIN {
			s = ENVIRON["V"]
			if (s !~ /^[0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2}$/) exit 1
			y = substr(s,1,4)+0; mo = substr(s,6,2)+0; d = substr(s,9,2)+0
			h = substr(s,12,2)+0; mi = substr(s,15,2)+0; sc = substr(s,18,2)+0
			exit !(y >= 2020 && y <= 2099 && mo >= 1 && mo <= 12 && d >= 1 && d <= 31 && h <= 23 && mi <= 59 && sc <= 59)
		}'; then
			if date -u -s "$NEW_DT" >/dev/null 2>&1; then
				[ -c /dev/rtc0 ] && hwclock -w -u 2>/dev/null || true
				printf 'MANUAL|Set manually to %s UTC\n' "$NEW_DT" > /var/run/nas200-ntp.status
				MSG="System clock and hardware RTC updated to $NEW_DT UTC."
			else
				MSG="Failed to set date/time (check format YYYY-MM-DD HH:MM:SS)."
			fi
		else
			MSG="Invalid date/time format (expected valid YYYY-MM-DD HH:MM:SS UTC, year 2020-2099)."
		fi
		;;

	save_admin_pass)
		P1="$(urldecode_line "$(get_param admin_pass "$POST_DATA")")"
		if ! valid_password "$P1"; then
			MSG="Invalid admin password (must be 4-128 printable ASCII characters, no newlines)."
		else
			case "$P1" in
				-*)
					MSG="Admin password cannot start with '-'."
					;;
				*)
					HASH="$(httpd -m "$P1" 2>/dev/null | tr -d '\r\n')"
					if V="$HASH" awk 'BEGIN { exit !(ENVIRON["V"] ~ /^\$[0-9a-zA-Z$.\/]+$/) }'; then
						umask 077
						cat > /etc/httpd.conf <<EOF
# BusyBox httpd configuration (Private LAN Only)
A:127.0.0.1
A:10.0.0.0/8
A:172.16.0.0/12
A:192.168.0.0/16
D:*
/:admin:${HASH}
EOF
						chmod 600 /etc/httpd.conf
						touch /etc/nas200/.admin_pw_set
						/usr/sbin/nas200-config save >/dev/null 2>&1 || true
						MSG="Web admin password updated and saved."
					else
						MSG="Failed to hash admin password."
					fi
					;;
			esac
		fi
		;;

	save_user_pass|save_root_pass)
		PU="$(urldecode_line "$(get_param pw_user "$POST_DATA")")"
		[ -z "$PU" ] && PU="root"
		RP1="$(urldecode_line "$(get_param root_pass "$POST_DATA")")"
		if ! valid_username "$PU" || ! user_exists_allowed "$PU"; then
			MSG="Invalid or unknown account."
		elif ! valid_password "$RP1"; then
			MSG="Invalid password (must be 4-128 printable ASCII characters, no newlines)."
		else
			MSG="$(/usr/sbin/nas200-users passwd "$PU" "$RP1" 2>&1)"
			if [ "$PU" = "root" ]; then
				touch /etc/nas200/.root_pw_set
				/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			fi
		fi
		;;

	save_network)
		NM="$(urldecode_line "$(get_param net_mode "$POST_DATA")")"
		[ "$NM" = "static" ] || NM="dhcp"
		NIP="$(urldecode_line "$(get_param net_ip "$POST_DATA")")"
		NMSK="$(urldecode_line "$(get_param net_mask "$POST_DATA")")"
		NGW="$(urldecode_line "$(get_param net_gw "$POST_DATA")")"
		NDNS="$(urldecode_line "$(get_param net_dns "$POST_DATA")" | awk '{$1=$1; print}')"
		MDNS="$(urldecode_line "$(get_param mdns_enable "$POST_DATA")" | tr -cd '01')"
		[ -z "$MDNS" ] && MDNS="1"
		NET_ERR=""
		if [ "$NM" = "static" ]; then
			valid_ipv4 "$NIP" || NET_ERR="Invalid static IPv4 address."
			[ -z "$NET_ERR" ] && { valid_netmask "$NMSK" || NET_ERR="Invalid subnet mask (e.g. 255.255.255.0)."; }
		else
			[ -z "$NIP" ] && NIP="${NET_IP:-192.168.1.77}"
			[ -z "$NMSK" ] && NMSK="${NET_MASK:-255.255.255.0}"
			valid_ipv4 "$NIP" || NET_ERR="Invalid fallback IPv4 address."
			[ -z "$NET_ERR" ] && { valid_netmask "$NMSK" || NET_ERR="Invalid fallback subnet mask."; }
		fi
		if [ -z "$NET_ERR" ] && [ -n "$NGW" ]; then
			valid_ipv4 "$NGW" || NET_ERR="Invalid default gateway IPv4 address."
		fi
		if [ -z "$NET_ERR" ] && [ -n "$NDNS" ]; then
			DNS_CNT=0
			for _d in $NDNS; do
				DNS_CNT=$((DNS_CNT + 1))
				if [ "$DNS_CNT" -gt 3 ] || ! valid_ipv4 "$_d"; then
					NET_ERR="Invalid DNS server list (up to 3 space-separated IPv4 addresses)."
					break
				fi
			done
		fi
		if [ -n "$NET_ERR" ]; then
			MSG="$NET_ERR"
		else
			cat > /etc/nas200/network.conf <<EOF
NET_MODE="${NM}"
NET_IP="${NIP}"
NET_MASK="${NMSK}"
NET_GW="${NGW}"
NET_DNS="${NDNS:-1.1.1.1}"
MDNS_ENABLE=${MDNS}
EOF
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			(/etc/init.d/S40network restart >/dev/null 2>&1 &)
			(/etc/init.d/S55nas200-daemons restart >/dev/null 2>&1 &)
			MSG="Network & mDNS settings saved and re-applying."
		fi
		;;

	save_nfs_service)
		NE="$(urldecode_line "$(get_param nfs_enable "$POST_DATA")" | tr -cd '01')"
		NT="$(urldecode_line "$(get_param nfs_threads "$POST_DATA")")"
		[ -z "$NE" ] && NE="0"
		if ! valid_uint "$NT" 1 4; then
			MSG="Invalid NFSD thread count (must be 1 to 4)."
		else
			cat > /etc/nas200/nfs.conf <<EOF
NFS_ENABLE=${NE}
NFS_THREADS=${NT}
EOF
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			/etc/init.d/S51nfsd restart >/dev/null 2>&1 || true
			MSG="NFSv3 service updated."
		fi
		;;

	add_nfs_export)
		EPATH="$(urldecode_line "$(get_param exp_path "$POST_DATA")")"
		ESUB="$(urldecode_line "$(get_param exp_subnet "$POST_DATA")")"
		ERW="$(urldecode_line "$(get_param exp_rw "$POST_DATA")")"
		ESQ="$(urldecode_line "$(get_param exp_squash "$POST_DATA")")"
		ESYNC="$(urldecode_line "$(get_param exp_sync "$POST_DATA")")"
		[ "$ERW" = "ro" ] || ERW="rw"
		[ "$ESYNC" = "async" ] || ESYNC="sync"
		case "$ESQ" in
			no_root_squash|root_squash|all_squash) ;;
			*) ESQ="no_root_squash" ;;
		esac
		if ! valid_nas_path "$EPATH"; then
			MSG="Export path must be under /mnt/nas with safe characters and no '..' traversal."
		elif ! valid_cidr_or_ip "$ESUB"; then
			MSG="Invalid allowed subnet/client IP (expected IPv4 or IPv4/CIDR, e.g. 192.168.0.0/16)."
		else
			mkdir -p "$EPATH" 2>/dev/null || true
			# Remove any duplicate entry using exact fixed-prefix match (no regex injection)
			if [ -f /etc/exports ]; then
				P="${EPATH} ${ESUB}(" awk 'BEGIN{p=ENVIRON["P"]} index($0, p) != 1 {print}' /etc/exports > /tmp/.exports.new
			else
				: > /tmp/.exports.new
			fi
			printf '%s %s(%s,%s,no_subtree_check,%s)\n' "$EPATH" "$ESUB" "$ERW" "$ESYNC" "$ESQ" >> /tmp/.exports.new
			mv /tmp/.exports.new /etc/exports
			/etc/init.d/S51nfsd reload >/dev/null 2>&1 || true
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			MSG="Added NFSv3 export: $EPATH -> $ESUB ($ERW, $ESYNC, $ESQ)."
		fi
		;;

	del_nfs_export)
		LINE_NO="$(urldecode_line "$(get_param line_no "$POST_DATA")")"
		if valid_uint "$LINE_NO" 1 9999; then
			awk -v n="$LINE_NO" 'NR != n {print}' /etc/exports > /tmp/.exports.new && mv /tmp/.exports.new /etc/exports
			/etc/init.d/S51nfsd reload >/dev/null 2>&1 || true
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			MSG="Removed NFSv3 export."
		else
			MSG="Invalid export line number."
		fi
		;;

	save_rsyncd)
		RE="$(urldecode_line "$(get_param rsyncd_enable "$POST_DATA")" | tr -cd '01')"
		RP="$(urldecode_line "$(get_param rsyncd_port "$POST_DATA")")"
		RALLOW="$(urldecode_line "$(get_param rsyncd_allow "$POST_DATA")" | awk '{$1=$1; print}')"
		RCONF="$(urldecode "$(get_param rsyncd_conf "$POST_DATA")")"
		[ -z "$RE" ] && RE="0"
		RS_ERR=""
		valid_uint "$RP" 1 65535 || RS_ERR="Invalid rsyncd port (must be 1 to 65535)."
		if [ -z "$RS_ERR" ] && [ -n "$RALLOW" ]; then
			if [ "${#RALLOW}" -gt 256 ]; then
				RS_ERR="Allowed subnets list too long (max 256 chars)."
			else
				for _c in $RALLOW; do
					if ! valid_cidr_or_ip "$_c"; then
						RS_ERR="Invalid allowed subnet '$_c' (use space-separated IPv4 or IPv4/CIDR)."
						break
					fi
				done
			fi
		fi
		if [ -z "$RS_ERR" ] && [ "${#RCONF}" -gt 8192 ]; then
			RS_ERR="rsyncd.conf too large (max 8 KiB)."
		fi
		if [ -z "$RS_ERR" ] && [ -n "$RCONF" ]; then
			if printf '%s\n' "$RCONF" | grep -qiE '^[[:space:]]*((pre-xfer|post-xfer|early)[[:space:]]+exec[[:space:]]*=|&(include|merge)([[:space:]]|$)|secrets[[:space:]]+file[[:space:]]*=|use[[:space:]]+chroot[[:space:]]*=[[:space:]]*(no|false|0)([[:space:]]|$))'; then
				RS_ERR="Rejected rsyncd.conf: exec hooks, includes, secrets file, and 'use chroot = no' are disabled."
			elif printf '%s\n' "$RCONF" | awk '
				BEGIN { bad = 0 }
				{
					lc = tolower($0)
					if (lc ~ /^[[:space:]]*path[[:space:]]*=/) {
						val = $0
						sub(/^[[:space:]]*[Pp][Aa][Tt][Hh][[:space:]]*=[[:space:]]*/, "", val)
						sub(/[[:space:]]+$/, "", val)
						if (val !~ /^\/mnt\/nas(\/[a-zA-Z0-9._-]+)*$/ || index(val, "..") > 0) bad = 1
					}
					if (lc ~ /^[[:space:]]*(pid|log|lock)[[:space:]]+file[[:space:]]*=/) {
						val = $0
						sub(/^[[:space:]]*[A-Za-z]+[[:space:]]+[Ff][Ii][Ll][Ee][[:space:]]*=[[:space:]]*/, "", val)
						sub(/[[:space:]]+$/, "", val)
						if (val !~ /^\/var\/(run|log)\/[a-zA-Z0-9._-]+$/ || index(val, "..") > 0) bad = 1
					}
				}
				END { exit !bad }
			'; then
				RS_ERR="Rejected rsyncd.conf: module 'path' must stay under /mnt/nas and pid/log/lock files under /var/run or /var/log."
			fi
		fi
		if [ -n "$RS_ERR" ]; then
			MSG="$RS_ERR"
		else
			[ -z "$RALLOW" ] && RALLOW="192.168.0.0/16 10.0.0.0/8 172.16.0.0/12"
			cat > /etc/nas200/rsyncd.conf <<EOF
RSYNCD_ENABLE=${RE}
RSYNCD_PORT=${RP}
RSYNCD_ALLOW="${RALLOW}"
EOF
			[ -n "$RCONF" ] && printf '%s\n' "$RCONF" > /etc/rsyncd.conf
			if [ -f /etc/rsyncd.conf ]; then
				ALLOW="$RALLOW" awk '
					BEGIN { a = ENVIRON["ALLOW"]; done = 0 }
					/^[[:space:]]*hosts[[:space:]]+allow[[:space:]]*=/ {
						if (!done) { print "hosts allow = " a; done = 1 }
						next
					}
					{ print }
					END { if (!done) print "hosts allow = " a }
				' /etc/rsyncd.conf > /tmp/.rsyncd.conf.new && mv /tmp/.rsyncd.conf.new /etc/rsyncd.conf
			fi
			/etc/init.d/S52rsyncd restart >/dev/null 2>&1 || true
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			MSG="Rsync daemon configuration saved."
		fi
		;;

	save_ssh)
		SE="$(urldecode_line "$(get_param ssh_enable "$POST_DATA")" | tr -cd '01')"
		SP="$(urldecode_line "$(get_param ssh_port "$POST_DATA")")"
		SR="$(urldecode_line "$(get_param ssh_root "$POST_DATA")" | tr -cd '01')"
		SPW="$(urldecode_line "$(get_param ssh_pw "$POST_DATA")" | tr -cd '01')"
		if ! valid_uint "$SP" 1 65535; then
			MSG="Invalid SSH port (must be between 1 and 65535)."
		else
			cat > /etc/nas200/ssh.conf <<EOF
SSH_ENABLE=${SE:-0}
SSH_PORT=${SP}
SSH_ROOT_LOGIN=${SR:-0}
SSH_PASSWORD_AUTH=${SPW:-0}
EOF
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			/etc/init.d/S50dropbear restart >/dev/null 2>&1 || true
			MSG="SSH/SCP/SFTP configuration updated."
		fi
		;;

	add_user)
		U="$(urldecode_line "$(get_param username "$POST_DATA")")"
		P="$(urldecode_line "$(get_param password "$POST_DATA")")"
		M="$(urldecode_line "$(get_param mode "$POST_DATA")")"
		H="$(urldecode_line "$(get_param homedir "$POST_DATA")")"
		[ -z "$H" ] && H="/mnt/nas"
		[ "$M" = "shell" ] || M="sftp"
		if ! valid_username "$U"; then
			MSG="Invalid username (1-32 lowercase letters, digits, _ or -; must start with a letter)."
		elif ! valid_password "$P"; then
			MSG="Invalid password (must be 4-128 printable ASCII characters, no newlines)."
		elif ! valid_nas_path "$H"; then
			MSG="Home directory must be under /mnt/nas with no '..' traversal."
		else
			MSG="$(/usr/sbin/nas200-users add "$U" "$P" "$M" "$H" 2>&1)"
		fi
		;;

	del_user)
		U="$(urldecode_line "$(get_param username "$POST_DATA")")"
		if ! valid_username "$U" || [ "$U" = "root" ]; then
			MSG="Invalid username."
		else
			MSG="$(/usr/sbin/nas200-users del "$U" 2>&1)"
		fi
		;;

	add_ssh_key)
		U="$(urldecode_line "$(get_param key_user "$POST_DATA")")"
		K="$(urldecode_line "$(get_param pubkey "$POST_DATA")")"
		if ! valid_username "$U" || ! user_exists_allowed "$U"; then
			MSG="Invalid or unknown user."
		elif [ "${#K}" -gt 4096 ] || [ -z "$K" ]; then
			MSG="Invalid SSH public key length."
		else
			MSG="$(/usr/sbin/nas200-users addkey "$U" "$K" 2>&1)"
		fi
		;;

	del_ssh_key)
		U="$(urldecode_line "$(get_param key_user "$POST_DATA")")"
		KL="$(urldecode_line "$(get_param key_line "$POST_DATA")")"
		if ! valid_username "$U" || ! user_exists_allowed "$U"; then
			MSG="Invalid or unknown user."
		elif ! valid_uint "$KL" 1 9999; then
			MSG="Invalid SSH key line number."
		else
			MSG="$(/usr/sbin/nas200-users delkey "$U" "$KL" 2>&1)"
		fi
		;;

	save_hardware)
		SF="$(urldecode_line "$(get_param smart_fan "$POST_DATA")" | tr -cd '01')"
		FOM="$(urldecode_line "$(get_param fan_off_min "$POST_DATA")")"
		HSM="$(urldecode_line "$(get_param hdd_spindown "$POST_DATA")")"
		DFP="$(urldecode_line "$(get_param disk_full_pct "$POST_DATA")")"
		ZR="$(urldecode_line "$(get_param zram_enable "$POST_DATA")" | tr -cd '01')"
		WD="$(urldecode_line "$(get_param watchdog_enable "$POST_DATA")" | tr -cd '01')"
		if ! valid_uint "$FOM" 0 1440; then
			MSG="Invalid fan idle delay (must be 0 to 1440 minutes)."
		elif ! valid_uint "$HSM" 0 1440; then
			MSG="Invalid HDD spindown delay (must be 0 to 1440 minutes)."
		elif ! valid_uint "$DFP" 50 99; then
			MSG="Invalid disk full alert threshold (must be 50 to 99%)."
		else
			cat > /etc/nas200/hardware.conf <<EOF
SMART_FAN=${SF:-1}
FAN_OFF_MINUTES=${FOM}
HDD_SPINDOWN_MINUTES=${HSM}
DISK_FULL_PERCENT=${DFP}
ZRAM_ENABLE=${ZR:-1}
WATCHDOG_ENABLE=${WD:-1}
EOF
			/usr/sbin/nas200-storage spindown >/dev/null 2>&1 || true
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			MSG="Hardware, fan, ZRAM & watchdog settings saved."
		fi
		;;

	save_health)
		HCE="$(urldecode_line "$(get_param health_enable "$POST_DATA")" | tr -cd '01')"
		ASMT="$(urldecode_line "$(get_param alert_smtp "$POST_DATA")")"
		AFRM="$(urldecode_line "$(get_param alert_from "$POST_DATA")")"
		AEML="$(urldecode_line "$(get_param alert_email "$POST_DATA")")"
		[ -z "$AFRM" ] && AFRM="nas200@local"
		if [ -n "$ASMT" ] && ! valid_hostport "$ASMT"; then
			MSG="Invalid LAN SMTP relay (expected host or host:port, e.g. 192.168.1.2:25)."
		elif ! valid_email "$AFRM"; then
			MSG="Invalid From email address."
		elif [ -n "$AEML" ] && ! valid_email "$AEML"; then
			MSG="Invalid Alert Recipient email address."
		else
			cat > /etc/nas200/health.conf <<EOF
HEALTH_CHECK_ENABLE=${HCE:-1}
ALERT_SMTP="${ASMT}"
ALERT_FROM="${AFRM}"
ALERT_EMAIL="${AEML}"
EOF
			/etc/init.d/S55nas200-daemons restart >/dev/null 2>&1 || true
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			MSG="Health monitoring & alert settings saved."
		fi
		;;

	run_health)
		/usr/sbin/nas200-health >/dev/null 2>&1 || true
		MSG="Health check completed."
		;;

	test_alert_email)
		MSG="$(/usr/sbin/nas200-health test-email 2>&1)"
		;;

	hw_test)
		CMD="$(urldecode_line "$(get_param hw_cmd "$POST_DATA")")"
		case "$CMD" in
			beep|fan_on|fan_off)
				/usr/bin/nas200-ctl "$CMD" >/dev/null 2>&1 || true
				MSG="Executed hardware command: $CMD"
				;;
			*)
				MSG="Invalid hardware test command."
				;;
		esac
		;;

	save_backup)
		BS="$(urldecode_line "$(get_param backup_src "$POST_DATA")")"
		BD="$(urldecode_line "$(get_param backup_dst "$POST_DATA")")"
		BDEL="$(urldecode_line "$(get_param backup_delete "$POST_DATA")" | tr -cd '01')"
		BCRON="$(urldecode_line "$(get_param backup_cron "$POST_DATA")" | awk '{$1=$1; print}')"
		if [ -n "$BS" ] && ! valid_nas_path "$BS"; then
			MSG="Backup source must be a valid path under /mnt/nas with no '..' traversal."
		elif [ -n "$BD" ] && ! valid_nas_path "$BD"; then
			MSG="Backup destination must be a valid path under /mnt/nas with no '..' traversal."
		elif [ -n "$BS" ] && [ "$BS" = "$BD" ]; then
			MSG="Backup source and destination cannot be identical."
		elif [ -n "$BCRON" ] && ! V="$BCRON" awk 'BEGIN {
			c = ENVIRON["V"]
			exit !(length(c) <= 64 && c ~ /^[0-9*,\/-]+[[:space:]]+[0-9*,\/-]+[[:space:]]+[0-9*,\/-]+[[:space:]]+[0-9*,\/-]+[[:space:]]+[0-9*,\/-]+$/)
		}'; then
			MSG="Invalid cron schedule format (expected 5 fields, e.g. '0 3 * * *')."
		else
			cat > /etc/nas200/backup.conf <<EOF
BACKUP_SRC="${BS}"
BACKUP_DST="${BD}"
BACKUP_DELETE=${BDEL:-0}
BACKUP_CRON="${BCRON}"
EOF
			if [ -n "$BCRON" ]; then
				printf '%s /usr/sbin/nas200-backup run\n' "$BCRON" > /etc/nas200/crontab
			else
				: > /etc/nas200/crontab
			fi
			/etc/init.d/S55nas200-daemons restart >/dev/null 2>&1 || true
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			MSG="Backup job saved."
		fi
		;;

	run_backup)
		(/usr/sbin/nas200-backup run >/dev/null 2>&1 &)
		MSG="Backup started in background. View progress under Logs & SMART."
		;;

	storage_remount)
		/usr/sbin/nas200-storage restart >/dev/null 2>&1 || true
		MSG="Storage volumes rescanned and mounted."
		;;

	standby_now)
		MSG="$(/usr/sbin/nas200-storage standby-now 2>&1)"
		;;

	raid_rebuild)
		RDEV="$(urldecode_line "$(get_param dev "$POST_DATA")")"
		case "$RDEV" in
			/dev/sda|/dev/sdb)
				MSG="$(/usr/sbin/nas200-storage raid-rebuild "$RDEV" 2>&1)"
				;;
			*)
				MSG="Invalid replacement SATA drive (expected /dev/sda or /dev/sdb)."
				;;
		esac
		;;

	raid_scrub)
		MSG="$(/usr/sbin/nas200-storage raid-scrub 2>&1)"
		;;

	create_folder)
		FBASE="$(urldecode_line "$(get_param folder_base "$POST_DATA")")"
		FNAME="$(urldecode_line "$(get_param folder_name "$POST_DATA")")"
		FOWN="$(urldecode_line "$(get_param folder_owner "$POST_DATA")")"
		FMOD="$(urldecode_line "$(get_param folder_mode "$POST_DATA")")"
		case "$FBASE" in /mnt/nas/raid|/mnt/nas/volume[1-9]) ;; *) FBASE="" ;; esac
		case "$FMOD" in 0700|0755|0770|0775|0777) ;; *) FMOD="0775" ;; esac
		if ! V="$FNAME" awk 'BEGIN { f=ENVIRON["V"]; exit !(length(f)>=1 && length(f)<=64 && f ~ /^[a-zA-Z0-9][a-zA-Z0-9._-]*$/ && index(f,"..")==0) }'; then
			MSG="Invalid folder name (1-64 safe chars, must start with letter or digit, no '..')."
		elif [ -z "$FBASE" ] || ! mountpoint -q "$FBASE" 2>/dev/null; then
			MSG="Target volume is invalid or not mounted."
		else
			if ! valid_username "$FOWN" || ! user_exists_allowed "$FOWN"; then
				FOWN="root"
			fi
			FPATH="${FBASE}/${FNAME}"
			mkdir -p "$FPATH" && (chown "${FOWN}:${FOWN}" "$FPATH" 2>/dev/null || chown "${FOWN}" "$FPATH" 2>/dev/null || true)
			chmod "$FMOD" "$FPATH" 2>/dev/null || true
			MSG="Saved shared folder $FPATH (owner=$FOWN, mode=$FMOD)."
		fi
		;;

	del_folder)
		FDEL="$(urldecode_line "$(get_param folder_path "$POST_DATA")")"
		if ! valid_nas_path "$FDEL"; then
			MSG="Invalid folder path."
		else
			case "$FDEL" in
				/mnt/nas/raid/*|/mnt/nas/volume[1-9]/*)
					case "$FDEL" in
						*/.nas200.swap|*/lost+found) MSG="Refused to remove protected path." ;;
						*)
							if [ -d "$FDEL" ] && rmdir "$FDEL" 2>/dev/null; then
								MSG="Removed empty folder $FDEL."
							else
								MSG="Cannot remove $FDEL (folder must be empty)."
							fi
							;;
					esac
					;;
				*) MSG="Invalid folder path." ;;
			esac
		fi
		;;

	eject_usb)
		UPORT="$(urldecode_line "$(get_param usb_port "$POST_DATA")")"
		case "$UPORT" in
			1|2) MSG="$(/usr/sbin/nas200-storage eject-usb "$UPORT" 2>&1)" ;;
			*)   MSG="Invalid USB port." ;;
		esac
		;;

	format_single)
		FDEV="$(urldecode_line "$(get_param dev "$POST_DATA")")"
		FFS="$(urldecode_line "$(get_param fstype "$POST_DATA")")"
		if ! valid_whole_disk "$FDEV"; then
			MSG="Invalid target disk (expected whole disk such as /dev/sda)."
		else
			case "$FFS" in
				ext4|ext3|vfat)
					MSG="$(/usr/sbin/nas200-storage format-single "$FDEV" "$FFS" 2>&1)"
					;;
				*)
					MSG="Invalid filesystem type (expected ext4, ext3, or vfat)."
					;;
			esac
		fi
		;;

	create_raid)
		RLVL="$(urldecode_line "$(get_param raid_level "$POST_DATA")")"
		RFS="$(urldecode_line "$(get_param raid_fs "$POST_DATA")")"
		case "$RLVL" in
			0|1)
				case "$RFS" in
					ext4|ext3)
						MSG="$(/usr/sbin/nas200-storage create-raid "$RLVL" "$RFS" 2>&1)"
						;;
					*) MSG="Invalid RAID filesystem (expected ext4 or ext3)." ;;
				esac
				;;
			*) MSG="Invalid RAID level (expected 0 or 1)." ;;
		esac
		;;

	check_disk)
		CDEV="$(urldecode_line "$(get_param dev "$POST_DATA")")"
		if valid_block_dev "$CDEV"; then
			MSG="$(/usr/sbin/nas200-storage check "$CDEV" 2>&1)"
		else
			MSG="Invalid block device."
		fi
		;;

	swap_on)
		SSZ="$(urldecode_line "$(get_param swap_mb "$POST_DATA")")"
		[ -z "$SSZ" ] && SSZ="256"
		if valid_uint "$SSZ" 32 512; then
			MSG="$(/usr/sbin/nas200-storage swap-on "" "$SSZ" 2>&1)"
		else
			MSG="Invalid swapfile size (must be between 32 and 512 MiB)."
		fi
		;;

	swap_off)
		MSG="$(/usr/sbin/nas200-storage swap-off 2>&1)"
		;;

	smart_test)
		SDEV="$(urldecode_line "$(get_param dev "$POST_DATA")")"
		SMODE="$(urldecode_line "$(get_param mode "$POST_DATA")")"
		if ! valid_whole_disk "$SDEV"; then
			MSG="Invalid block device for SMART test."
		else
			case "$SMODE" in
				short|long) MSG="$(/usr/sbin/nas200-storage smart-test "$SDEV" "$SMODE" 2>&1)" ;;
				*)          MSG="Invalid SMART test mode (expected short or long)." ;;
			esac
		fi
		;;

	reboot)
		(sleep 1 && /sbin/reboot >/dev/null 2>&1 &)
		MSG="Rebooting Linksys NAS200..."
		;;

	poweroff)
		(sleep 1 && /sbin/poweroff >/dev/null 2>&1 &)
		MSG="Shutting down Linksys NAS200..."
		;;

	factory_reset)
		/usr/sbin/nas200-config reset >/dev/null 2>&1 || true
		(sleep 1 && /sbin/reboot >/dev/null 2>&1 &)
		MSG="Factory defaults restored. Rebooting..."
		;;
	esac

	load_confs
fi

if [ "$TAB" = "export_cfg" ]; then
	umask 077
	/usr/sbin/nas200-config export /tmp/.export_cfg.tgz
	printf "Content-Type: application/gzip\r\n"
	printf "X-Content-Type-Options: nosniff\r\n"
	printf "Cache-Control: no-store\r\n"
	printf "Content-Disposition: attachment; filename=\"nas200-config.tar.gz\"\r\n\r\n"
	cat /tmp/.export_cfg.tgz
	rm -f /tmp/.export_cfg.tgz
	exit 0
fi

if [ "$TAB" = "diag_bundle" ]; then
	printf "Content-Type: text/plain; charset=utf-8\r\n"
	printf "X-Content-Type-Options: nosniff\r\n"
	printf "Cache-Control: no-store\r\n"
	printf "Content-Disposition: attachment; filename=\"nas200-diagnostics.txt\"\r\n\r\n"
	cat <<EOF
========================================================================
Linksys NAS200 Sanitized Diagnostic Bundle
Generated : $(date -u '+%Y-%m-%d %H:%M:%S UTC')
Firmware  : ${FIRMWARE_VERSION}
Hostname  : ${HOSTNAME}
Kernel    : $(uname -a 2>/dev/null)
Uptime    : $(uptime 2>/dev/null)
Note      : Passwords, /etc/shadow, /etc/httpd.conf, and SSH keys are
            intentionally excluded from this diagnostic bundle.
========================================================================

--- TOOL VERSIONS ---
iperf3 : $(iperf3 --version 2>/dev/null | head -n 1 || echo n/a)
rsync  : $(rsync --version 2>/dev/null | head -n 1 || echo n/a)
mdadm  : $(mdadm --version 2>&1 | head -n 1 || echo n/a)
sgdisk : $(sgdisk --version 2>/dev/null | head -n 1 || echo n/a)

--- MEMORY & SWAP ---
$(free -m 2>/dev/null)
$(cat /proc/swaps 2>/dev/null)

--- FILESYSTEM USAGE ---
$(df -h 2>/dev/null)

--- MTD PARTITIONS ---
$(cat /proc/mtd 2>/dev/null || echo "No MTD partitions")

--- NETWORK INTERFACES & ROUTES ---
$(ip addr 2>/dev/null)

$(ip route 2>/dev/null)

--- DETECTED DRIVES ---
$(/usr/sbin/nas200-storage disks 2>/dev/null)

--- RAID STATUS (/proc/mdstat & mdadm --detail) ---
$(cat /proc/mdstat 2>/dev/null)
$([ -b /dev/md0 ] && mdadm --detail /dev/md0 2>&1 || echo "No /dev/md0 array active.")

--- HARDWARE LEDS / FAN ---
$(/usr/bin/nas200-ctl status 2>/dev/null)

--- HEALTH REPORT ---
$(cat /var/run/nas200-health.status 2>/dev/null)
$(cat /var/run/nas200-health.log 2>/dev/null)

--- NTP STATUS ---
$(cat /var/run/nas200-ntp.status 2>/dev/null)

--- ACTIVE NFS EXPORTS ---
$(exportfs -v 2>&1)

--- LISTENING SOCKETS & PROCESSES ---
$(netstat -tln 2>/dev/null)

$(ps w 2>/dev/null)

--- SMART (/dev/sda & /dev/sdb) ---
$(/usr/sbin/nas200-storage smart /dev/sda 2>&1 | head -n 60)
--- /dev/sdb ---
$(/usr/sbin/nas200-storage smart /dev/sdb 2>&1 | head -n 60)

--- SYSLOG (last 100 lines) ---
$(logread 2>/dev/null | tail -n 100)

--- DMESG (last 150 lines) ---
$(dmesg 2>/dev/null | tail -n 150)
EOF
	exit 0
fi

printf "Content-Type: text/html; charset=utf-8\r\n"
printf "X-Frame-Options: DENY\r\n"
printf "X-Content-Type-Options: nosniff\r\n"
printf "Referrer-Policy: no-referrer\r\n"
printf "Content-Security-Policy: default-src 'self'; style-src 'self' 'unsafe-inline'; script-src 'unsafe-inline'; img-src 'self' data:; form-action 'self'; frame-ancestors 'none'\r\n"
printf "Cache-Control: no-store\r\n\r\n"

CUR_IP="$(ip -4 addr show dev eth0 2>/dev/null | awk '/inet /{sub(/\/.*/,"",$2); print $2; exit}')"
CUR_CIDR="$(ip -4 addr show dev eth0 2>/dev/null | awk '/inet /{print $2; exit}')"
CUR_MAC="$(cat /sys/class/net/eth0/address 2>/dev/null || echo 'n/a')"
KERNEL_VER="$(uname -r)"
UPTIME_STR="$(uptime 2>/dev/null | sed 's/^ *//')"

SSH_UP=""; pidof dropbear >/dev/null 2>&1 && SSH_UP=1
NFS_UP=""; pidof rpc.mountd >/dev/null 2>&1 && NFS_UP=1
RSYNC_UP=""; [ -f /var/run/rsyncd.pid ] && kill -0 "$(cat /var/run/rsyncd.pid 2>/dev/null)" 2>/dev/null && RSYNC_UP=1
MDNS_UP=""; pidof nas200-mdnsd >/dev/null 2>&1 && MDNS_UP=1
WDT_UP=""; pidof watchdog >/dev/null 2>&1 && WDT_UP=1
MDEV_UP=""; pidof mdev >/dev/null 2>&1 && MDEV_UP=1
HEALTH_LINE="$(cat /var/run/nas200-health.status 2>/dev/null || echo 'OK|Health check pending.')"
HEALTH_SEV="${HEALTH_LINE%%|*}"
HEALTH_TXT="${HEALTH_LINE#*|}"
NTP_LINE="$(cat /var/run/nas200-ntp.status 2>/dev/null || echo 'WAITING|Sync pending.')"
NTP_SEV="${NTP_LINE%%|*}"
NTP_TXT="${NTP_LINE#*|}"

H_HOST="$(esc "${HOSTNAME:-nas200}")"
H_FW="$(esc "${FIRMWARE_VERSION}")"
H_KERN="$(esc "${KERNEL_VER}")"
H_UPT="$(esc "${UPTIME_STR}")"
H_IP="$(esc "${CUR_IP:-unassigned}")"
H_CIDR="$(esc "${CUR_CIDR:-none}")"
H_MAC="$(esc "${CUR_MAC}")"
H_HSEV="$(esc "${HEALTH_SEV}")"
H_HTXT="$(esc "${HEALTH_TXT}")"
H_NSEV="$(esc "${NTP_SEV}")"
H_NTXT="$(esc "${NTP_TXT}")"

nav_link() {
	CLS=""
	[ "$TAB" = "$1" ] && CLS=' class="active"'
	printf '<a href="/cgi-bin/nas200.cgi?tab=%s"%s>%s</a>\n' "$1" "$CLS" "$2"
}

bar_html() {
	LBL="$(esc "$1")"; SUB="$(esc "$2")"; PCT="$(printf '%s' "$3" | tr -cd '0-9')"
	[ -z "$PCT" ] && PCT=0
	[ "$PCT" -gt 100 ] 2>/dev/null && PCT=100
	BCLS=""
	[ "$PCT" -ge 80 ] 2>/dev/null && BCLS="warn"
	[ "$PCT" -ge 92 ] 2>/dev/null && BCLS="err"
	printf '<div class="bar-wrap"><div class="bar-lbl"><span>%s</span><span>%s (%s%%)</span></div><div class="bar"><i class="%s" style="width:%s%%"></i></div></div>\n' \
		"$LBL" "$SUB" "$PCT" "$BCLS" "$PCT"
}

case "$TAB" in
	status)  PAGE_TITLE="Dashboard" ;;
	storage) PAGE_TITLE="Storage, >2TB GPT &amp; RAID" ;;
	nfs)     PAGE_TITLE="NFSv3 Network Shares" ;;
	backup)  PAGE_TITLE="Rsync Server &amp; Backups" ;;
	users)   PAGE_TITLE="Users &amp; SSH / SFTP" ;;
	network) PAGE_TITLE="Private LAN Network" ;;
	system)  PAGE_TITLE="System &amp; Hardware" ;;
	logs)    PAGE_TITLE="Logs &amp; SMART Health" ;;
	upgrade) PAGE_TITLE="Firmware Upgrade" ;;
	*)       PAGE_TITLE="Dashboard" ;;
esac

cat <<EOF
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Linksys NAS200 &mdash; ${H_HOST}</title>
<link rel="stylesheet" href="/style.css">
</head>
<body>
<aside>
  <div class="brand">
    <h1>Linksys NAS200</h1>
    <div class="sub">${H_HOST} &bull; v${H_FW}</div>
  </div>
  <nav>
EOF
nav_link status  "Dashboard"
nav_link storage "Storage &amp; RAID"
nav_link nfs     "NFSv3 Shares"
nav_link backup  "Rsync &amp; Backup"
nav_link users   "Users &amp; SSH/SFTP"
nav_link network "Network"
nav_link system  "System &amp; Hardware"
nav_link logs    "Logs &amp; SMART"
nav_link upgrade "Firmware Upgrade"
cat <<EOF
  </nav>
  <div class="aside-foot">
    Linux ${H_KERN} (i486SX)<br>
    Private LAN Only
  </div>
</aside>
<main>
  <div class="topbar">
    <div class="title">${PAGE_TITLE}</div>
    <div class="pills">
      <span class="pill info">LAN: ${H_IP}</span>
      <span class="pill $([ -n "$MDNS_UP" ] && echo ok)">${H_HOST}.local</span>
      <span class="pill $([ -n "$SSH_UP" ] && echo ok)">SSH/SFTP $([ -n "$SSH_UP" ] && echo ON || echo OFF)</span>
      <span class="pill $([ -n "$NFS_UP" ] && echo ok)">NFSv3 $([ -n "$NFS_UP" ] && echo ON || echo OFF)</span>
      <span class="pill $([ -n "$RSYNC_UP" ] && echo ok)">Rsyncd $([ -n "$RSYNC_UP" ] && echo ON || echo OFF)</span>
    </div>
  </div>
  <div class="wrap">
EOF

if [ -n "$MSG" ]; then
	printf '<div class="msg">%s</div>\n' "$(esc "$MSG")"
fi
if [ ! -f /etc/nas200/.admin_pw_set ] || [ ! -f /etc/nas200/.root_pw_set ]; then
	echo '<div class="warn"><b>Security Notice (Default Passwords Active):</b> Please change the default Web UI <code>admin</code> password (<a href="/cgi-bin/nas200.cgi?tab=system">System</a>) and SSH <code>root</code> password (<a href="/cgi-bin/nas200.cgi?tab=users">Users &amp; SSH/SFTP</a>).</div>'
fi

case "$TAB" in
status)
	MEM_TOT="$(free -m 2>/dev/null | awk 'NR==2{print $2}')"
	MEM_USED="$(free -m 2>/dev/null | awk 'NR==2{print $3}')"
	MEM_AVAIL="$(free -m 2>/dev/null | awk 'NR==2{print $7}')"
	MEM_PCT="$(awk -v u="${MEM_USED:-0}" -v t="${MEM_TOT:-1}" 'BEGIN{printf "%d", (t>0 ? (u*100)/t : 0)}')"
	SWP_TOT="$(free -m 2>/dev/null | awk 'NR==3{print $2}')"
	SWP_USED="$(free -m 2>/dev/null | awk 'NR==3{print $3}')"
	SWP_PCT="$(awk -v u="${SWP_USED:-0}" -v t="${SWP_TOT:-0}" 'BEGIN{printf "%d", (t>0 ? (u*100)/t : 0)}')"
	if [ "$HEALTH_SEV" != "OK" ]; then
		printf '<div class="warn"><b>Health Alert (%s):</b> %s &nbsp;<form method="post" action="/cgi-bin/nas200.cgi?tab=status" class="inline-form"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="run_health"><button type="submit" class="secondary sm">Re-check</button></form></div>\n' \
			"$H_HSEV" "$H_HTXT"
	fi
	cat <<EOF
<div class="grid">
  <div class="card">
    <h2>System</h2>
    <div class="kv"><span>Hostname / mDNS</span><span>${H_HOST} &bull; <code>${H_HOST}.local</code></span></div>
    <div class="kv"><span>Firmware</span><span>${H_FW}</span></div>
    <div class="kv"><span>Kernel</span><span>Linux ${H_KERN}</span></div>
    <div class="kv"><span>Time &amp; NTP</span><span>$(date | html_escape) &nbsp;<span class="badge $([ "$NTP_SEV" = "SYNCED" ] && echo ok || echo off)">${H_NSEV}</span></span></div>
    <div class="kv"><span>Uptime</span><span>${H_UPT}</span></div>
    <div class="kv"><span>LAN IP / MAC</span><span>${H_CIDR} &bull; ${H_MAC}</span></div>
    <div class="kv"><span>System Health</span><span><span class="badge $([ "$HEALTH_SEV" = "OK" ] && echo ok || echo off)">${H_HSEV}</span> ${H_HTXT}</span></div>
  </div>
  <div class="card">
    <h2>Memory, Swap &amp; Mounted Storage</h2>
EOF
	bar_html "RAM Used (${MEM_AVAIL:-?} MiB available)" "${MEM_USED:-0} / ${MEM_TOT:-0} MiB" "$MEM_PCT"
	if [ "${SWP_TOT:-0}" -gt 0 ] 2>/dev/null; then
		bar_html "Swap / ZRAM" "${SWP_USED:-0} / ${SWP_TOT:-0} MiB" "$SWP_PCT"
	fi
	df -h 2>/dev/null | awk '$6 ~ /^\/mnt\/nas\// {print $6 "|" $3 "/" $2 "|" $5}' | while IFS='|' read -r mp sz pct; do
		pnum="$(printf '%s' "$pct" | tr -cd '0-9')"
		bar_html "$mp" "$sz" "${pnum:-0}"
	done
	if ! df 2>/dev/null | grep -q '/mnt/nas/'; then
		echo '<p class="muted mt-sm">No NAS data volumes mounted yet. Visit <b>Storage &amp; RAID</b> to format or mount drives.</p>'
	fi
	cat <<EOF
  </div>
</div>
<div class="card">
  <h2>Detected Drives</h2>
  <div class="tbl-scroll">
  <table>
    <tr><th>Device</th><th>Bus</th><th>Model</th><th>Capacity</th><th>Table</th><th>Filesystem</th><th>Mount</th><th>State</th><th>Temp</th></tr>
EOF
	/usr/sbin/nas200-storage disks | while IFS='|' read -r d bus mod sz gt2 pt fs mnt st tmp; do
		GTB=""
		[ "$gt2" = "yes" ] && GTB=' <span class="badge info">&gt;2TB</span>'
		printf '<tr><td><code>%s</code></td><td>%s</td><td>%s</td><td>%s%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s</td></tr>\n' \
			"$(esc "$d")" "$(esc "$bus")" "$(esc "$mod")" "$(esc "$sz")" "$GTB" "$(esc "$pt")" "$(esc "$fs")" "$(esc "$mnt")" "$(esc "$st")" "$(esc "${tmp:--}")"
	done
	cat <<EOF
  </table>
  </div>
</div>
<div class="grid">
  <div class="card">
    <h2>Active Services (Private LAN)</h2>
    <div class="kv"><span>SSH / SCP / SFTP (Dropbear + gesftpserver)</span><span>$([ -n "$SSH_UP" ] && echo "<span class=\"badge ok\">Port $(esc "${SSH_PORT:-22}")</span>" || echo '<span class="badge off">Stopped</span>')</span></div>
    <div class="kv"><span>NFSv3 Server (rpc.nfsd / mountd)</span><span>$([ -n "$NFS_UP" ] && echo '<span class="badge ok">Running</span>' || echo '<span class="badge off">Stopped</span>')</span></div>
    <div class="kv"><span>Rsync Daemon</span><span>$([ -n "$RSYNC_UP" ] && echo "<span class=\"badge ok\">Port $(esc "${RSYNCD_PORT:-873}")</span>" || echo '<span class="badge off">Stopped</span>')</span></div>
    <div class="kv"><span>mDNS Zero-Conf (${H_HOST}.local)</span><span>$([ -n "$MDNS_UP" ] && echo '<span class="badge ok">Running</span>' || echo '<span class="badge off">Stopped</span>')</span></div>
    <div class="kv"><span>USB Hot-Plug (mdev) / Watchdog</span><span>$([ -n "$MDEV_UP" ] && echo '<span class="badge ok">USB Auto</span>' || echo '<span class="badge off">USB Off</span>') $([ -n "$WDT_UP" ] && echo '<span class="badge ok">WDT Active</span>' || echo '<span class="badge off">WDT N/A</span>')</span></div>
    <div class="kv"><span>Legacy FTP / Samba / Remote WAN</span><span><span class="badge off">Removed</span></span></div>
  </div>
  <div class="card">
    <h2>RAID &amp; Hardware LEDs</h2>
    <pre>$(cat /proc/mdstat 2>/dev/null | html_escape)
$(/usr/bin/nas200-ctl status 2>/dev/null | html_escape)</pre>
  </div>
</div>
EOF
	;;

storage)
	DISK_LIST="$(/usr/sbin/nas200-storage disks)"
	cat <<EOF
<div class="card">
  <h2>Connected Drives &amp; Arrays (&gt;2 TB GPT Supported)</h2>
  <div class="note">Formatting uses 4K-aligned <b>GPT</b> (<code>sgdisk</code>) and modern <b>ext4 (64-bit, metadata_csum)</b> or <b>ext3</b> — lightweight for 32 MiB RAM and ready for 3 TB&ndash;16 TB+ drives. USB flash drives auto-mount on plug via <code>mdev</code>.</div>
  <div class="tbl-scroll">
  <table>
    <tr><th>Device</th><th>Bus</th><th>Model</th><th>Capacity</th><th>Table</th><th>Filesystem</th><th>Mount</th><th>State</th><th>Temp</th><th>SMART Test</th></tr>
EOF
	printf '%s\n' "$DISK_LIST" | while IFS='|' read -r d bus mod sz gt2 pt fs mnt st tmp; do
		[ -z "$d" ] && continue
		ed="$(esc "$d")"
		GTB=""
		[ "$gt2" = "yes" ] && GTB=' <span class="badge info">&gt;2TB</span>'
		printf '<tr><td><code>%s</code></td><td>%s</td><td>%s</td><td>%s%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s</td><td>' \
			"$ed" "$(esc "$bus")" "$(esc "$mod")" "$(esc "$sz")" "$GTB" "$(esc "$pt")" "$(esc "$fs")" "$(esc "$mnt")" "$(esc "$st")" "$(esc "${tmp:--}")"
		if [ "$bus" = "SATA" ]; then
			printf '<span class="cell-actions"><form method="post" action="/cgi-bin/nas200.cgi?tab=storage" class="inline-form"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="smart_test"><input type="hidden" name="dev" value="%s"><input type="hidden" name="mode" value="short"><button type="submit" class="secondary sm">Short</button></form>' "$ed"
			printf '<form method="post" action="/cgi-bin/nas200.cgi?tab=storage" class="inline-form"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="smart_test"><input type="hidden" name="dev" value="%s"><input type="hidden" name="mode" value="long"><button type="submit" class="secondary sm">Long</button></form></span>' "$ed"
		else
			printf '&mdash;'
		fi
		printf '</td></tr>\n'
	done
	cat <<EOF
  </table>
  </div>
  <div class="actions">
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" class="inline-form">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="storage_remount">
      <button type="submit">Rescan &amp; Mount All</button>
    </form>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" class="inline-form">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="standby_now">
      <button type="submit" class="secondary">Spin Down Drives Now</button>
    </form>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" class="inline-form">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="eject_usb"><input type="hidden" name="usb_port" value="1">
      <button type="submit" class="secondary">Eject USB 1</button>
    </form>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" class="inline-form">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="eject_usb"><input type="hidden" name="usb_port" value="2">
      <button type="submit" class="secondary">Eject USB 2</button>
    </form>
  </div>
</div>
<div class="grid">
  <div class="card">
    <h2>Format Single Drive (GPT)</h2>
    <div class="warn">Warning: Erases all data on the selected disk and writes a fresh 4K-aligned GPT partition table.</div>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" onsubmit="return confirm('Erase all data and format selected drive with GPT?')">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="format_single">
      <label>Target Disk</label>
      <select name="dev">
EOF
	printf '%s\n' "$DISK_LIST" | while IFS='|' read -r d bus mod sz gt2 pt fs mnt st tmp; do
		[ -z "$d" ] && continue
		[ "$bus" = "RAID" ] && continue
		ed="$(esc "$d")"
		printf '<option value="%s">%s (%s &bull; %s &bull; %s)</option>\n' "$ed" "$ed" "$(esc "$bus")" "$(esc "$mod")" "$(esc "$sz")"
	done
	cat <<EOF
        <option value="/dev/sda">/dev/sda (Bay 1 fallback)</option>
        <option value="/dev/sdb">/dev/sdb (Bay 2 fallback)</option>
      </select>
      <label>Filesystem</label>
      <select name="fstype">
        <option value="ext4">ext4 (64-bit, metadata_csum &mdash; Recommended)</option>
        <option value="ext3">ext3 (Legacy Linux)</option>
        <option value="vfat">FAT32 (USB cross-platform, &le;2 TB)</option>
      </select>
      <button type="submit" class="danger">Format Drive (GPT)</button>
    </form>
  </div>
  <div class="card">
    <h2>Create 2-Bay GPT RAID (sda + sdb)</h2>
    <div class="warn">Warning: Erases both Bay 1 and Bay 2 drives and builds a <code>mdadm</code> v1.2 array (&gt;2 TB capable).</div>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" onsubmit="return confirm('Erase BOTH SATA drives and create a RAID array?')">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="create_raid">
      <label>RAID Level</label>
      <select name="raid_level">
        <option value="1">RAID 1 (Mirroring &mdash; Redundancy)</option>
        <option value="0">RAID 0 (Striping &mdash; Max Capacity/Speed)</option>
      </select>
      <label>Filesystem</label>
      <select name="raid_fs">
        <option value="ext4">ext4 (64-bit, Recommended)</option>
        <option value="ext3">ext3</option>
      </select>
      <button type="submit" class="danger">Create GPT RAID Array</button>
    </form>
  </div>
</div>
<div class="grid">
  <div class="card">
    <h2>Swapfile &amp; ZRAM (&gt;2 TB fsck Safety Net)</h2>
    <div class="note">Enabling a 256 MiB disk swapfile prevents out-of-memory errors when running <code>e2fsck</code> on large (&gt;2 TB) drives with 32 MiB RAM.</div>
    <pre>$(cat /proc/swaps 2>/dev/null | html_escape)</pre>
    <div class="actions">
      <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" class="inline-form">
        <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="swap_on"><input type="hidden" name="swap_mb" value="256">
        <button type="submit">Enable 256 MiB Swapfile</button>
      </form>
      <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" class="inline-form">
        <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="swap_off">
        <button type="submit" class="secondary">Disable Swapfile</button>
      </form>
    </div>
  </div>
  <div class="card">
    <h2>Filesystem Check &amp; Repair</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="check_disk">
      <label>Partition or RAID Device (e.g. /dev/sda1, /dev/md0)</label>
      <input type="text" name="dev" value="/dev/sda1" maxlength="16" required>
      <button type="submit" class="secondary">Run e2fsck / fsck.vfat</button>
    </form>
  </div>
</div>
<div class="grid">
  <div class="card">
    <h2>Shared Folders &amp; Permissions</h2>
    <div class="note">Create or update folder ownership &amp; permissions under mounted NAS volumes (helpful for non-root SFTP users and <code>root_squash</code> NFSv3 clients).</div>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="create_folder">
      <div class="row">
        <div>
          <label>Volume</label>
          <select name="folder_base">
            <option value="/mnt/nas/volume1">/mnt/nas/volume1</option>
            <option value="/mnt/nas/volume2">/mnt/nas/volume2</option>
            <option value="/mnt/nas/raid">/mnt/nas/raid</option>
          </select>
        </div>
        <div>
          <label>Folder Name (e.g. media, backups)</label>
          <input type="text" name="folder_name" maxlength="64" pattern="[A-Za-z0-9][A-Za-z0-9._-]*" required>
        </div>
      </div>
      <div class="row">
        <div>
          <label>Owner</label>
          <select name="folder_owner">
EOF
	/usr/sbin/nas200-users list | while IFS=: read -r u _ _ _; do
		eu="$(esc "$u")"
		printf '<option value="%s">%s</option>\n' "$eu" "$eu"
	done
	cat <<EOF
          </select>
        </div>
        <div>
          <label>Permissions</label>
          <select name="folder_mode">
            <option value="0775">0775 (Owner+Group RW, Others Read)</option>
            <option value="0755">0755 (Owner RW, Others Read)</option>
            <option value="0770">0770 (Owner+Group RW, Private)</option>
            <option value="0700">0700 (Owner Only)</option>
            <option value="0777">0777 (Everyone RW &mdash; Easy NFS)</option>
          </select>
        </div>
      </div>
      <button type="submit">Create / Update Folder Permissions</button>
    </form>
    <div class="tbl-scroll mt-md">
    <table>
      <tr><th>Folder</th><th>Owner</th><th>Mode</th><th>Size</th><th>Action</th></tr>
EOF
	for vol in /mnt/nas/raid /mnt/nas/volume1 /mnt/nas/volume2; do
		mountpoint -q "$vol" 2>/dev/null || continue
		for dir in "$vol"/*; do
			[ -d "$dir" ] || continue
			[ "$(basename "$dir")" = "lost+found" ] && continue
			OWN="$(stat -c '%U' "$dir" 2>/dev/null || echo root)"
			MOD="$(stat -c '%a' "$dir" 2>/dev/null || echo 755)"
			DSZ="$(du -sh "$dir" 2>/dev/null | awk '{print $1}')"
			edir="$(esc "$dir")"
			printf '<tr><td><code>%s</code></td><td>%s</td><td><code>%s</code></td><td>%s</td><td><form method="post" action="/cgi-bin/nas200.cgi?tab=storage" class="inline-form"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="del_folder"><input type="hidden" name="folder_path" value="%s"><button type="submit" class="danger sm">Remove Empty</button></form></td></tr>\n' \
				"$edir" "$(esc "$OWN")" "$(esc "$MOD")" "$(esc "${DSZ:--}")" "$edir"
		done
	done
	cat <<EOF
    </table>
    </div>
  </div>
  <div class="card">
    <h2>RAID-1 Maintenance &amp; Recovery</h2>
    <pre>$(cat /proc/mdstat 2>/dev/null | html_escape)
$(if [ -b /dev/md0 ]; then echo ""; echo "--- mdadm --detail /dev/md0 ---"; mdadm --detail /dev/md0 2>&1 | html_escape; fi)</pre>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" onsubmit="return confirm('Partition replacement drive and add it to /dev/md0?')">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="raid_rebuild">
      <label>Add Replacement SATA Drive to Degraded RAID-1 (/dev/md0)</label>
      <select name="dev">
        <option value="/dev/sda">/dev/sda (Bay 1)</option>
        <option value="/dev/sdb">/dev/sdb (Bay 2)</option>
      </select>
      <button type="submit" class="secondary">Rebuild / Add Replacement Drive</button>
    </form>
    <div class="actions">
      <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" class="inline-form">
        <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="raid_scrub">
        <button type="submit" class="secondary">Run RAID-1 Integrity Scrub</button>
      </form>
    </div>
  </div>
</div>
EOF
	;;

nfs)
	NE1=""; NE0=""; [ "${NFS_ENABLE:-1}" = "1" ] && NE1="selected" || NE0="selected"
	cat <<EOF
<div class="grid">
  <div class="card">
    <h2>NFSv3 Server Settings</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=nfs">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_nfs_service">
      <label>NFSv3 Server (Kernel nfsd + rpcbind + mountd)</label>
      <select name="nfs_enable"><option value="1" ${NE1}>Enabled</option><option value="0" ${NE0}>Disabled</option></select>
      <label>Kernel NFSD Threads (1&ndash;4; 2 recommended for 32 MiB RAM)</label>
      <input type="number" min="1" max="4" name="nfs_threads" value="$(esc "${NFS_THREADS:-2}")" required>
      <button type="submit">Save &amp; Restart NFSv3</button>
    </form>
  </div>
  <div class="card">
    <h2>Add NFSv3 Export</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=nfs">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="add_nfs_export">
      <label>Directory Path</label>
      <input type="text" name="exp_path" value="/mnt/nas/volume1" maxlength="256" required>
      <label>Allowed Private Subnet / Client IP</label>
      <input type="text" name="exp_subnet" value="192.168.0.0/16" maxlength="18" required>
      <div class="row">
        <div>
          <label>Permissions</label>
          <select name="exp_rw"><option value="rw">Read / Write (rw)</option><option value="ro">Read Only (ro)</option></select>
        </div>
        <div>
          <label>UID Squash</label>
          <select name="exp_squash"><option value="no_root_squash">no_root_squash</option><option value="root_squash">root_squash</option><option value="all_squash">all_squash</option></select>
        </div>
      </div>
      <label>Write Mode (<code>async</code> is 3&ndash;5x faster on i486SX; use with UPS)</label>
      <select name="exp_sync"><option value="sync">sync (Safest on power loss)</option><option value="async">async (Max write speed &mdash; UPS recommended)</option></select>
      <button type="submit">Add NFSv3 Export</button>
    </form>
  </div>
</div>
<div class="card">
  <h2>Configured Exports (<code>/etc/exports</code>)</h2>
  <div class="tbl-scroll">
  <table>
    <tr><th>Export Rule</th><th>Client Mount Example</th><th>Action</th></tr>
EOF
	awk '!/^[[:space:]]*#/ && NF >= 2 {print NR "|" $0}' /etc/exports 2>/dev/null | while IFS='|' read -r lno rule; do
		ep="$(esc "$(printf '%s' "$rule" | awk '{print $1}')")"
		host_hint="$(esc "${CUR_IP:-${HOSTNAME}.local}")"
		elno="$(esc "$lno")"
		printf '<tr><td><code>%s</code></td><td><code>mount -t nfs -o vers=3 %s:%s /mnt</code><br><small class="muted">fstab: <code>%s:%s /mnt nfs vers=3,_netdev 0 0</code></small></td><td>' \
			"$(esc "$rule")" "$host_hint" "$ep" "$host_hint" "$ep"
		printf '<form method="post" action="/cgi-bin/nas200.cgi?tab=nfs" class="inline-form"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="del_nfs_export"><input type="hidden" name="line_no" value="%s"><button type="submit" class="danger sm">Delete</button></form></td></tr>\n' "$elno"
	done
	cat <<EOF
  </table>
  </div>
  <pre>$(exportfs -v 2>&1 | html_escape)</pre>
</div>
EOF
	;;

backup)
	RE1=""; RE0=""; [ "${RSYNCD_ENABLE:-0}" = "1" ] && RE1="selected" || RE0="selected"
	BD1=""; BD0=""; [ "${BACKUP_DELETE:-0}" = "1" ] && BD1="selected" || BD0="selected"
	RCONF_ESC="$(cat /etc/rsyncd.conf 2>/dev/null | html_escape)"
	RALLOW_CUR="$(awk -F= '/^hosts allow/ {gsub(/^ +| +$/,"",$2); print $2; exit}' /etc/rsyncd.conf 2>/dev/null)"
	[ -z "$RALLOW_CUR" ] && RALLOW_CUR="${RSYNCD_ALLOW:-192.168.0.0/16 10.0.0.0/8 172.16.0.0/12}"
	H_RALLOW="$(esc "$RALLOW_CUR")"
	H_RPORT="$(esc "${RSYNCD_PORT:-873}")"
	H_BSRC="$(esc "${BACKUP_SRC}")"
	H_BDST="$(esc "${BACKUP_DST}")"
	H_BCRON="$(esc "${BACKUP_CRON}")"
	H_IP_HINT="$(esc "${CUR_IP:-<nas-ip>}")"
	cat <<EOF
<div class="grid">
  <div class="card">
    <h2>Rsync Daemon (LAN Backup Server)</h2>
    <div class="note">Fastest LAN transfer (no SSH crypto or delta hashing): <code>rsync -aW --inplace /data/ rsync://${H_IP_HINT}:${H_RPORT}/volume1/</code><br>Over SSH: <code>rsync -aW -e ssh /data/ root@${H_IP_HINT}:/mnt/nas/volume1/</code></div>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=backup">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_rsyncd">
      <div class="row">
        <div>
          <label>Rsync Daemon</label>
          <select name="rsyncd_enable"><option value="1" ${RE1}>Enabled</option><option value="0" ${RE0}>Disabled (SSH rsync still works)</option></select>
        </div>
        <div>
          <label>Port</label>
          <input type="number" min="1" max="65535" name="rsyncd_port" value="${H_RPORT}" required>
        </div>
      </div>
      <label>Allowed LAN Subnets (<code>hosts allow</code>, space-separated CIDRs)</label>
      <input type="text" name="rsyncd_allow" value="${H_RALLOW}" maxlength="256">
      <label><code>/etc/rsyncd.conf</code> (Modules &amp; Advanced Options)</label>
      <textarea name="rsyncd_conf" rows="9" maxlength="8192">${RCONF_ESC}</textarea>
      <button type="submit">Save &amp; Restart Rsyncd</button>
    </form>
  </div>
  <div class="card">
    <h2>One-Touch &amp; Scheduled Local Backup</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=backup">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_backup">
      <label>Source Directory</label>
      <input type="text" name="backup_src" value="${H_BSRC}" maxlength="256">
      <label>Destination Directory</label>
      <input type="text" name="backup_dst" value="${H_BDST}" maxlength="256">
      <label>Mirror Mode</label>
      <select name="backup_delete"><option value="0" ${BD0}>Incremental (Keep deleted files)</option><option value="1" ${BD1}>Exact Mirror (--delete)</option></select>
      <label>Schedule Preset (fills cron below)</label>
      <select onchange="if(this.value!=='custom') document.getElementById('bcron').value=this.value">
        <option value="custom">-- Pick a preset --</option>
        <option value="">Manual / One-Touch Button Only</option>
        <option value="0 * * * *">Hourly (top of every hour)</option>
        <option value="0 3 * * *">Daily at 03:00</option>
        <option value="0 3 * * 0">Weekly (Sunday 03:00)</option>
      </select>
      <label>Cron Expression</label>
      <input type="text" id="bcron" name="backup_cron" value="${H_BCRON}" maxlength="64">
      <button type="submit">Save Backup Job</button>
    </form>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=backup">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="run_backup">
      <button type="submit" class="secondary">Run One-Touch Backup Now</button>
    </form>
  </div>
</div>
EOF
	;;

users)
	SE1=""; SE0=""; [ "${SSH_ENABLE:-1}" = "1" ] && SE1="selected" || SE0="selected"
	SR1=""; SR0=""; [ "${SSH_ROOT_LOGIN:-1}" = "1" ] && SR1="selected" || SR0="selected"
	SP1=""; SP0=""; [ "${SSH_PASSWORD_AUTH:-1}" = "1" ] && SP1="selected" || SP0="selected"
	H_SPORT="$(esc "${SSH_PORT:-22}")"
	H_IP_HINT="$(esc "${CUR_IP:-<nas-ip>}")"
	cat <<EOF
<div class="note">Connect from your private LAN: <code>sftp -P ${H_SPORT} user@${H_IP_HINT}</code> or <code>scp -P ${H_SPORT} file user@${H_IP_HINT}:/mnt/nas/volume1/</code>. TCP port forwarding is disabled.</div>
<div class="grid">
  <div class="card">
    <h2>SSH / SCP / SFTP Server (Dropbear)</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=users">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_ssh">
      <label>SSH/SFTP Service</label>
      <select name="ssh_enable"><option value="1" ${SE1}>Enabled</option><option value="0" ${SE0}>Disabled</option></select>
      <label>SSH Port</label>
      <input type="number" min="1" max="65535" name="ssh_port" value="${H_SPORT}" required>
      <label>Root Login</label>
      <select name="ssh_root"><option value="1" ${SR1}>Allowed</option><option value="0" ${SR0}>Disabled</option></select>
      <label>Password Authentication</label>
      <select name="ssh_pw"><option value="1" ${SP1}>Allowed</option><option value="0" ${SP0}>SSH Keys Only</option></select>
      <button type="submit">Save &amp; Restart SSH</button>
    </form>
  </div>
  <div class="card">
    <h2>Add / Update User</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=users">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="add_user">
      <label>Username</label>
      <input type="text" name="username" maxlength="32" pattern="[a-z][a-z0-9_-]*" required>
      <label>Password (4&ndash;128 chars)</label>
      <input type="password" name="password" minlength="4" maxlength="128" required>
      <label>Access Type</label>
      <select name="mode"><option value="sftp">SFTP / SCP Only (Restricted)</option><option value="shell">Full SSH Shell + SFTP/SCP + Rsync</option></select>
      <label>Home / Data Directory</label>
      <input type="text" name="homedir" value="/mnt/nas" maxlength="256">
      <button type="submit">Save User</button>
    </form>
  </div>
</div>
<div class="card">
  <h2>Users</h2>
  <div class="tbl-scroll">
  <table>
    <tr><th>Username</th><th>UID</th><th>Home</th><th>Shell / Access</th><th>Action</th></tr>
EOF
	/usr/sbin/nas200-users list | while IFS=: read -r u uid h sh; do
		eu="$(esc "$u")"
		printf '<tr><td><b>%s</b></td><td>%s</td><td><code>%s</code></td><td><code>%s</code></td><td>' "$eu" "$(esc "$uid")" "$(esc "$h")" "$(esc "$sh")"
		if [ "$u" != "root" ]; then
			printf '<form method="post" action="/cgi-bin/nas200.cgi?tab=users" class="inline-form"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="del_user"><input type="hidden" name="username" value="%s"><button type="submit" class="danger sm">Delete</button></form>' "$eu"
		else
			printf '&mdash;'
		fi
		printf '</td></tr>\n'
	done
	cat <<EOF
  </table>
  </div>
</div>
<div class="grid">
  <div class="card">
    <h2>Change User / <code>root</code> SSH Password</h2>
    <div class="note">Updates the Linux password used for SSH/SCP/SFTP logins for <code>root</code> or any SFTP user and saves it to flash.</div>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=users">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_user_pass">
      <label>Account</label>
      <select name="pw_user">
EOF
	/usr/sbin/nas200-users list | while IFS=: read -r u _ _ _; do
		eu="$(esc "$u")"
		printf '<option value="%s">%s</option>\n' "$eu" "$eu"
	done
	cat <<EOF
      </select>
      <label>New Password (4&ndash;128 chars)</label>
      <input type="password" name="root_pass" minlength="4" maxlength="128" required>
      <button type="submit">Update Password</button>
    </form>
  </div>
  <div class="card">
    <h2>Add SSH Public Key</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=users">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="add_ssh_key">
      <label>Username</label>
      <select name="key_user">
EOF
	/usr/sbin/nas200-users list | while IFS=: read -r u _ _ _; do
		eu="$(esc "$u")"
		printf '<option value="%s">%s</option>\n' "$eu" "$eu"
	done
	cat <<EOF
      </select>
      <label>SSH Public Key (ssh-ed25519 / ssh-rsa ...)</label>
      <textarea name="pubkey" rows="3" maxlength="4096" required></textarea>
      <button type="submit">Add Public Key</button>
    </form>
  </div>
</div>
<div class="card">
  <h2>Authorized SSH Keys (All Users)</h2>
  <div class="tbl-scroll">
  <table>
    <tr><th>User</th><th>#</th><th>Key</th><th>Action</th></tr>
EOF
	/usr/sbin/nas200-users list | while IFS=: read -r u _ _ _; do
		eu="$(esc "$u")"
		/usr/sbin/nas200-users listkeys "$u" | while IFS='|' read -r klno ktxt; do
			[ -z "$klno" ] && continue
			eklno="$(esc "$klno")"
			kshort="$(printf '%s' "$ktxt" | awk '{print $1 " " substr($2,1,24) "... " $3}' | html_escape)"
			printf '<tr><td><b>%s</b></td><td>%s</td><td><code>%s</code></td><td><form method="post" action="/cgi-bin/nas200.cgi?tab=users" class="inline-form"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="del_ssh_key"><input type="hidden" name="key_user" value="%s"><input type="hidden" name="key_line" value="%s"><button type="submit" class="danger sm">Delete</button></form></td></tr>\n' \
				"$eu" "$eklno" "$kshort" "$eu" "$eklno"
		done
	done
	cat <<EOF
  </table>
  </div>
</div>
EOF
	;;

network)
	SEL_DHCP=""; SEL_STATIC=""; [ "$NET_MODE" = "static" ] && SEL_STATIC="selected" || SEL_DHCP="selected"
	MD1=""; MD0=""; [ "${MDNS_ENABLE:-1}" = "1" ] && MD1="selected" || MD0="selected"
	NIC_STATE="$(cat /sys/class/net/eth0/operstate 2>/dev/null || echo unknown)"
	NIC_SPEED="$(cat /sys/class/net/eth0/speed 2>/dev/null || echo -)"
	NIC_DUPLEX="$(cat /sys/class/net/eth0/duplex 2>/dev/null || echo -)"
	[ "$NIC_SPEED" != "-" ] && NIC_LINK="${NIC_STATE} (${NIC_SPEED} Mb/s ${NIC_DUPLEX})" || NIC_LINK="${NIC_STATE}"
	cat <<EOF
<div class="grid">
  <div class="card">
    <h2>Private LAN Interface (eth0)</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=network">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_network">
      <label>IP Mode</label>
      <select name="net_mode"><option value="dhcp" ${SEL_DHCP}>DHCP (Automatic)</option><option value="static" ${SEL_STATIC}>Static IP</option></select>
      <label>Static IP Address</label>
      <input type="text" name="net_ip" value="$(esc "${NET_IP}")" maxlength="15">
      <label>Subnet Mask</label>
      <input type="text" name="net_mask" value="$(esc "${NET_MASK}")" maxlength="15">
      <label>Default Gateway</label>
      <input type="text" name="net_gw" value="$(esc "${NET_GW}")" maxlength="15">
      <label>DNS Server(s)</label>
      <input type="text" name="net_dns" value="$(esc "${NET_DNS}")" maxlength="64">
      <label>mDNS Zero-Conf Discovery (<code>${H_HOST}.local</code>)</label>
      <select name="mdns_enable"><option value="1" ${MD1}>Enabled</option><option value="0" ${MD0}>Disabled</option></select>
      <button type="submit">Save &amp; Apply Network</button>
    </form>
  </div>
  <div class="card">
    <h2>Live Interface &amp; Link Status</h2>
    <div class="kv"><span>NIC Link (eth0)</span><span><span class="badge $([ "$NIC_STATE" = "up" ] && echo ok || echo off)">$(esc "${NIC_LINK}")</span></span></div>
    <div class="kv"><span>MAC Address</span><span><code>${H_MAC}</code></span></div>
    <div class="kv"><span>mDNS Address</span><span><code>${H_HOST}.local</code></span></div>
    <div class="note mt-md">
      <b>Private LAN Only:</b> Remote WAN access (UPnP, DDNS, SSH TCP port forwarding) is disabled, and the Web UI is restricted to RFC1918 private LAN subnets.
    </div>
    <pre>$(ip addr show eth0 2>/dev/null | html_escape)

Routes:
$(ip route 2>/dev/null | html_escape)

DNS (/etc/resolv.conf):
$(cat /etc/resolv.conf 2>/dev/null | html_escape)</pre>
  </div>
</div>
EOF
	;;

system)
	SEL_NTP1=""; SEL_NTP0=""; [ "${NTP_ENABLE:-1}" = "1" ] && SEL_NTP1="selected" || SEL_NTP0="selected"
	SF1=""; SF0=""; [ "${SMART_FAN:-1}" = "1" ] && SF1="selected" || SF0="selected"
	ZR1=""; ZR0=""; [ "${ZRAM_ENABLE:-1}" = "1" ] && ZR1="selected" || ZR0="selected"
	WD1=""; WD0=""; [ "${WATCHDOG_ENABLE:-1}" = "1" ] && WD1="selected" || WD0="selected"
	HC1=""; HC0=""; [ "${HEALTH_CHECK_ENABLE:-1}" = "1" ] && HC1="selected" || HC0="selected"
	cat <<EOF
<div class="grid">
  <div class="card">
    <h2>System &amp; Time</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_system">
      <label>Hostname (also updates mDNS <code>&lt;hostname&gt;.local</code>)</label>
      <input type="text" name="hostname" value="${H_HOST}" maxlength="63" required>
      <label>POSIX Timezone (e.g. UTC0, EST5EDT, PST8PDT)</label>
      <input type="text" name="tz" value="$(esc "${TZ}")" maxlength="64" required>
      <label>NTP Time Sync</label>
      <select name="ntp_enable"><option value="1" ${SEL_NTP1}>Enabled</option><option value="0" ${SEL_NTP0}>Disabled</option></select>
      <label>NTP Server(s) (space-separated; DHCP option 42 is also used automatically)</label>
      <input type="text" name="ntp_server" value="$(esc "${NTP_SERVER}")" maxlength="256" required>
      <label>Web UI Port</label>
      <input type="number" min="1" max="65535" name="web_port" value="$(esc "${WEB_PORT}")" required>
      <button type="submit">Save System Settings</button>
    </form>
    <div class="kv mt-sm"><span>NTP Status</span><span><span class="badge $([ "$NTP_SEV" = "SYNCED" ] && echo ok || echo off)">${H_NSEV}</span> ${H_NTXT}</span></div>
    <div class="actions">
      <form method="post" action="/cgi-bin/nas200.cgi?tab=system" class="inline-form">
        <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="sync_ntp">
        <button type="submit" class="secondary">Sync Time Now</button>
      </form>
    </div>
    <hr>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="set_time">
      <label>Manual UTC Clock Set (for air-gapped LANs without NTP)</label>
      <input type="text" id="mtime" name="manual_time" value="$(date -u '+%Y-%m-%d %H:%M:%S')" maxlength="19" required>
      <div class="actions">
        <button type="submit" class="secondary">Set Clock &amp; RTC</button>
        <button type="button" class="secondary" onclick="var d=new Date(),p=function(n){return (n<10?'0':'')+n};document.getElementById('mtime').value=d.getUTCFullYear()+'-'+p(d.getUTCMonth()+1)+'-'+p(d.getUTCDate())+' '+p(d.getUTCHours())+':'+p(d.getUTCMinutes())+':'+p(d.getUTCSeconds())">Use Browser UTC Time</button>
      </div>
    </form>
  </div>
  <div class="card">
    <h2>Smart Fan, Spindown, ZRAM &amp; Watchdog</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_hardware">
      <label>Smart Cooling Fan</label>
      <select name="smart_fan"><option value="1" ${SF1}>Auto (Off when drives idle)</option><option value="0" ${SF0}>Always On</option></select>
      <div class="row">
        <div>
          <label>Fan Idle Delay (min)</label>
          <input type="number" min="0" max="1440" name="fan_off_min" value="$(esc "${FAN_OFF_MINUTES:-20}")" required>
        </div>
        <div>
          <label>HDD Spindown (min, 0=off)</label>
          <input type="number" min="0" max="1440" name="hdd_spindown" value="$(esc "${HDD_SPINDOWN_MINUTES:-30}")" required>
        </div>
      </div>
      <div class="row">
        <div>
          <label>ZRAM Compressed Swap (16M)</label>
          <select name="zram_enable"><option value="1" ${ZR1}>Enabled</option><option value="0" ${ZR0}>Disabled</option></select>
        </div>
        <div>
          <label>Hardware Watchdog</label>
          <select name="watchdog_enable"><option value="1" ${WD1}>Enabled (Auto-reboot on hang)</option><option value="0" ${WD0}>Disabled</option></select>
        </div>
      </div>
      <label>Disk Full Alert Threshold (%)</label>
      <input type="number" min="50" max="99" name="disk_full_pct" value="$(esc "${DISK_FULL_PERCENT:-95}")" required>
      <button type="submit">Save Hardware Settings</button>
    </form>
    <div class="actions">
      <form method="post" action="/cgi-bin/nas200.cgi?tab=system" class="inline-form"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="hw_test"><input type="hidden" name="hw_cmd" value="beep"><button type="submit" class="secondary">Beep</button></form>
      <form method="post" action="/cgi-bin/nas200.cgi?tab=system" class="inline-form"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="hw_test"><input type="hidden" name="hw_cmd" value="fan_on"><button type="submit" class="secondary">Fan On</button></form>
      <form method="post" action="/cgi-bin/nas200.cgi?tab=system" class="inline-form"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="hw_test"><input type="hidden" name="hw_cmd" value="fan_off"><button type="submit" class="secondary">Fan Off</button></form>
    </div>
  </div>
</div>
<div class="grid">
  <div class="card">
    <h2>Health Monitor &amp; Optional Email Alerts</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_health">
      <label>Periodic RAID / SMART / Temp Check (every 15 min)</label>
      <select name="health_enable"><option value="1" ${HC1}>Enabled</option><option value="0" ${HC0}>Disabled</option></select>
      <label>LAN SMTP Relay (optional, e.g. 192.168.1.2:25)</label>
      <input type="text" name="alert_smtp" value="$(esc "${ALERT_SMTP}")" maxlength="134">
      <div class="row">
        <div>
          <label>From Address</label>
          <input type="text" name="alert_from" value="$(esc "${ALERT_FROM:-nas200@local}")" maxlength="254">
        </div>
        <div>
          <label>Alert Recipient Email</label>
          <input type="text" name="alert_email" value="$(esc "${ALERT_EMAIL}")" maxlength="254">
        </div>
      </div>
      <button type="submit">Save Health Alert Settings</button>
    </form>
    <div class="actions">
      <form method="post" action="/cgi-bin/nas200.cgi?tab=system" class="inline-form">
        <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="test_alert_email">
        <button type="submit" class="secondary">Send Test Email</button>
      </form>
    </div>
  </div>
  <div class="card">
    <h2>Admin Password, Config Backup &amp; Restore</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_admin_pass">
      <label>New Web UI Password (user "admin", 4&ndash;128 chars)</label>
      <input type="password" name="admin_pass" minlength="4" maxlength="128" required>
      <button type="submit">Change Admin Password</button>
    </form>
    <hr>
    <div class="actions">
      <a class="btn" href="/cgi-bin/nas200.cgi?tab=export_cfg">Download Config (.tar.gz)</a>
    </div>
    <form method="post" action="/cgi-bin/restore.cgi?csrf=${CSRF_TOKEN}" enctype="multipart/form-data" onsubmit="return confirm('Restore uploaded configuration archive and save to flash?')">
      <label>Restore Config Backup (.tar.gz)</label>
      <input type="file" name="config" accept=".gz,.tgz" required>
      <button type="submit" class="secondary">Upload &amp; Restore Config</button>
    </form>
    <hr>
    <div class="actions">
      <form method="post" action="/cgi-bin/nas200.cgi?tab=system" class="inline-form"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="reboot"><button type="submit" class="secondary">Reboot</button></form>
      <form method="post" action="/cgi-bin/nas200.cgi?tab=system" class="inline-form"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="poweroff"><button type="submit" class="danger">Power Off</button></form>
      <form method="post" action="/cgi-bin/nas200.cgi?tab=system" class="inline-form" onsubmit="return confirm('Restore factory defaults and reboot?')"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="factory_reset"><button type="submit" class="danger">Factory Reset</button></form>
    </div>
  </div>
</div>
EOF
	;;

logs)
	cat <<EOF
<div class="card">
  <h2>
    <span>Latest Health Monitor Report</span>
    <span class="card-actions">
      <a class="btn secondary sm" href="/cgi-bin/nas200.cgi?tab=diag_bundle">Download Diagnostic Bundle (.txt)</a>
      <form method="post" action="/cgi-bin/nas200.cgi?tab=logs" class="inline-form"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="run_health"><button type="submit" class="secondary sm">Run Health Check Now</button></form>
    </span>
  </h2>
  <pre>$(cat /var/run/nas200-health.log 2>/dev/null | html_escape || echo "Health check has not run yet.")</pre>
</div>
<div class="grid">
  <div class="card">
    <h2>System Log (<code>syslog</code>)</h2>
    <pre>$(logread 2>/dev/null | tail -n 80 | html_escape || echo "No syslog entries yet.")</pre>
  </div>
  <div class="card">
    <h2>Active Clients &amp; Services</h2>
    <pre>NFSv3 Mounted Clients:
$(showmount -a 127.0.0.1 2>/dev/null | html_escape || echo "None")

Active TCP Connections (SSH / HTTP / Rsync / NFS):
$(netstat -tn 2>/dev/null | awk 'NR<=2 || /:22 |:80 |:873 |:2049 /' | html_escape)

Top Running Processes:
$(ps w 2>/dev/null | grep -v '\[.*\]' | head -n 25 | html_escape)</pre>
  </div>
</div>
<div class="grid">
  <div class="card">
    <h2>One-Touch Backup Log</h2>
    <pre>$(tail -n 50 /var/log/nas200-backup.log 2>/dev/null | html_escape || echo "No backup runs yet.")</pre>
  </div>
  <div class="card">
    <h2>Rsync Daemon Log</h2>
    <pre>$(tail -n 50 /var/log/rsyncd.log 2>/dev/null | html_escape || echo "Rsync daemon has no log entries.")</pre>
  </div>
</div>
<div class="card">
  <h2>SMART Health &amp; Self-Test Log (/dev/sda &amp; /dev/sdb)</h2>
  <pre>$(/usr/sbin/nas200-storage smart /dev/sda 2>&1 | head -n 55 | html_escape)
--- /dev/sdb ---
$(/usr/sbin/nas200-storage smart /dev/sdb 2>&1 | head -n 55 | html_escape)</pre>
</div>
<div class="card">
  <h2>Kernel Messages (dmesg)</h2>
  <pre>$(dmesg 2>/dev/null | tail -n 80 | html_escape)</pre>
</div>
EOF
	;;

upgrade)
	cat <<EOF
<div class="card">
  <h2>Firmware Upgrade (Linksys NAS200 8 MiB Sercomm .bin)</h2>
  <div class="warn">
    Upload an exact 8 MiB (8,388,608-byte) NAS200 firmware image (<code>nas200-updated.bin</code>).
    The image is validated (size, bzImage header, SquashFS magic, Sercomm PID, and MD5) before streaming to
    <code>mtd0</code> (Kernel) and <code>mtd1</code> (RootFS). Configuration (<code>mtd2</code>) and RedBoot + MAC (<code>mtd3</code>) are preserved.
  </div>
  <form method="post" action="/cgi-bin/upgrade.cgi?csrf=${CSRF_TOKEN}" enctype="multipart/form-data" onsubmit="return confirm('Verify and flash uploaded firmware image? Do not unplug power.')">
    <label>Firmware Image (.bin)</label>
    <input type="file" name="firmware" accept=".bin" required>
    <button type="submit" class="danger">Upload, Verify &amp; Flash Firmware</button>
  </form>
</div>
EOF
	;;
esac

cat <<EOF
  </div>
</main>
</body>
</html>
EOF
