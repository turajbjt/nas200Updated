
.EXPORT_ALL_VARIABLES:

DIRS = src

all:
	for i in $(DIRS) ; do make -C $$i $@ || exit $?; done

install:
	for i in $(DIRS) ; do make -C $$i install ; done
clean:
	for i in $(DIRS) ; do make -C $$i clean ; done

