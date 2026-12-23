	./configure \
		--prefix=/usr \
		--libdir=`pwd`/../library/lib \
		--includedir=`pwd`/../library/include \
		--disable-nls \
		--disable-rpath \
		--host=arm-linux-gnueabi \
		--disable-libtool-lock \
		--disable-selinux \
		$1
