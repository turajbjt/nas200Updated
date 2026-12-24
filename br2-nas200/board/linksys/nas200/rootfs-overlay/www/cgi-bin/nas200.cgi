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
	httpd -d "$1" 2>/dev/null || printf '%s' "$1"
}

html_escape() {
	sed -e 's/&/\&amp;/g' -e 's/</\&lt;/g' -e 's/>/\&gt;/g' -e 's/"/\&quot;/g'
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

valid_block_dev() {
	printf '%s' "$1" | grep -qE '^/dev/(sd[a-z][0-9]*|md[0-9]+)$'
}

TAB="$(get_param tab "$QUERY_STRING")"
[ -z "$TAB" ] && TAB="status"

MSG=""
if [ "$REQUEST_METHOD" = "POST" ] && [ -n "$CONTENT_LENGTH" ] && [ "$CONTENT_LENGTH" -le 65536 ] 2>/dev/null; then
	POST_DATA="$(dd bs=1 count="$CONTENT_LENGTH" 2>/dev/null)"
	POST_CSRF="$(urldecode "$(get_param csrf "$POST_DATA")" | tr -cd 'a-f0-9')"
	ACTION="$(urldecode "$(get_param action "$POST_DATA")")"

	if ! check_same_origin || [ -z "$CSRF_TOKEN" ] || [ "$POST_CSRF" != "$CSRF_TOKEN" ]; then
		MSG="Security check failed (invalid CSRF token or cross-origin request). Reload the page and try again."
		ACTION=""
	fi

	case "$ACTION" in
	save_system)
		NEW_HOST="$(urldecode "$(get_param hostname "$POST_DATA")" | tr -cd 'a-zA-Z0-9.-')"
		NEW_TZ="$(urldecode "$(get_param tz "$POST_DATA")" | tr -cd 'a-zA-Z0-9:+/_-')"
		NEW_NTP_EN="$(urldecode "$(get_param ntp_enable "$POST_DATA")" | tr -cd '01')"
		NEW_NTP_SRV="$(urldecode "$(get_param ntp_server "$POST_DATA")" | tr -cd 'a-zA-Z0-9. -')"
		NEW_WEB_PORT="$(urldecode "$(get_param web_port "$POST_DATA")" | tr -cd '0-9')"
		cat > /etc/nas200/system.conf <<EOF
HOSTNAME="${NEW_HOST:-nas200}"
TZ="${NEW_TZ:-UTC0}"
NTP_ENABLE=${NEW_NTP_EN:-0}
NTP_SERVER="${NEW_NTP_SRV:-pool.ntp.org time.cloudflare.com time.google.com}"
WEB_PORT=${NEW_WEB_PORT:-80}
EOF
		hostname "${NEW_HOST:-nas200}"
		echo "${NEW_HOST:-nas200}" > /etc/hostname
		echo "${NEW_TZ:-UTC0}" > /etc/TZ
		/etc/init.d/S42ntp restart >/dev/null 2>&1 || true
		/etc/init.d/S55nas200-daemons restart >/dev/null 2>&1 || true
		/usr/sbin/nas200-config save >/dev/null 2>&1 || true
		MSG="System & NTP settings saved to flash."
		;;

	sync_ntp)
		MSG="$(/usr/sbin/nas200-ntp sync 2>&1)"
		;;

	set_time)
		NEW_DT="$(urldecode "$(get_param manual_time "$POST_DATA")" | tr -d '\r\n')"
		if printf '%s' "$NEW_DT" | grep -qE '^[0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2}$'; then
			if date -u -s "$NEW_DT" >/dev/null 2>&1; then
				[ -c /dev/rtc0 ] && hwclock -w -u 2>/dev/null || true
				printf 'MANUAL|Set manually to %s UTC\n' "$NEW_DT" > /var/run/nas200-ntp.status
				MSG="System clock and hardware RTC updated to $NEW_DT UTC."
			else
				MSG="Failed to set date/time (check format YYYY-MM-DD HH:MM:SS)."
			fi
		else
			MSG="Invalid date/time format (expected YYYY-MM-DD HH:MM:SS in UTC)."
		fi
		;;

	save_admin_pass)
		P1="$(urldecode "$(get_param admin_pass "$POST_DATA")")"
		if [ -n "$P1" ]; then
			HASH="$(httpd -m "$P1")"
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
		fi
		;;

	save_user_pass|save_root_pass)
		PU="$(urldecode "$(get_param pw_user "$POST_DATA")" | tr -cd 'a-zA-Z0-9_-')"
		[ -z "$PU" ] && PU="root"
		RP1="$(urldecode "$(get_param root_pass "$POST_DATA")")"
		if [ -n "$RP1" ] && grep -q "^${PU}:" /etc/passwd; then
			MSG="$(/usr/sbin/nas200-users passwd "$PU" "$RP1" 2>&1)"
			if [ "$PU" = "root" ]; then
				touch /etc/nas200/.root_pw_set
				/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			fi
		else
			MSG="Invalid user or empty password."
		fi
		;;

	save_network)
		NM="$(urldecode "$(get_param net_mode "$POST_DATA")")"
		[ "$NM" = "static" ] || NM="dhcp"
		NIP="$(urldecode "$(get_param net_ip "$POST_DATA")" | tr -cd '0-9.')"
		NMSK="$(urldecode "$(get_param net_mask "$POST_DATA")" | tr -cd '0-9.')"
		NGW="$(urldecode "$(get_param net_gw "$POST_DATA")" | tr -cd '0-9.')"
		NDNS="$(urldecode "$(get_param net_dns "$POST_DATA")" | tr -cd '0-9. ')"
		MDNS="$(urldecode "$(get_param mdns_enable "$POST_DATA")" | tr -cd '01')"
		cat > /etc/nas200/network.conf <<EOF
NET_MODE="${NM:-dhcp}"
NET_IP="${NIP:-192.168.1.77}"
NET_MASK="${NMSK:-255.255.255.0}"
NET_GW="$NGW"
NET_DNS="${NDNS:-1.1.1.1}"
MDNS_ENABLE=${MDNS:-1}
EOF
		/usr/sbin/nas200-config save >/dev/null 2>&1 || true
		(/etc/init.d/S40network restart >/dev/null 2>&1 &)
		(/etc/init.d/S55nas200-daemons restart >/dev/null 2>&1 &)
		MSG="Network & mDNS settings saved and re-applying."
		;;

	save_nfs_service)
		NE="$(urldecode "$(get_param nfs_enable "$POST_DATA")" | tr -cd '01')"
		NT="$(urldecode "$(get_param nfs_threads "$POST_DATA")" | tr -cd '0-9')"
		[ -z "$NT" ] || [ "$NT" -lt 1 ] && NT=2
		[ "$NT" -gt 4 ] && NT=4
		cat > /etc/nas200/nfs.conf <<EOF
NFS_ENABLE=${NE:-0}
NFS_THREADS=$NT
EOF
		/usr/sbin/nas200-config save >/dev/null 2>&1 || true
		/etc/init.d/S51nfsd restart >/dev/null 2>&1 || true
		MSG="NFSv3 service updated."
		;;

	add_nfs_export)
		EPATH="$(urldecode "$(get_param exp_path "$POST_DATA")" | tr -cd 'a-zA-Z0-9/_.-')"
		ESUB="$(urldecode "$(get_param exp_subnet "$POST_DATA")" | tr -cd 'a-zA-Z0-9./*-')"
		ERW="$(urldecode "$(get_param exp_rw "$POST_DATA")")"
		ESQ="$(urldecode "$(get_param exp_squash "$POST_DATA")")"
		ESYNC="$(urldecode "$(get_param exp_sync "$POST_DATA")")"
		[ -z "$ESUB" ] && ESUB="192.168.0.0/16"
		[ "$ERW" = "ro" ] || ERW="rw"
		[ "$ESYNC" = "async" ] || ESYNC="sync"
		case "$ESQ" in
			no_root_squash|root_squash|all_squash) ;;
			*) ESQ="no_root_squash" ;;
		esac
		if [ -n "$EPATH" ]; then
			case "$EPATH" in
				/mnt/nas|/mnt/nas/*) ;;
				*) EPATH="" ;;
			esac
			case "$EPATH" in
				*".."*) EPATH="" ;;
			esac
		fi
		if [ -n "$EPATH" ]; then
			mkdir -p "$EPATH" 2>/dev/null || true
			# Remove any duplicate entry for same path + subnet
			grep -v "^${EPATH} ${ESUB}(" /etc/exports 2>/dev/null > /tmp/.exports.new || true
			printf '%s %s(%s,%s,no_subtree_check,%s)\n' "$EPATH" "$ESUB" "$ERW" "$ESYNC" "$ESQ" >> /tmp/.exports.new
			mv /tmp/.exports.new /etc/exports
			/etc/init.d/S51nfsd reload >/dev/null 2>&1 || true
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			MSG="Added NFSv3 export: $EPATH -> $ESUB ($ERW, $ESYNC, $ESQ)."
		else
			MSG="Export path must be under /mnt/nas/ with no '..' traversal."
		fi
		;;

	del_nfs_export)
		LINE_NO="$(urldecode "$(get_param line_no "$POST_DATA")" | tr -cd '0-9')"
		if [ -n "$LINE_NO" ]; then
			sed -i "${LINE_NO}d" /etc/exports
			/etc/init.d/S51nfsd reload >/dev/null 2>&1 || true
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			MSG="Removed NFSv3 export."
		fi
		;;

	save_rsyncd)
		RE="$(urldecode "$(get_param rsyncd_enable "$POST_DATA")" | tr -cd '01')"
		RP="$(urldecode "$(get_param rsyncd_port "$POST_DATA")" | tr -cd '0-9')"
		[ -z "$RP" ] || [ "$RP" -lt 1 ] || [ "$RP" -gt 65535 ] && RP=873
		RALLOW="$(urldecode "$(get_param rsyncd_allow "$POST_DATA")" | tr -cd '0-9./ ')"
		RCONF="$(urldecode "$(get_param rsyncd_conf "$POST_DATA")" | tr -d '\r')"
		if printf '%s\n' "$RCONF" | grep -qiE '^[[:space:]]*(pre-xfer|post-xfer|early)[[:space:]]+exec[[:space:]]*='; then
			MSG="Rejected rsyncd.conf: exec hook directives are disabled for security."
		else
			cat > /etc/nas200/rsyncd.conf <<EOF
RSYNCD_ENABLE=${RE:-0}
RSYNCD_PORT=${RP:-873}
RSYNCD_ALLOW="${RALLOW:-192.168.0.0/16 10.0.0.0/8 172.16.0.0/12}"
EOF
			[ -n "$RCONF" ] && printf '%s\n' "$RCONF" > /etc/rsyncd.conf
			if [ -n "$RALLOW" ] && [ -f /etc/rsyncd.conf ]; then
				if grep -q '^hosts allow' /etc/rsyncd.conf; then
					sed -i "s|^hosts allow.*|hosts allow = ${RALLOW}|" /etc/rsyncd.conf
				else
					sed -i "1i hosts allow = ${RALLOW}" /etc/rsyncd.conf
				fi
			fi
			/etc/init.d/S52rsyncd restart >/dev/null 2>&1 || true
			/usr/sbin/nas200-config save >/dev/null 2>&1 || true
			MSG="Rsync daemon configuration saved."
		fi
		;;

	save_ssh)
		SE="$(urldecode "$(get_param ssh_enable "$POST_DATA")" | tr -cd '01')"
		SP="$(urldecode "$(get_param ssh_port "$POST_DATA")" | tr -cd '0-9')"
		SR="$(urldecode "$(get_param ssh_root "$POST_DATA")" | tr -cd '01')"
		SPW="$(urldecode "$(get_param ssh_pw "$POST_DATA")" | tr -cd '01')"
		cat > /etc/nas200/ssh.conf <<EOF
SSH_ENABLE=${SE:-0}
SSH_PORT=${SP:-22}
SSH_ROOT_LOGIN=${SR:-0}
SSH_PASSWORD_AUTH=${SPW:-0}
EOF
		/usr/sbin/nas200-config save >/dev/null 2>&1 || true
		/etc/init.d/S50dropbear restart >/dev/null 2>&1 || true
		MSG="SSH/SCP/SFTP configuration updated."
		;;

	add_user)
		U="$(urldecode "$(get_param username "$POST_DATA")")"
		P="$(urldecode "$(get_param password "$POST_DATA")")"
		M="$(urldecode "$(get_param mode "$POST_DATA")")"
		H="$(urldecode "$(get_param homedir "$POST_DATA")")"
		MSG="$(/usr/sbin/nas200-users add "$U" "$P" "$M" "$H" 2>&1)"
		;;

	del_user)
		U="$(urldecode "$(get_param username "$POST_DATA")")"
		MSG="$(/usr/sbin/nas200-users del "$U" 2>&1)"
		;;

	add_ssh_key)
		U="$(urldecode "$(get_param key_user "$POST_DATA")")"
		K="$(urldecode "$(get_param pubkey "$POST_DATA")")"
		MSG="$(/usr/sbin/nas200-users addkey "$U" "$K" 2>&1)"
		;;

	del_ssh_key)
		U="$(urldecode "$(get_param key_user "$POST_DATA")" | tr -cd 'a-zA-Z0-9_-')"
		KL="$(urldecode "$(get_param key_line "$POST_DATA")" | tr -cd '0-9')"
		MSG="$(/usr/sbin/nas200-users delkey "${U:-root}" "$KL" 2>&1)"
		;;

	save_hardware)
		SF="$(urldecode "$(get_param smart_fan "$POST_DATA")" | tr -cd '01')"
		FOM="$(urldecode "$(get_param fan_off_min "$POST_DATA")" | tr -cd '0-9')"
		HSM="$(urldecode "$(get_param hdd_spindown "$POST_DATA")" | tr -cd '0-9')"
		DFP="$(urldecode "$(get_param disk_full_pct "$POST_DATA")" | tr -cd '0-9')"
		ZR="$(urldecode "$(get_param zram_enable "$POST_DATA")" | tr -cd '01')"
		WD="$(urldecode "$(get_param watchdog_enable "$POST_DATA")" | tr -cd '01')"
		cat > /etc/nas200/hardware.conf <<EOF
SMART_FAN=${SF:-1}
FAN_OFF_MINUTES=${FOM:-20}
HDD_SPINDOWN_MINUTES=${HSM:-30}
DISK_FULL_PERCENT=${DFP:-95}
ZRAM_ENABLE=${ZR:-1}
WATCHDOG_ENABLE=${WD:-1}
EOF
		/usr/sbin/nas200-storage spindown >/dev/null 2>&1 || true
		/usr/sbin/nas200-config save >/dev/null 2>&1 || true
		MSG="Hardware, fan, ZRAM & watchdog settings saved."
		;;

	save_health)
		HCE="$(urldecode "$(get_param health_enable "$POST_DATA")" | tr -cd '01')"
		ASMT="$(urldecode "$(get_param alert_smtp "$POST_DATA")" | tr -cd 'a-zA-Z0-9.:_-')"
		AFRM="$(urldecode "$(get_param alert_from "$POST_DATA")" | tr -cd 'a-zA-Z0-9.@_+-')"
		AEML="$(urldecode "$(get_param alert_email "$POST_DATA")" | tr -cd 'a-zA-Z0-9.@_+-')"
		cat > /etc/nas200/health.conf <<EOF
HEALTH_CHECK_ENABLE=${HCE:-1}
ALERT_SMTP="$ASMT"
ALERT_FROM="${AFRM:-nas200@local}"
ALERT_EMAIL="$AEML"
EOF
		/etc/init.d/S55nas200-daemons restart >/dev/null 2>&1 || true
		/usr/sbin/nas200-config save >/dev/null 2>&1 || true
		MSG="Health monitoring & alert settings saved."
		;;

	run_health)
		/usr/sbin/nas200-health >/dev/null 2>&1 || true
		MSG="Health check completed."
		;;

	test_alert_email)
		MSG="$(/usr/sbin/nas200-health test-email 2>&1)"
		;;

	hw_test)
		CMD="$(urldecode "$(get_param hw_cmd "$POST_DATA")" | tr -cd 'a-z0-9_')"
		/usr/bin/nas200-ctl "$CMD" >/dev/null 2>&1 || true
		MSG="Executed hardware command: $CMD"
		;;

	save_backup)
		BS="$(urldecode "$(get_param backup_src "$POST_DATA")" | tr -cd 'a-zA-Z0-9/_.-')"
		BD="$(urldecode "$(get_param backup_dst "$POST_DATA")" | tr -cd 'a-zA-Z0-9/_.-')"
		BDEL="$(urldecode "$(get_param backup_delete "$POST_DATA")" | tr -cd '01')"
		BCRON="$(urldecode "$(get_param backup_cron "$POST_DATA")" | tr -d '\r\n')"
		case "$BS:$BD" in *".."*) BS=""; BD="" ;; esac
		if [ -n "$BCRON" ] && ! printf '%s' "$BCRON" | grep -qE '^[0-9*/,-]+[[:space:]]+[0-9*/,-]+[[:space:]]+[0-9*/,-]+[[:space:]]+[0-9*/,-]+[[:space:]]+[0-9*/,-]+$'; then
			MSG="Invalid cron schedule format (expected 5 fields, e.g. '0 3 * * *')."
		else
			cat > /etc/nas200/backup.conf <<EOF
BACKUP_SRC="$BS"
BACKUP_DST="$BD"
BACKUP_DELETE=${BDEL:-0}
BACKUP_CRON="$BCRON"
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
		RDEV="$(urldecode "$(get_param dev "$POST_DATA")")"
		if valid_block_dev "$RDEV"; then
			MSG="$(/usr/sbin/nas200-storage raid-rebuild "$RDEV" 2>&1)"
		else
			MSG="Invalid replacement block device."
		fi
		;;

	raid_scrub)
		MSG="$(/usr/sbin/nas200-storage raid-scrub 2>&1)"
		;;

	create_folder)
		FBASE="$(urldecode "$(get_param folder_base "$POST_DATA")" | tr -cd 'a-zA-Z0-9/_-')"
		FNAME="$(urldecode "$(get_param folder_name "$POST_DATA")" | tr -cd 'a-zA-Z0-9_.-')"
		FOWN="$(urldecode "$(get_param folder_owner "$POST_DATA")" | tr -cd 'a-zA-Z0-9_-')"
		FMOD="$(urldecode "$(get_param folder_mode "$POST_DATA")" | tr -cd '0-7')"
		case "$FBASE" in /mnt/nas/raid|/mnt/nas/volume[1-9]) ;; *) FBASE="" ;; esac
		case "$FNAME" in ""|"."|".."|*".."*) FNAME="" ;; esac
		case "$FMOD" in 0700|0755|0770|0775|0777) ;; *) FMOD="0775" ;; esac
		[ -n "$FOWN" ] && grep -q "^${FOWN}:" /etc/passwd || FOWN="root"
		if [ -n "$FBASE" ] && [ -n "$FNAME" ] && mountpoint -q "$FBASE" 2>/dev/null; then
			FPATH="${FBASE}/${FNAME}"
			mkdir -p "$FPATH" && chown "${FOWN}:${FOWN}" "$FPATH" 2>/dev/null || chown "${FOWN}" "$FPATH" 2>/dev/null || true
			chmod "$FMOD" "$FPATH" 2>/dev/null || true
			MSG="Saved shared folder $FPATH (owner=$FOWN, mode=$FMOD)."
		else
			MSG="Invalid folder name or target volume is not mounted."
		fi
		;;

	del_folder)
		FDEL="$(urldecode "$(get_param folder_path "$POST_DATA")" | tr -cd 'a-zA-Z0-9/_.-')"
		case "$FDEL" in
			/mnt/nas/raid/*|/mnt/nas/volume[1-9]/*)
				case "$FDEL" in
					*".."*|*/.nas200.swap) MSG="Refused to remove protected path." ;;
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
		;;

	eject_usb)
		UPORT="$(urldecode "$(get_param usb_port "$POST_DATA")" | tr -cd '12')"
		MSG="$(/usr/sbin/nas200-storage eject-usb "${UPORT:-1}" 2>&1)"
		;;

	format_single)
		FDEV="$(urldecode "$(get_param dev "$POST_DATA")")"
		FFS="$(urldecode "$(get_param fstype "$POST_DATA")" | tr -cd 'a-z0-9')"
		if valid_block_dev "$FDEV"; then
			MSG="$(/usr/sbin/nas200-storage format-single "$FDEV" "$FFS" 2>&1)"
		else
			MSG="Invalid target block device."
		fi
		;;

	create_raid)
		RLVL="$(urldecode "$(get_param raid_level "$POST_DATA")" | tr -cd '01')"
		RFS="$(urldecode "$(get_param raid_fs "$POST_DATA")" | tr -cd 'a-z0-9')"
		MSG="$(/usr/sbin/nas200-storage create-raid "$RLVL" "$RFS" 2>&1)"
		;;

	check_disk)
		CDEV="$(urldecode "$(get_param dev "$POST_DATA")")"
		if valid_block_dev "$CDEV"; then
			MSG="$(/usr/sbin/nas200-storage check "$CDEV" 2>&1)"
		else
			MSG="Invalid block device."
		fi
		;;

	swap_on)
		SSZ="$(urldecode "$(get_param swap_mb "$POST_DATA")" | tr -cd '0-9')"
		MSG="$(/usr/sbin/nas200-storage swap-on "" "${SSZ:-256}" 2>&1)"
		;;

	swap_off)
		MSG="$(/usr/sbin/nas200-storage swap-off 2>&1)"
		;;

	smart_test)
		SDEV="$(urldecode "$(get_param dev "$POST_DATA")")"
		SMODE="$(urldecode "$(get_param mode "$POST_DATA")" | tr -cd 'a-z')"
		if valid_block_dev "$SDEV"; then
			MSG="$(/usr/sbin/nas200-storage smart-test "$SDEV" "${SMODE:-short}" 2>&1)"
		else
			MSG="Invalid block device."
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

printf "Content-Type: text/html; charset=utf-8\r\n"
printf "X-Frame-Options: DENY\r\n"
printf "X-Content-Type-Options: nosniff\r\n"
printf "Referrer-Policy: no-referrer\r\n"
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

nav_link() {
	CLS=""
	[ "$TAB" = "$1" ] && CLS=' class="active"'
	printf '<a href="/cgi-bin/nas200.cgi?tab=%s"%s>%s</a>\n' "$1" "$CLS" "$2"
}

bar_html() {
	LBL="$1"; SUB="$2"; PCT="$3"
	[ -z "$PCT" ] && PCT=0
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
<title>Linksys NAS200 &mdash; ${HOSTNAME}</title>
<link rel="stylesheet" href="/style.css">
</head>
<body>
<aside>
  <div class="brand">
    <h1>Linksys NAS200</h1>
    <div class="sub">${HOSTNAME} &bull; v${FIRMWARE_VERSION}</div>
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
    Linux ${KERNEL_VER} (i486SX)<br>
    Private LAN Only
  </div>
</aside>
<main>
  <div class="topbar">
    <div class="title">${PAGE_TITLE}</div>
    <div class="pills">
      <span class="pill info">LAN: ${CUR_IP:-unassigned}</span>
      <span class="pill $([ -n "$MDNS_UP" ] && echo ok)">${HOSTNAME}.local</span>
      <span class="pill $([ -n "$SSH_UP" ] && echo ok)">SSH/SFTP $([ -n "$SSH_UP" ] && echo ON || echo OFF)</span>
      <span class="pill $([ -n "$NFS_UP" ] && echo ok)">NFSv3 $([ -n "$NFS_UP" ] && echo ON || echo OFF)</span>
      <span class="pill $([ -n "$RSYNC_UP" ] && echo ok)">Rsyncd $([ -n "$RSYNC_UP" ] && echo ON || echo OFF)</span>
    </div>
  </div>
  <div class="wrap">
EOF

if [ -n "$MSG" ]; then
	printf '<div class="msg">%s</div>\n' "$(printf '%s' "$MSG" | html_escape)"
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
		printf '<div class="warn"><b>Health Alert (%s):</b> %s &nbsp;<form method="post" action="/cgi-bin/nas200.cgi?tab=status" style="display:inline"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="run_health"><button type="submit" class="secondary sm">Re-check</button></form></div>\n' \
			"$HEALTH_SEV" "$(printf '%s' "$HEALTH_TXT" | html_escape)"
	fi
	cat <<EOF
<div class="grid">
  <div class="card">
    <h2>System</h2>
    <div class="kv"><span>Hostname / mDNS</span><span>${HOSTNAME} &bull; <code>${HOSTNAME}.local</code></span></div>
    <div class="kv"><span>Firmware</span><span>${FIRMWARE_VERSION}</span></div>
    <div class="kv"><span>Kernel</span><span>Linux ${KERNEL_VER}</span></div>
    <div class="kv"><span>Time &amp; NTP</span><span>$(date) &nbsp;<span class="badge $([ "$NTP_SEV" = "SYNCED" ] && echo ok || echo off)">${NTP_SEV}</span></span></div>
    <div class="kv"><span>Uptime</span><span>${UPTIME_STR}</span></div>
    <div class="kv"><span>LAN IP / MAC</span><span>${CUR_CIDR:-none} &bull; ${CUR_MAC}</span></div>
    <div class="kv"><span>System Health</span><span><span class="badge $([ "$HEALTH_SEV" = "OK" ] && echo ok || echo off)">${HEALTH_SEV}</span> $(printf '%s' "$HEALTH_TXT" | html_escape)</span></div>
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
		echo '<p style="color:var(--muted);font-size:0.86rem">No NAS data volumes mounted yet. Visit <b>Storage &amp; RAID</b> to format or mount drives.</p>'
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
			"$d" "$bus" "$mod" "$sz" "$GTB" "$pt" "$fs" "$mnt" "$st" "${tmp:--}"
	done
	cat <<EOF
  </table>
  </div>
</div>
<div class="grid">
  <div class="card">
    <h2>Active Services (Private LAN)</h2>
    <div class="kv"><span>SSH / SCP / SFTP (Dropbear + gesftpserver)</span><span>$([ -n "$SSH_UP" ] && echo "<span class=\"badge ok\">Port ${SSH_PORT:-22}</span>" || echo '<span class="badge off">Stopped</span>')</span></div>
    <div class="kv"><span>NFSv3 Server (rpc.nfsd / mountd)</span><span>$([ -n "$NFS_UP" ] && echo '<span class="badge ok">Running</span>' || echo '<span class="badge off">Stopped</span>')</span></div>
    <div class="kv"><span>Rsync Daemon</span><span>$([ -n "$RSYNC_UP" ] && echo "<span class=\"badge ok\">Port ${RSYNCD_PORT:-873}</span>" || echo '<span class="badge off">Stopped</span>')</span></div>
    <div class="kv"><span>mDNS Zero-Conf (${HOSTNAME}.local)</span><span>$([ -n "$MDNS_UP" ] && echo '<span class="badge ok">Running</span>' || echo '<span class="badge off">Stopped</span>')</span></div>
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
		GTB=""
		[ "$gt2" = "yes" ] && GTB=' <span class="badge info">&gt;2TB</span>'
		printf '<tr><td><code>%s</code></td><td>%s</td><td>%s</td><td>%s%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s</td><td>' \
			"$d" "$bus" "$mod" "$sz" "$GTB" "$pt" "$fs" "$mnt" "$st" "${tmp:--}"
		if [ "$bus" = "SATA" ]; then
			printf '<form method="post" action="/cgi-bin/nas200.cgi?tab=storage" style="display:inline;margin:0"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="smart_test"><input type="hidden" name="dev" value="%s"><input type="hidden" name="mode" value="short"><button type="submit" class="secondary sm">Short</button></form> ' "$d"
			printf '<form method="post" action="/cgi-bin/nas200.cgi?tab=storage" style="display:inline;margin:0"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="smart_test"><input type="hidden" name="dev" value="%s"><input type="hidden" name="mode" value="long"><button type="submit" class="secondary sm">Long</button></form>' "$d"
		else
			printf '&mdash;'
		fi
		printf '</td></tr>\n'
	done
	cat <<EOF
  </table>
  </div>
  <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" style="display:inline">
    <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="storage_remount">
    <button type="submit">Rescan &amp; Mount All</button>
  </form>
  <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" style="display:inline">
    <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="standby_now">
    <button type="submit" class="secondary">Spin Down Drives Now</button>
  </form>
  <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" style="display:inline">
    <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="eject_usb"><input type="hidden" name="usb_port" value="1">
    <button type="submit" class="secondary">Eject USB 1</button>
  </form>
  <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" style="display:inline">
    <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="eject_usb"><input type="hidden" name="usb_port" value="2">
    <button type="submit" class="secondary">Eject USB 2</button>
  </form>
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
		printf '<option value="%s">%s (%s &bull; %s &bull; %s)</option>\n' "$d" "$d" "$bus" "$mod" "$sz"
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
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" style="display:inline">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="swap_on"><input type="hidden" name="swap_mb" value="256">
      <button type="submit">Enable 256 MiB Swapfile</button>
    </form>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" style="display:inline">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="swap_off">
      <button type="submit" class="secondary">Disable Swapfile</button>
    </form>
  </div>
  <div class="card">
    <h2>Filesystem Check &amp; Repair</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="check_disk">
      <label>Partition or RAID Device (e.g. /dev/sda1, /dev/md0)</label>
      <input type="text" name="dev" value="/dev/sda1">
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
          <input type="text" name="folder_name" required>
        </div>
      </div>
      <div class="row">
        <div>
          <label>Owner</label>
          <select name="folder_owner">
EOF
	/usr/sbin/nas200-users list | while IFS=: read -r u _ _ _; do
		printf '<option value="%s">%s</option>\n' "$u" "$u"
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
    <div class="tbl-scroll" style="margin-top:0.8rem">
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
			printf '<tr><td><code>%s</code></td><td>%s</td><td><code>%s</code></td><td>%s</td><td><form method="post" action="/cgi-bin/nas200.cgi?tab=storage" style="margin:0"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="del_folder"><input type="hidden" name="folder_path" value="%s"><button type="submit" class="danger sm">Remove Empty</button></form></td></tr>\n' \
				"$dir" "$OWN" "$MOD" "${DSZ:--}" "$dir"
		done
	done
	cat <<EOF
    </table>
    </div>
  </div>
  <div class="card">
    <h2>RAID-1 Maintenance &amp; Recovery</h2>
    <pre>$(cat /proc/mdstat 2>/dev/null | html_escape)</pre>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" onsubmit="return confirm('Partition replacement drive and add it to /dev/md0?')">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="raid_rebuild">
      <label>Add Replacement SATA Drive to Degraded RAID-1 (/dev/md0)</label>
      <select name="dev">
        <option value="/dev/sda">/dev/sda (Bay 1)</option>
        <option value="/dev/sdb">/dev/sdb (Bay 2)</option>
      </select>
      <button type="submit" class="secondary">Rebuild / Add Replacement Drive</button>
    </form>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=storage" style="display:inline">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="raid_scrub">
      <button type="submit" class="secondary">Run RAID-1 Integrity Scrub</button>
    </form>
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
      <input type="number" min="1" max="4" name="nfs_threads" value="${NFS_THREADS:-2}">
      <button type="submit">Save &amp; Restart NFSv3</button>
    </form>
  </div>
  <div class="card">
    <h2>Add NFSv3 Export</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=nfs">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="add_nfs_export">
      <label>Directory Path</label>
      <input type="text" name="exp_path" value="/mnt/nas/volume1" required>
      <label>Allowed Private Subnet / Client IP</label>
      <input type="text" name="exp_subnet" value="192.168.0.0/16" required>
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
		ep="$(printf '%s' "$rule" | awk '{print $1}')"
		host_hint="${CUR_IP:-${HOSTNAME}.local}"
		printf '<tr><td><code>%s</code></td><td><code>mount -t nfs -o vers=3 %s:%s /mnt</code><br><small style="color:var(--muted)">fstab: <code>%s:%s /mnt nfs vers=3,_netdev 0 0</code></small></td><td>' \
			"$(printf '%s' "$rule" | html_escape)" "$host_hint" "$ep" "$host_hint" "$ep"
		printf '<form method="post" action="/cgi-bin/nas200.cgi?tab=nfs" style="margin:0"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="del_nfs_export"><input type="hidden" name="line_no" value="%s"><button type="submit" class="danger sm">Delete</button></form></td></tr>\n' "$lno"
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
	cat <<EOF
<div class="grid">
  <div class="card">
    <h2>Rsync Daemon (LAN Backup Server)</h2>
    <div class="note">Fastest LAN transfer (no SSH crypto or delta hashing): <code>rsync -aW --inplace /data/ rsync://${CUR_IP:-<nas-ip>}:${RSYNCD_PORT:-873}/volume1/</code><br>Over SSH: <code>rsync -aW -e ssh /data/ root@${CUR_IP:-<nas-ip>}:/mnt/nas/volume1/</code></div>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=backup">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_rsyncd">
      <div class="row">
        <div>
          <label>Rsync Daemon</label>
          <select name="rsyncd_enable"><option value="1" ${RE1}>Enabled</option><option value="0" ${RE0}>Disabled (SSH rsync still works)</option></select>
        </div>
        <div>
          <label>Port</label>
          <input type="number" name="rsyncd_port" value="${RSYNCD_PORT:-873}">
        </div>
      </div>
      <label>Allowed LAN Subnets (<code>hosts allow</code>, space-separated CIDRs)</label>
      <input type="text" name="rsyncd_allow" value="${RALLOW_CUR}">
      <label><code>/etc/rsyncd.conf</code> (Modules &amp; Advanced Options)</label>
      <textarea name="rsyncd_conf" rows="9">${RCONF_ESC}</textarea>
      <button type="submit">Save &amp; Restart Rsyncd</button>
    </form>
  </div>
  <div class="card">
    <h2>One-Touch &amp; Scheduled Local Backup</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=backup">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_backup">
      <label>Source Directory</label>
      <input type="text" name="backup_src" value="${BACKUP_SRC}">
      <label>Destination Directory</label>
      <input type="text" name="backup_dst" value="${BACKUP_DST}">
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
      <input type="text" id="bcron" name="backup_cron" value="${BACKUP_CRON}">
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
	cat <<EOF
<div class="note">Connect from your private LAN: <code>sftp -P ${SSH_PORT:-22} user@${CUR_IP:-<nas-ip>}</code> or <code>scp -P ${SSH_PORT:-22} file user@${CUR_IP:-<nas-ip>}:/mnt/nas/volume1/</code>. TCP port forwarding is disabled.</div>
<div class="grid">
  <div class="card">
    <h2>SSH / SCP / SFTP Server (Dropbear)</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=users">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_ssh">
      <label>SSH/SFTP Service</label>
      <select name="ssh_enable"><option value="1" ${SE1}>Enabled</option><option value="0" ${SE0}>Disabled</option></select>
      <label>SSH Port</label>
      <input type="number" name="ssh_port" value="${SSH_PORT:-22}">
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
      <input type="text" name="username" required>
      <label>Password</label>
      <input type="password" name="password" required>
      <label>Access Type</label>
      <select name="mode"><option value="sftp">SFTP / SCP Only (Restricted)</option><option value="shell">Full SSH Shell + SFTP/SCP + Rsync</option></select>
      <label>Home / Data Directory</label>
      <input type="text" name="homedir" value="/mnt/nas">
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
		printf '<tr><td><b>%s</b></td><td>%s</td><td><code>%s</code></td><td><code>%s</code></td><td>' "$u" "$uid" "$h" "$sh"
		if [ "$u" != "root" ]; then
			printf '<form method="post" action="/cgi-bin/nas200.cgi?tab=users" style="margin:0"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="del_user"><input type="hidden" name="username" value="%s"><button type="submit" class="danger sm">Delete</button></form>' "$u"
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
		printf '<option value="%s">%s</option>\n' "$u" "$u"
	done
	cat <<EOF
      </select>
      <label>New Password</label>
      <input type="password" name="root_pass" required>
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
		printf '<option value="%s">%s</option>\n' "$u" "$u"
	done
	cat <<EOF
      </select>
      <label>SSH Public Key (ssh-ed25519 / ssh-rsa ...)</label>
      <textarea name="pubkey" rows="3" required></textarea>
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
		/usr/sbin/nas200-users listkeys "$u" | while IFS='|' read -r klno ktxt; do
			[ -z "$klno" ] && continue
			kshort="$(printf '%s' "$ktxt" | awk '{print $1 " " substr($2,1,24) "... " $3}' | html_escape)"
			printf '<tr><td><b>%s</b></td><td>%s</td><td><code>%s</code></td><td><form method="post" action="/cgi-bin/nas200.cgi?tab=users" style="margin:0"><input type="hidden" name="csrf" value="'"$CSRF_TOKEN"'"><input type="hidden" name="action" value="del_ssh_key"><input type="hidden" name="key_user" value="%s"><input type="hidden" name="key_line" value="%s"><button type="submit" class="danger sm">Delete</button></form></td></tr>\n' \
				"$u" "$klno" "$kshort" "$u" "$klno"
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
      <input type="text" name="net_ip" value="${NET_IP}">
      <label>Subnet Mask</label>
      <input type="text" name="net_mask" value="${NET_MASK}">
      <label>Default Gateway</label>
      <input type="text" name="net_gw" value="${NET_GW}">
      <label>DNS Server(s)</label>
      <input type="text" name="net_dns" value="${NET_DNS}">
      <label>mDNS Zero-Conf Discovery (<code>${HOSTNAME}.local</code>)</label>
      <select name="mdns_enable"><option value="1" ${MD1}>Enabled</option><option value="0" ${MD0}>Disabled</option></select>
      <button type="submit">Save &amp; Apply Network</button>
    </form>
  </div>
  <div class="card">
    <h2>Live Interface &amp; Link Status</h2>
    <div class="kv"><span>NIC Link (eth0)</span><span><span class="badge $([ "$NIC_STATE" = "up" ] && echo ok || echo off)">${NIC_LINK}</span></span></div>
    <div class="kv"><span>MAC Address</span><span><code>${CUR_MAC}</code></span></div>
    <div class="kv"><span>mDNS Address</span><span><code>${HOSTNAME}.local</code></span></div>
    <div class="note" style="margin-top:0.8rem">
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
      <input type="text" name="hostname" value="${HOSTNAME}">
      <label>POSIX Timezone (e.g. UTC0, EST5EDT, PST8PDT)</label>
      <input type="text" name="tz" value="${TZ}">
      <label>NTP Time Sync</label>
      <select name="ntp_enable"><option value="1" ${SEL_NTP1}>Enabled</option><option value="0" ${SEL_NTP0}>Disabled</option></select>
      <label>NTP Server(s) (space-separated; DHCP option 42 is also used automatically)</label>
      <input type="text" name="ntp_server" value="${NTP_SERVER}">
      <label>Web UI Port</label>
      <input type="number" name="web_port" value="${WEB_PORT}">
      <button type="submit">Save System Settings</button>
    </form>
    <div class="kv" style="margin-top:0.6rem"><span>NTP Status</span><span><span class="badge $([ "$NTP_SEV" = "SYNCED" ] && echo ok || echo off)">${NTP_SEV}</span> $(printf '%s' "$NTP_TXT" | html_escape)</span></div>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system" style="display:inline">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="sync_ntp">
      <button type="submit" class="secondary">Sync Time Now</button>
    </form>
    <hr style="border:0;border-top:1px solid var(--border);margin:0.8rem 0">
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="set_time">
      <label>Manual UTC Clock Set (for air-gapped LANs without NTP)</label>
      <input type="text" id="mtime" name="manual_time" value="$(date -u '+%Y-%m-%d %H:%M:%S')" required>
      <button type="submit" class="secondary">Set Clock &amp; RTC</button>
      <button type="button" class="secondary" onclick="var d=new Date(),p=function(n){return (n<10?'0':'')+n};document.getElementById('mtime').value=d.getUTCFullYear()+'-'+p(d.getUTCMonth()+1)+'-'+p(d.getUTCDate())+' '+p(d.getUTCHours())+':'+p(d.getUTCMinutes())+':'+p(d.getUTCSeconds())">Use Browser UTC Time</button>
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
          <input type="number" name="fan_off_min" value="${FAN_OFF_MINUTES:-20}">
        </div>
        <div>
          <label>HDD Spindown (min, 0=off)</label>
          <input type="number" name="hdd_spindown" value="${HDD_SPINDOWN_MINUTES:-30}">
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
      <input type="number" name="disk_full_pct" value="${DISK_FULL_PERCENT:-95}">
      <button type="submit">Save Hardware Settings</button>
    </form>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system" style="display:inline"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="hw_test"><input type="hidden" name="hw_cmd" value="beep"><button type="submit" class="secondary">Beep</button></form>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system" style="display:inline"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="hw_test"><input type="hidden" name="hw_cmd" value="fan_on"><button type="submit" class="secondary">Fan On</button></form>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system" style="display:inline"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="hw_test"><input type="hidden" name="hw_cmd" value="fan_off"><button type="submit" class="secondary">Fan Off</button></form>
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
      <input type="text" name="alert_smtp" value="${ALERT_SMTP}">
      <div class="row">
        <div>
          <label>From Address</label>
          <input type="text" name="alert_from" value="${ALERT_FROM:-nas200@local}">
        </div>
        <div>
          <label>Alert Recipient Email</label>
          <input type="text" name="alert_email" value="${ALERT_EMAIL}">
        </div>
      </div>
      <button type="submit">Save Health Alert Settings</button>
    </form>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system" style="display:inline">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="test_alert_email">
      <button type="submit" class="secondary">Send Test Email</button>
    </form>
  </div>
  <div class="card">
    <h2>Admin Password, Config Backup &amp; Restore</h2>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system">
      <input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="save_admin_pass">
      <label>New Web UI Password (user "admin")</label>
      <input type="password" name="admin_pass" required>
      <button type="submit">Change Admin Password</button>
    </form>
    <hr style="border:0;border-top:1px solid var(--border);margin:0.8rem 0">
    <p><a class="btn" href="/cgi-bin/nas200.cgi?tab=export_cfg">Download Config (.tar.gz)</a></p>
    <form method="post" action="/cgi-bin/restore.cgi" enctype="multipart/form-data" onsubmit="return confirm('Restore uploaded configuration archive and save to flash?')">
      <label>Restore Config Backup (.tar.gz)</label>
      <input type="file" name="config" accept=".gz,.tgz" required>
      <button type="submit" class="secondary">Upload &amp; Restore Config</button>
    </form>
    <hr style="border:0;border-top:1px solid var(--border);margin:0.8rem 0">
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system" style="display:inline"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="reboot"><button type="submit" class="secondary">Reboot</button></form>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system" style="display:inline"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="poweroff"><button type="submit" class="danger">Power Off</button></form>
    <form method="post" action="/cgi-bin/nas200.cgi?tab=system" style="display:inline" onsubmit="return confirm('Restore factory defaults and reboot?')"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="factory_reset"><button type="submit" class="danger">Factory Reset</button></form>
  </div>
</div>
EOF
	;;

logs)
	cat <<EOF
<div class="card">
  <h2>Latest Health Monitor Report <form method="post" action="/cgi-bin/nas200.cgi?tab=logs" style="display:inline;float:right"><input type="hidden" name="csrf" value="${CSRF_TOKEN}"><input type="hidden" name="action" value="run_health"><button type="submit" class="secondary sm">Run Health Check Now</button></form></h2>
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
  <form method="post" action="/cgi-bin/upgrade.cgi" enctype="multipart/form-data" onsubmit="return confirm('Verify and flash uploaded firmware image? Do not unplug power.')">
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
