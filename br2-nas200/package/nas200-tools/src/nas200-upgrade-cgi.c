/*
 * nas200-upgrade-cgi: Streaming binary-safe multipart/form-data firmware upload CGI
 * Extracts uploaded 8 MiB .bin into /tmp/firmware.bin using constant memory,
 * verifies it with /usr/sbin/nas200-upgrade, and flashes on confirmation.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define MAX_UPLOAD (9 * 1024 * 1024)
#define OUT_PATH   "/tmp/firmware.bin"
#define CSRF_PATH  "/var/run/nas200-csrf.token"

static void html_header(void)
{
	printf("Content-Type: text/html; charset=utf-8\r\n"
	       "X-Frame-Options: DENY\r\n"
	       "X-Content-Type-Options: nosniff\r\n"
	       "Referrer-Policy: no-referrer\r\n"
	       "Content-Security-Policy: default-src 'self'; style-src 'self'; form-action 'self'; frame-ancestors 'none'\r\n"
	       "Cache-Control: no-store\r\n\r\n");
	printf("<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
	       "<title>NAS200 Firmware Upgrade</title>"
	       "<link rel=\"stylesheet\" href=\"/style.css\"></head><body>"
	       "<div class=\"wrap\"><h1>Firmware Upgrade</h1><div class=\"card\"><pre>");
}

static void fputs_html_escaped(const char *s, FILE *fp)
{
	for (; *s; s++) {
		switch (*s) {
		case '&': fputs("&amp;", fp); break;
		case '<': fputs("&lt;", fp); break;
		case '>': fputs("&gt;", fp); break;
		case '"': fputs("&quot;", fp); break;
		case '\'': fputs("&#39;", fp); break;
		default: fputc(*s, fp); break;
		}
	}
}

static int check_csrf_token(void)
{
	const char *qs = getenv("QUERY_STRING");
	char expected[64] = {0};
	char got[64] = {0};
	FILE *f = fopen(CSRF_PATH, "r");
	if (!f || !qs) {
		if (f) fclose(f);
		return 0;
	}
	if (!fgets(expected, sizeof(expected), f)) {
		fclose(f);
		return 0;
	}
	fclose(f);
	size_t elen = strcspn(expected, "\r\n");
	expected[elen] = '\0';
	if (elen != 32)
		return 0;

	const char *p = qs;
	while (*p) {
		if (strncmp(p, "csrf=", 5) == 0) {
			p += 5;
			size_t i = 0;
			while (p[i] && p[i] != '&' && i + 1 < sizeof(got)) {
				got[i] = p[i];
				i++;
			}
			got[i] = '\0';
			break;
		}
		p = strchr(p, '&');
		if (!p) break;
		p++;
	}
	if (strlen(got) != elen)
		return 0;
	unsigned char diff = 0;
	for (size_t i = 0; i < elen; i++)
		diff |= (unsigned char)(expected[i] ^ got[i]);
	return diff == 0;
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
	printf("</pre><p><a class=\"btn\" href=\"/cgi-bin/nas200.cgi?tab=upgrade\">Back to Upgrade</a></p>"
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
	long clen;
	const char *bpos;
	char boundary[160];
	size_t blen;
	unsigned char buf[16384];
	size_t have = 0;
	long remaining;
	int in_body = 0;
	FILE *out = NULL;
	size_t written = 0;
	int found_end = 0;

	umask(0077);
	html_header();

	const char *method = getenv("REQUEST_METHOD");
	if (!method || strcmp(method, "POST") != 0) {
		printf("ERROR: POST method required.\n");
		html_footer();
		return 0;
	}

	if (!check_same_origin() || !check_csrf_token()) {
		printf("ERROR: Security check failed (invalid CSRF token or cross-origin upload).\n");
		html_footer();
		return 0;
	}

	if (!ctype || !clen_s || !*clen_s) {
		printf("ERROR: Missing Content-Type or Content-Length.\n");
		html_footer();
		return 0;
	}
	{
		char *endptr = NULL;
		clen = strtol(clen_s, &endptr, 10);
		if (!endptr || *endptr != '\0' || clen <= 0 || clen > MAX_UPLOAD) {
			printf("ERROR: Upload size out of range.\n");
			html_footer();
			return 0;
		}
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
	if (blen <= 4) {
		printf("ERROR: Invalid multipart boundary.\n");
		html_footer();
		return 0;
	}

	out = fopen(OUT_PATH, "wb");
	if (!out) {
		printf("ERROR: Cannot create %s.\n", OUT_PATH);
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

	printf("Uploaded %zu bytes. Verifying firmware image...\n", written);
	fflush(stdout);

	FILE *p = popen("/usr/sbin/nas200-upgrade /tmp/firmware.bin verify 2>&1", "r");
	if (p) {
		char line[256];
		while (fgets(line, sizeof(line), p))
			fputs_html_escaped(line, stdout);
		int rc = pclose(p);
		if (rc != 0) {
			printf("\nVerification FAILED. Flash was NOT modified.\n");
			unlink(OUT_PATH);
			html_footer();
			return 0;
		}
	}

	printf("\nStarting flash write (Kernel + RootFS). Do NOT power off...\n");
	fflush(stdout);

	/* Run actual flash in background so HTTP response flushes cleanly */
	if (fork() == 0) {
		setsid();
		sleep(1);
		execl("/usr/sbin/nas200-upgrade", "nas200-upgrade", OUT_PATH, "flash", (char *)NULL);
		_exit(1);
	}

	printf("Flash upgrade started in background. The NAS200 will beep twice and reboot automatically in ~60-90 seconds.\n");
	html_footer();
	return 0;
}
