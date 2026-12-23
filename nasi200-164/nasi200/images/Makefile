#-----------------------------------------------------
TOPDIR  :=  $(shell /bin/pwd)/../source
include $(TOPDIR)/prerules.mk

image:
	# Most of this must be done as root
	cd $(PLATFORMDIR) && sudo tar xfvz dev.tgz
	$(STRIP) $(PLATFORMDIR)/target/lib/*.0.0
	sudo find $(PLATFORMDIR)/target -type d -name '.svn' >exfile
	sudo ./mksquashfs $(PLATFORMDIR)/target romdisk -le -noI -no-fragments -lzma -noappend -ef exfile -all-root && sudo chmod +r romdisk
	cp -f $(LINUXDIR)/arch/i386/boot/bzImage .
	./bind
	mv -f linux.bin nasi200.bin
