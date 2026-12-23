#-----------------------------------------------------
TOPDIR  :=  $(shell /bin/pwd)
TOPDIR  :=  $(TOPDIR)/
include $(TOPDIR)/prerules.mk
#-------------------------------------------------------#
#                       SUBLIBS                         #
#-------------------------------------------------------#
SUBLIBS   =  library
SUBDIRS  +=  devmapper-1.02.07
SUBDIRS  +=  date
SUBDIRS  +=  busybox-1.00-rc2
SUBDIRS  +=  inetd
SUBDIRS  +=  samba-3.0.22/source 
SUBDIRS  +=  sfdisk-3.07
SUBDIRS  +=  smartmontools-5.36
SUBDIRS  +=  smtpclient-1.0.0
SUBDIRS  +=  tinylogin-1.4
SUBDIRS  +=  thttpd-2.23beta1
SUBDIRS  +=  bftpd-1.0.22
SUBDIRS  +=  udhcp-0.9.8
SUBDIRS  +=  cron
SUBDIRS  +=  hwclock
SUBDIRS  +=  utility
SUBDIRS  +=  mdadm-2.4
SUBDIRS  +=  wget-1.10.2/src
SUBDIRS  +=  xfsprogs-2.8.11
SUBDIRS  +=  hdparm-6.9
SUBDIRS  +=  LVM2.2.02.07 
.PHONY:  all libs dirs install clean
all:libs dirs
.PHONY: cgi
cgi:
	make -C cgi
libs:${SUBLIBS}
	@for i in ${SUBLIBS} ;  do                                                    \
        echo "-----------------------------------------------------------------"; \
	echo -e "\033[;34m                         $$i                 \033[;0m"; \
	echo "-----------------------------------------------------------------"; \
	make -C $$i || exit 1 ;                                                   \
	done
dirs : ${SUBDIRS}
	@for i in ${SUBDIRS} ;  do                                                    \
	echo "-----------------------------------------------------------------"; \
	echo -e "\033[;34m                         $$i                 \033[;0m"; \
	echo "-----------------------------------------------------------------"; \
	make -C $$i || exit 1 ;                                                   \
	done
cleantarget: 
	@[ $UID == 0 ] || echo "You must be root to clean target dir (because of mknod)"
	su -c "rm -Rf $(PLATFORMDIR)/target/ &&\
	tar xvzf $(PLATFORMDIR)/target-default.tgz -C $(PLATFORMDIR)/"
install:
	@for i in ${SUBLIBS} ;  do                                                    \
	echo "-----------------------------------------------------------------"; \
	echo -e "\033[;35m                         $$i                 \033[;0m"; \
	echo "-----------------------------------------------------------------"; \
	make -C $$i install || exit 1 ;                                           \
	done
	@for i in ${SUBDIRS} ;  do                                                    \
	echo "-----------------------------------------------------------------"; \
	echo -e "\033[;35m                         $$i                 \033[;0m"; \
	echo "-----------------------------------------------------------------"; \
	make -C $$i install || exit 1 ;                                           \
	done
	cp -f $(LINUXDIR)/fs/nls/nls_cp932.ko $(PLATFORMDIR)/target/lib/
	cp -f $(LINUXDIR)/fs/nls/nls_cp949.ko $(PLATFORMDIR)/target/lib/
	cp -f $(LINUXDIR)/fs/nls/nls_cp950.ko $(PLATFORMDIR)/target/lib/	

clean:
	for i in ${SUBLIBS} ; do make -C $$i clean || exit 1 ; done
	for i in ${SUBDIRS} ; do make -C $$i clean || exit 1 ; done


#=====================================================================================
