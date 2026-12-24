BINS = nas200-ctl nas200-buttond nas200-fand nas200-mdnsd nas200-upgrade.cgi nas200-restore.cgi

all: $(BINS)

nas200-ctl: nas200-ctl.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

nas200-buttond: nas200-buttond.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

nas200-fand: nas200-fand.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

nas200-mdnsd: nas200-mdnsd.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

nas200-upgrade.cgi: nas200-upgrade-cgi.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

nas200-restore.cgi: nas200-restore-cgi.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f $(BINS)
