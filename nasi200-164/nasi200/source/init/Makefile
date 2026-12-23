
TOPDIR  :=  $(shell /bin/pwd)
TOPDIR  :=  $(TOPDIR)/..

include $(TOPDIR)/prerules.mk

EXEC1 = init
OBJS1 = simpleinit.o

EXEC2 = expand
OBJS2 = expand.o

BINDIR = /sbin

CFLAGS += -I. -DCONSOLE_BAUD_RATE=115200 -DEBUGGING
LDFLAGS +=-lcrypt  
all: clean $(EXEC1) $(EXEC2)

	
$(EXEC1): $(OBJS1)
	$(CC) $(LDFLAGS) -o $@ $(OBJS1) $(LIBCRYPT) $(LDLIBS$(LDLIBS_$@))
	$(STRIP) init
	cp init simpleinit

$(EXEC2): $(OBJS2)
	$(CC) $(LDFLAGS) -o $@ $(OBJS2) $(LDLIBS$(LDLIBS_$@))
	$(STRIP) expand

install:
	cp -pdR -f $(EXEC1) $(T_SBIN) 
	cp -pdR -f $(EXEC2) $(T_SBIN)

clean:
	rm -f simpleinit $(EXEC1) $(EXEC2) *.elf *.gdb *.o

