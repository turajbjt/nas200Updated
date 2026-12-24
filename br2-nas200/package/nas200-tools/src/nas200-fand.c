/*
 * nas200-fand: Smart fan, disk LED, and disk-full alert daemon for Linksys NAS200
 * Replaces Linksys CheckHDDPower + CheckDiskFull + CheckHDDDrive
 */
#include <dirent.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <syslog.h>
#include <unistd.h>

static volatile sig_atomic_t running = 1;

static void handle_sig(int sig)
{
	(void)sig;
	running = 0;
}

static int read_conf_int(const char *key, int defval)
{
	FILE *f = fopen("/etc/nas200/hardware.conf", "r");
	char line[128];
	size_t klen = strlen(key);
	int val = defval;

	if (!f)
		return defval;
	while (fgets(line, sizeof(line), f)) {
		if (strncmp(line, key, klen) == 0 && line[klen] == '=') {
			val = atoi(line + klen + 1);
			break;
		}
	}
	fclose(f);
	return val;
}

static int file_exists(const char *path)
{
	struct stat st;
	return stat(path, &st) == 0;
}

static int disk_is_active(const char *dev)
{
	char cmd[128], buf[128];
	FILE *p;
	int active = 0;

	if (!file_exists(dev))
		return 0;
	snprintf(cmd, sizeof(cmd), "/sbin/hdparm -C %s 2>/dev/null", dev);
	p = popen(cmd, "r");
	if (!p)
		return 1;
	while (fgets(buf, sizeof(buf), p)) {
		if (strstr(buf, "active") != NULL)
			active = 1;
	}
	pclose(p);
	return active;
}

static int check_disk_full(int threshold_pct)
{
	FILE *f;
	char line[256], dev[64], mnt[128];
	int full = 0;

	if (threshold_pct <= 0 || threshold_pct > 100)
		return 0;

	f = fopen("/proc/mounts", "r");
	if (!f)
		return 0;
	while (fgets(line, sizeof(line), f)) {
		struct statvfs st;
		if (sscanf(line, "%63s %127s", dev, mnt) != 2)
			continue;
		if (strncmp(mnt, "/mnt/nas/", 9) != 0)
			continue;
		if (statvfs(mnt, &st) == 0 && st.f_blocks > 0) {
			unsigned long long used = st.f_blocks - st.f_bfree;
			int pct = (int)((used * 100ULL) / st.f_blocks);
			if (pct >= threshold_pct)
				full = 1;
		}
	}
	fclose(f);
	return full;
}

static void ctl(const char *arg)
{
	char cmd[96];
	snprintf(cmd, sizeof(cmd), "/usr/bin/nas200-ctl %s >/dev/null 2>&1", arg);
	(void)system(cmd);
}

int main(void)
{
	int idle_minutes = 0;
	int fan_state = 1;

	openlog("nas200-fand", LOG_PID, LOG_DAEMON);
	signal(SIGTERM, handle_sig);
	signal(SIGINT, handle_sig);

	ctl("fan_on");

	while (running) {
		int smart_fan = read_conf_int("SMART_FAN", 1);
		int fan_off_min = read_conf_int("FAN_OFF_MINUTES", 20);
		int full_pct = read_conf_int("DISK_FULL_PERCENT", 95);
		int d1 = file_exists("/dev/sda");
		int d2 = file_exists("/dev/sdb");
		int active = 0;

		ctl(d1 ? "disk1_on" : "disk1_off");
		ctl(d2 ? "disk2_on" : "disk2_off");
		ctl(check_disk_full(full_pct) ? "diskfull" : "nodiskfull");

		if (!smart_fan || fan_off_min <= 0) {
			if (!fan_state) {
				ctl("fan_on");
				fan_state = 1;
			}
			idle_minutes = 0;
		} else {
			if (d1 && disk_is_active("/dev/sda"))
				active = 1;
			if (d2 && disk_is_active("/dev/sdb"))
				active = 1;

			if (active) {
				idle_minutes = 0;
				if (!fan_state) {
					syslog(LOG_INFO, "Disk activity detected: fan ON");
					ctl("fan_on");
					fan_state = 1;
				}
			} else {
				idle_minutes++;
				if (fan_state && idle_minutes >= fan_off_min) {
					syslog(LOG_INFO, "Disks idle for %d min: fan OFF", idle_minutes);
					ctl("fan_off");
					fan_state = 0;
				}
			}
		}

		for (int s = 0; s < 60 && running; s++)
			sleep(1);
	}

	closelog();
	return 0;
}
