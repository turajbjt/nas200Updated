#===================================================================================
LINUXDIR        :=./linux-2.6.19
PLATFORMDIR     :=./source/mipsel

all: linux app install image

linux:
	make -C $(LINUXDIR) bzImage
	make -C $(LINUXDIR) modules

app:
	make -C source

install:
	@[ $UID == 0 ] || echo You must be root for this part of the build...
	su -c "make -C source install"

image:
	make -C images image

loader:
	cd ecos;./build.sh
	cp -af ecos/ecos-2.0/build/install/bin/redboot.bin images	

clean:
	make -C $(LINUXDIR) clean
	make -C source clean
	
#=====================================================================================
