/*
 * Automatically generated C config: don't edit
 */

/*
 * Base Features
 */
#undef __CONFIG_FIREWALL__
#define __CONFIG_NVRAM__ 1
#define __CONFIG_SHARED__ 1
#define __CONFIG_BUSYBOX__ 1
#define __CONFIG_BUSYBOX_CONFIG__ "router"
#undef __CONFIG_WLCONF__
#undef __CONFIG_BRIDGE__
#define __CONFIG_HTTPD__ 1
#undef __CONFIG_WWW__
#undef __CONFIG_IPTABLES__
#undef __CONFIG_LIBIPT__
#define __CONFIG_GLIBC__ 1
#undef __CONFIG_UCLIBC__
#define __CONFIG_LIBOPT__ 1

/*
 * Options
 */
#define __CONFIG_VENDOR__ "broadcom"
#define __CONFIG_UDHCPD__ 1
#undef __CONFIG_PPP__
#undef __CONFIG_NAS__
#define __CONFIG_NTP__ 1
#undef __CONFIG_DNSMASQ__
#define __CONFIG_UTILS__ 1
#define __CONFIG_TCP_WRAPPER__ 1
#define __CONFIG_PORTMAP__ 1
#undef __CONFIG_NFS__
#define __CONFIG_POPT__ 1
#undef __CONFIG_RAID__
#define __CONFIG_SAMBA__ 1
#undef __CONFIG_BUILDINFO__
#undef __CONFIG_SMART__
#undef __CONFIG_IPROUTE2__
#undef __CONFIG_MISCIOCLI__
#define __CONFIG_USER_GROUP__ 1
#define __CONFIG_ARCHIVE__ 1
#define __CONFIG_REISERFSPROGS__ 1
#undef __CONFIG_SMTPCLIENT__
#define __CONFIG_HDPARM__ 1
#define __CONFIG_PRINTSERVER__ 1
#define __CONFIG_SECSRL__ 1
#define __CONFIG_WIPEDISKS__ 1
#define __CONFIG_ATTR__ 1
#define __CONFIG_ACL__ 1
#define __CONFIG_GMP__ 1
#define __CONFIG_SEUTIL__ 1
#define __CONFIG_USER_NOTE__ 1
#define __CONFIG_SENSORD__ 1
#undef __CONFIG_UTELNETD__
#undef __CONFIG_WEBHOOKS__
#undef __CONFIG_COREWEBHOOKS__
#undef __CONFIG_NETWEBHOOKS__
#undef __CONFIG_DISKWEBHOOKS__
#undef __CONFIG_WINNET__
#undef __CONFIG_PRINTWEBHOOKS__
#undef __CONFIG_MKDOSFS__
#undef __CONFIG_MTOOLS__
#undef __CONFIG_DOSFSTOOLS__
#undef __CONFIG_PIVOT_ROOT__
#undef __CONFIG_RESPART__
#undef __CONFIG_DISKTESTWAIT__
#define __CONFIG_DISCONNECT_DISK__ 1
#undef __CONFIG_SAMPLEHOOKS__
#define __CONFIG_MFGTEST_ROOT__ 1
#undef __CONFIG_RUNWEBHOOKS__
#define __CONFIG_SOFT_POWER_WAITER__ 1
#define __CONFIG_TRANSLATION__ 1
#define __CONFIG_TRANSLATION_DATABASE__ 1
#define __CONFIG_TIMEZONES__ 1

/*
 * Additional C libraries
 */
#define __CONFIG_LIBCRYPT__ 1
#define __CONFIG_LIBDL__ 1
#undef __CONFIG_LIBM__
#define __CONFIG_LIBNSL__ 1
#undef __CONFIG_LIBPTHREAD__
#define __CONFIG_LIBRESOLV__ 1
#define __CONFIG_LIBDNS__ 1
#define __CONFIG_LIBNSS_FILES__ 1
#undef __CONFIG_LIBUTIL__

/*
 * Environment
 */
#define __PLATFORM__ "mipsel"
#define __LINUXDIR__ "$(SRCBASE)/linux/linux"
#define __LIBDIR__ "$(TOOLCHAIN)/lib"
#define __USRLIBDIR__ "$(TOOLCHAIN)/usr/lib"
