#-----------------------------------------------------
TOPDIR  :=  $(shell /bin/pwd)
TOPDIR  :=  $(TOPDIR)/..

include $(TOPDIR)/prerules.mk
#-----------------------------------------------------
PROG=	date
SRCS=	date.c
#SRCS += strftime.c localtime.c asctime.c
CFLAGS += -I . -I.. -I ./lib -DLOCALEDIR=\"usr/local/locale\" -DHAVE_CONFIG_H
#---------------
OBJS	+= ${SRCS:.c=.o}
#---------------
all:	dir ${PROG}
#---------------

dir:
	make -C lib ||exit 1;

%.o:%.c
	$(CC) $(CFLAGS) -o $@ -c $^

${PROG}: ${OBJS}
	${CC} $(LDFLAGS) -o ${PROG} ${OBJS} -L ./lib -lfetish ${LDLIBS}
	${STRIP} date
#---------------
clean:
	rm -f lib/*.[do] *.[do] ${PROG}
	rm -f lib/libfetish*
#---------------
install: 
	mkdir -p $(T_LIB)
	cp -afv ./lib/libfetish.so* $(T_LIB)
	cp -f date $(T_BIN)
#-----------------------------------------------------
include $(TOPDIR)/rules.mk
#-----------------------------------------------------
# End of Makefile
