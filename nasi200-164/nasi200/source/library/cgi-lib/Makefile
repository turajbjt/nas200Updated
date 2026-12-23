#
# Author: Noel V Aguilar
# CGI-LIB Library
# Release 1.4
#
# This library is free softare; you can redistribute it
# and/or modify it.
#
# You can compile this library by simply running 'make'
# and then copy the cgi-lib.a to the your lib directory
# and the cgi-lib.h and html-lib.h files into your 
# include directory manually.  This will allow the linker
# to automatically include the library or you can copy the
# files to where your development is being done and link it
# manually.
#
# For updates or to report bugs please go to:
# http://www.geocities.com/SiliconValley/Vista/6493/
#
# This library is distributed in the hope that it will be
# useful but WITHOUT ANY WARRANTY; without even the implied
# warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
# PURPOSE.
#

#-----------------------------------------------------
TOPDIR  :=  $(shell /bin/pwd)
TOPDIR  :=  $(TOPDIR)/../..

include $(TOPDIR)/prerules.mk
#-----------------------------------------------------
CCFLAGS=-fPIC -c
ARFLAGS=rc
OBJS=cgi-lib.o html-lib.o list-lib.o parser.o



all: cgilib

cgi-lib.o: cgi-lib.c cgi-lib.h cgi-priv.h
	$(CC) $(CFLAGS) $(CCFLAGS) cgi-lib.c

html-lib.o: html-lib.c html-lib.h
	$(CC) $(CFLAGS) $(CCFLAGS) html-lib.c

list-lib.o: list-lib.c list-lib.h
	$(CC) $(CFLAGS) $(CCFLAGS) list-lib.c

parser.o: parser.c parser.h
	$(CC) $(CFLAGS) $(CCFLAGS) -I $(COMM_INC_PATH)  parser.c

cgilib: $(OBJS) 
	$(CC) -shared -Wl,-soname,libcgi.so.0 -o libcgi.so.0.0 $(OBJS)
	$(STRIP) libcgi.so.0.0
	ln -sf libcgi.so.0.0 libcgi.so.0
	ln -sf libcgi.so.0 libcgi.so
	cp -afv libcgi* $(COMM_LIB_PATH)
	cp -f *.h $(COMM_INC_PATH)
	
clean:
	@echo Cleaning up
	rm -f *.[od]
	rm -f libcgi*
	rm -f $(COMM_LIB_PATH)/libcgi*
	rm -f $(COMM_INC_PATH)/cgi-lib.h
	rm -f $(COMM_INC_PATH)/html-lib.h
	rm -f $(COMM_INC_PATH)/list-lib.h
	rm -f $(COMM_INC_PATH)/parser.h

install:
	mkdir -p $(T_LIB)
	cp -pdR $(COMM_LIB_PATH)/libcgi* $(T_LIB)

#-----------------------------------------------------
include $(TOPDIR)/rules.mk
#-----------------------------------------------------
		 
