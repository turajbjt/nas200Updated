/*
 * nas200-restore-cgi: Streaming binary-safe multipart/form-data config restore CGI
 * Receives a .tar.gz backup (<= 128 KiB), validates & imports via /usr/sbin/nas200-config import.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define MAX_UPLOAD (140 * 1024)
#define OUT_PATH   "/tmp/cfg-restore.tgz"

static void html_header(void)
{
	printf("Content-Type: text/html; charset=utf-8\r\n"
	       "X-Frame-Options: DENY\r\n"
	       "X-Content-Type-Options: nosniff\r\n"
	       "Referrer-Policy: no-referrer\r\n"
	       "Cache-Control: no-store\r\n\r\n");
	printf("<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
	       "<title>NAS200 Config Restore</title>"
	       "<link rel=\"stylesheet\" href=\"/style.css\"></head><body>"
	       "<div class=\"wrap\"><h1>Configuration Restore</h1><div class=\"card\"><pre>");
}

static int check_same_origin(void)
{
	const char *host = getenv("HTTP_HOST");
	const char *orig = getenv("HTTP_ORIGIN");
	const char *ref  = getenv("HTTP_REFERER");
	const char *src  = (orig && *orig) ? orig : ref;
	if (!src || !*src || !host || !*host)
		return 1;
	const char *p = strstr(src, "://");
	if (!p)
		return 0;
	p += 3;
	size_t hlen = strlen(host);
	return (strncmp(p, host, hlen) == 0 && (p[hlen] == '\0' || p[hlen] == '/'));
}

static void html_footer(void)
{
	printf("</pre><p><a class=\"btn\" href=\"/cgi-bin/nas200.cgi?tab=system\">Back to System</a></p>"
	       "</div></div></body></html>\n");
}

static void *memmem_local(const void *haystack, size_t hlen, const void *needle, size_t nlen)
{
	const unsigned char *h = haystack;
	size_t i;
	if (nlen == 0 || hlen < nlen)
		return NULL;
	for (i = 0; i <= hlen - nlen; i++) {
		if (memcmp(h + i, needle, nlen) == 0)
			return (void *)(h + i);
	}
	return NULL;
}

int main(void)
{
	const char *ctype = getenv("CONTENT_TYPE");
	const char *clen_s = getenv("CONTENT_LENGTH");
	long clen, remaining;
	const char *bpos;
	char boundary[160];
	size_t blen, have = 0, written = 0;
	unsigned char buf[16384];
	int in_body = 0, found_end = 0;
	FILE *out = NULL;

	umask(0077);
	html_header();

	if (!check_same_origin()) {
		printf("ERROR: Cross-origin upload rejected (CSRF protection).\n");
		html_footer();
		return 0;
	}

	if (!ctype || !clen_s) {
		printf("ERROR: Missing Content-Type or Content-Length.\n");
		html_footer();
		return 0;
	}
	clen = strtol(clen_s, NULL, 10);
	if (clen <= 0 || clen > MAX_UPLOAD) {
		printf("ERROR: Config backup too large (%ld bytes, max 128 KiB).\n", clen);
		html_footer();
		return 0;
	}

	bpos = strstr(ctype, "boundary=");
	if (!bpos) {
		printf("ERROR: Expected multipart/form-data upload.\n");
		html_footer();
		return 0;
	}
	bpos += 9;
	if (*bpos == '"')
		bpos++;
	snprintf(boundary, sizeof(boundary), "\r\n--%.140s", bpos);
	{
		char *sc = strpbrk(boundary + 4, "; \r\n\"");
		if (sc)
			*sc = '\0';
	}
	blen = strlen(boundary);

	out = fopen(OUT_PATH, "wb");
	if (!out) {
		printf("ERROR: Cannot create temporary file.\n");
		html_footer();
		return 0;
	}

	remaining = clen;
	while (remaining > 0 || have > 0) {
		if (remaining > 0 && have < sizeof(buf)) {
			size_t to_read = sizeof(buf) - have;
			if ((long)to_read > remaining)
				to_read = (size_t)remaining;
			size_t n = fread(buf + have, 1, to_read, stdin);
			if (n == 0)
				break;
			have += n;
			remaining -= (long)n;
		}
		if (!in_body) {
			unsigned char *hdr_end = memmem_local(buf, have, "\r\n\r\n", 4);
			if (!hdr_end) {
				if (have == sizeof(buf)) {
					printf("ERROR: Multipart header too large.\n");
					fclose(out);
					unlink(OUT_PATH);
					html_footer();
					return 0;
				}
				continue;
			}
			size_t skip = (size_t)((hdr_end + 4) - buf);
			memmove(buf, buf + skip, have - skip);
			have -= skip;
			in_body = 1;
		}
		unsigned char *end_mark = memmem_local(buf, have, boundary, blen);
		if (end_mark) {
			size_t chunk = (size_t)(end_mark - buf);
			if (chunk > 0) {
				fwrite(buf, 1, chunk, out);
				written += chunk;
			}
			found_end = 1;
			break;
		}
		if (have > blen) {
			size_t safe = have - blen;
			fwrite(buf, 1, safe, out);
			written += safe;
			memmove(buf, buf + safe, blen);
			have = blen;
		} else if (remaining == 0) {
			break;
		}
	}
	fclose(out);

	if (!found_end || written == 0) {
		printf("ERROR: Incomplete upload (%zu bytes received).\n", written);
		unlink(OUT_PATH);
		html_footer();
		return 0;
	}

	printf("Uploaded %zu bytes. Validating & restoring configuration...\n", written);
	fflush(stdout);

	FILE *p = popen("/usr/sbin/nas200-config import /tmp/cfg-restore.tgz 2>&1", "r");
	int rc = 1;
	if (p) {
		char line[256];
		while (fgets(line, sizeof(line), p))
			fputs(line, stdout);
		rc = pclose(p);
	}
	unlink(OUT_PATH);

	if (rc == 0)
		printf("\nConfiguration restored and saved to flash. Reboot recommended to apply all settings.\n");
	else
		printf("\nRestore FAILED (rc=%d). Existing configuration was not overwritten.\n", rc);

	html_footer();
	return 0;
}
