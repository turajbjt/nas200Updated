#---------------
SUB =
SUB += libxfs
SUB += libdisk
SUB += libxlog
SUB += libxcmd
SUB += mkfs
SUB += repair
SUB += growfs
#.EXPORT_ALL_VARIABLES:
#---------------
all: dirs

dirs:
	@for i in ${SUB} ;  do                                                    	\
        echo "-----------------------------------------------------------------"; \
        echo -e "\033[;34m                     	xfsprogs-2.8.11/$$i     \033[;0m"; \
        echo "-----------------------------------------------------------------"; \
        make -C $$i || exit 1 ;                                                   \
    done

install:
	@for i in ${SUB} ;  do                                                    	\
        echo "-----------------------------------------------------------------"; \
        echo -e "\033[;35m              		 xfsprogs-2.8.11/$$i    \033[;0m"; \
        echo "-----------------------------------------------------------------"; \
        make -C $$i install || exit 1 ;                                           \
    done
clean:
	rm -f *.[od] *~ core
	for i in $(SUB) ; do ${MAKE} -C $$i clean || exit 1; done

#---------------
# End of file Makefile
