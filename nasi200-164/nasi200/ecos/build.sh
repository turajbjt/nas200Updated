#!/bin/sh
ECOS_REPOSITORY=$PWD/ecos-2.0/packages ; export ECOS_REPOSITORY

PATH=$PWD/ecos-2.0/tools/bin:$PATH ; export PATH

PATH=$PWD/gnutools/i386-elf/bin:$PATH ; export PATH
rm -rf ecos-2.0/build/*
cp -f ecos-2.0/ecos.ecc ecos-2.0/build/
cd ecos-2.0/build/
ecosconfig tree
cp ../tools/bin/RDC_redboot_install/include/pkgconf/r8610.h ./install/include/pkgconf/
cp ../tools/bin/RDC_redboot_install/include/pkgconf/spi.h ./install/include/pkgconf/
_POSIX2_VERSION=200111 make
